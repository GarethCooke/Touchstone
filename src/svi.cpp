#include <touchstone/svi.hpp>

#include <touchstone/detail/checks.hpp>
#include <touchstone/detail/scales.hpp>
#include <touchstone/normal.hpp>
#include <touchstone/root_finding.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace touchstone {
namespace {

/// Brent's budget for one end of a stretch. Bisection alone narrows any finite
/// bracket to its tolerance in fewer than 1,100 halvings — the widest bracket a
/// double can hold, down to an absolute 1e-14 — and this is several times that.
/// Brent's method has no proven bound that small, so a search that runs out is
/// refused rather than reported as a root; on a bracket of one scan's spacing it
/// takes a few dozen steps.
constexpr std::size_t brent_budget = 4000;

[[nodiscard]] double least_total_variance(const SviSlice& slice) noexcept
{
    return detail::svi_least_total_variance(slice.a, slice.b, slice.rho, slice.sigma);
}

/// `w`, `w′` and `w″` at `k`, for a slice `require_valid` has accepted, whose least
/// total variance is `least`.
///
/// `h = sqrt(x² + sigma²)` is formed as `t sqrt(x̃² + sigmã²)`, with `t` the larger
/// of `|x|` and `sigma` and the two scaled by it, so that one of them is exactly
/// ±1 and the square root is of a number from 1 to 2: nothing is squared that
/// can overflow, and nothing that can underflow matters. Every ratio below is of
/// two numbers scaled the same way, and is bounded: `x / h` by 1 and `sigma / h`
/// by 1.
///
/// The value is equation 3.1 rearranged so that it cannot fall below `least`:
/// `least + b u² / D`, with `u = rho h + x` and `D = h + rho x + s`, which is
/// `least + (b (u/h) (u/D)) h`. `D` is above zero, since `h > |x| >= |rho x|`
/// and `s > 0`, and `u/h` and `u/D` share a sign, so the term added to `least` is
/// at least zero and the sum is at least `least`. `h` is finite here, so that
/// term is never `inf × 0`.
[[nodiscard]] TotalVariance evaluate(const SviSlice& slice, double least, double k)
{
    if (!std::isfinite(k)) {
        throw std::invalid_argument("svi: k must be finite");
    }
    const double x = k - slice.m;
    if (!std::isfinite(x)) {
        throw std::invalid_argument("svi: k - m overflows a double");
    }

    const double t = std::max(std::abs(x), slice.sigma);
    const double x_scaled = x / t;
    const double sigma_scaled = slice.sigma / t;
    const double h_scaled = std::sqrt(x_scaled * x_scaled + sigma_scaled * sigma_scaled);
    const double h = t * h_scaled;
    if (!std::isfinite(h)) {
        throw std::invalid_argument("svi: sqrt((k - m)^2 + sigma^2) overflows a double");
    }

    const double along = x_scaled / h_scaled;       // x / h
    const double across = sigma_scaled / h_scaled;  // sigma / h
    const double tilt = slice.rho + along;          // u / h, and w′ / b
    const double spread = (1.0 + slice.rho * along) + across * detail::svi_rotation(slice.rho);  // D / h

    TotalVariance out{};
    out.value = least + (slice.b * (tilt * (tilt / spread))) * h;
    out.slope = slice.b * tilt;
    out.curvature = (slice.b * across) * across / h;
    return out;
}

/// Gatheral and Jacquier's `g` at `k`, or a refusal: never a value that is not
/// finite.
///
/// Formed as `(A − B)(A + B) − B (w′/w) + w″/2`, with `A = 1 − k w′ / (2w)` and
/// `B = w′/4`. That is equation 2.1 with `(w′²/4)(1/w + 1/4)` split into
/// `B² + B (w′/w)`: `1/w` is never formed, so a slope of exactly zero at a `w`
/// near the smallest double is zero rather than `0 × inf`.
///
/// There is no division by a value this function formed, so an overflow in any
/// term reaches the result as an infinity or a NaN, and a finite result had no
/// term overflow on the way: its sign is the sign of `g`.
[[nodiscard]] double butterfly_function(const TotalVariance& at, double k)
{
    if (!std::isfinite(at.value) || !std::isfinite(at.slope) || !std::isfinite(at.curvature)) {
        throw std::invalid_argument(
            "svi: the total variance, its slope or its curvature at this k overflows a double, "
            "so g cannot be formed");
    }
    const double slope_over_value = at.slope / at.value;
    const double lever = 1.0 - 0.5 * k * slope_over_value;
    const double quarter_slope = 0.25 * at.slope;
    const double g = (lever - quarter_slope) * (lever + quarter_slope)
                     - quarter_slope * slope_over_value + 0.5 * at.curvature;
    if (!std::isfinite(g)) {
        throw std::invalid_argument("svi: the butterfly function g at this k overflows a double");
    }
    return g;
}

}  // namespace

void require_valid(const SviSlice& slice)
{
    if (!std::isfinite(slice.a) || !std::isfinite(slice.b) || !std::isfinite(slice.rho)
        || !std::isfinite(slice.m) || !std::isfinite(slice.sigma)
        || !std::isfinite(slice.expiry_years)) {
        throw std::invalid_argument(
            "svi: every field of the slice (a, b, rho, m, sigma, expiry_years) must be finite");
    }
    if (slice.b < 0.0) {
        throw std::invalid_argument("svi: b must be at least zero");
    }
    if (!(std::abs(slice.rho) < 1.0)) {
        throw std::invalid_argument("svi: rho must be above -1 and below 1");
    }
    if (!(slice.sigma > 0.0)) {
        throw std::invalid_argument("svi: sigma must be above zero");
    }
    const double least = least_total_variance(slice);
    if (!std::isfinite(least)) {
        throw std::invalid_argument(
            "svi: the least total variance a + b sigma sqrt(1 - rho^2) overflows a double");
    }
    if (!(least > 0.0)) {
        throw std::invalid_argument(
            "svi: the least total variance a + b sigma sqrt(1 - rho^2) must be above zero");
    }
    if (!(slice.expiry_years > 0.0)) {
        throw std::invalid_argument("svi: expiry_years must be above zero");
    }
}

double forward(const QuotedMarket& market, double expiry_years)
{
    detail::require_valid_spot(market.spot);
    detail::require_valid_expiry(expiry_years);
    detail::require_valid_rate(market.rate);
    detail::require_valid_dividend_yield(market.dividend_yield);
    detail::require_representable_carry(market.rate, market.dividend_yield, expiry_years);

    if (market.spot == 0.0) {
        return 0.0;
    }
    // `S e^{(r − q)T}` as a product, which is accurate to two roundings, wherever
    // the growth factor is a normal double. Where the factor overflows or is
    // subnormal, the forward may still be a double the product cannot reach or
    // reaches inexactly, and it is formed from logarithms instead:
    // `e^{ln S + (r − q)T}`, accurate to about |ln S + (r − q)T| roundings. Where
    // the factor is normal and the product overflows, the forward does too.
    const double carry = detail::carry_time(market.rate, market.dividend_yield, expiry_years);
    const double growth = std::exp(carry);
    const double value = std::isnormal(growth) ? market.spot * growth
                                               : std::exp(std::log(market.spot) + carry);
    if (!std::isfinite(value)) {
        throw std::invalid_argument("svi: the forward S e^{(r - q)T} overflows a double");
    }
    if (value == 0.0) {
        throw std::invalid_argument("svi: the forward S e^{(r - q)T} underflows to zero");
    }
    return value;
}

double log_strike_over_forward(double strike, double forward)
{
    if (!detail::is_finite_positive(strike)) {
        throw std::invalid_argument("svi: strike must be finite and above zero");
    }
    if (!detail::is_finite_positive(forward)) {
        throw std::invalid_argument("svi: forward must be finite and above zero");
    }
    // One rounding of the ratio and one of its logarithm keep `k` accurate
    // relative to itself near the forward, where `ln K − ln F` would cancel. The
    // difference of logarithms is the fallback for a ratio a double holds only
    // as an infinity, a zero or a subnormal, and is finite for any two finite
    // positive doubles.
    const double ratio = strike / forward;
    if (std::isnormal(ratio)) {
        return std::log(ratio);
    }
    return std::log(strike) - std::log(forward);
}

TotalVariance total_variance(const SviSlice& slice, double k)
{
    require_valid(slice);
    return evaluate(slice, least_total_variance(slice), k);
}

double vol(const SviSlice& slice, double k)
{
    return std::sqrt(total_variance(slice, k).value) / std::sqrt(slice.expiry_years);
}

Butterfly butterfly(const SviSlice& slice, double k)
{
    const TotalVariance at = total_variance(slice, k);
    const double g = butterfly_function(at, k);
    const double root_w = std::sqrt(at.value);
    const double d_minus = -k / root_w - 0.5 * root_w;
    return Butterfly{g, g * norm_pdf(d_minus) / root_w};
}

void require_valid(const ButterflyTestSettings& settings)
{
    if (!std::isfinite(settings.lower) || !std::isfinite(settings.upper)) {
        throw std::invalid_argument("butterfly test: both ends of the range must be finite");
    }
    if (!(settings.lower < settings.upper)) {
        throw std::invalid_argument("butterfly test: lower must be below upper");
    }
    if (!std::isfinite(settings.upper - settings.lower)) {
        throw std::invalid_argument("butterfly test: upper - lower overflows a double");
    }
    if (settings.points < 2) {
        throw std::invalid_argument("butterfly test: a scan needs at least two points");
    }
}

ButterflyTestReport butterfly_test(const SviSlice& slice, const ButterflyTestSettings& settings)
{
    require_valid(slice);
    require_valid(settings);

    const double least = least_total_variance(slice);
    const auto g_at = [&](double k) { return butterfly_function(evaluate(slice, least, k), k); };
    RootSearch search{};
    search.max_iterations = brent_budget;
    const auto root_between = [&](double one, double other) {
        const RootResult found = brent(g_at, one, other, search);
        if (!found.converged) {
            throw std::runtime_error(
                "butterfly test: the root search for the end of a stretch ran out of steps");
        }
        return found.root;
    };

    ButterflyTestReport report{};
    report.scanned = settings;
    report.left_wing_slope = detail::svi_left_wing_slope(slice.b, slice.rho);
    report.right_wing_slope = detail::svi_right_wing_slope(slice.b, slice.rho);
    report.left_wing_too_steep = report.left_wing_slope >= wing_slope_bound;
    report.right_wing_too_steep = report.right_wing_slope >= wing_slope_bound;

    // The k of point i is `lower + i * spacing`, and the last point is `upper`
    // itself rather than that sum's rounding of it.
    const std::size_t last = settings.points - 1;
    const double spacing = (settings.upper - settings.lower) / static_cast<double>(last);
    double previous_k = settings.lower;
    bool in_stretch = false;

    for (std::size_t i = 0; i <= last; ++i) {
        const double k = (i == last) ? settings.upper
                                     : settings.lower + static_cast<double>(i) * spacing;
        const double g = g_at(k);

        if (i == 0 || g < report.least_g) {
            report.least_g = g;
            report.least_g_at = k;
        }

        const bool negative = g < 0.0;
        if (negative && !in_stretch) {
            NegativeStretch stretch{};
            if (i == 0) {
                stretch.lower = settings.lower;
                stretch.lower_is_range_end = true;
            } else {
                stretch.lower = root_between(previous_k, k);
            }
            report.negative_stretches.push_back(stretch);
            in_stretch = true;
        } else if (!negative && in_stretch) {
            report.negative_stretches.back().upper = root_between(previous_k, k);
            in_stretch = false;
        }
        previous_k = k;
    }
    if (in_stretch) {
        report.negative_stretches.back().upper = settings.upper;
        report.negative_stretches.back().upper_is_range_end = true;
    }

    if (report.left_wing_too_steep || report.right_wing_too_steep) {
        report.verdict = ButterflyVerdict::WingTooSteep;
    } else if (!report.negative_stretches.empty()) {
        report.verdict = ButterflyVerdict::NegativeDensity;
    } else {
        report.verdict = ButterflyVerdict::NoneFound;
    }
    return report;
}

}  // namespace touchstone
