// One expiry's volatility smile as a raw SVI slice: its total variance with
// slope and curvature, its volatility, the butterfly function and the density it
// gives, and a scan of the slice for butterfly arbitrage.
//
// The form is raw SVI, Gatheral and Jacquier, "Arbitrage-free SVI volatility
// surfaces", Quantitative Finance 14(1), 2014 (arXiv 1204.0646), equation 3.1.
// In total implied variance `w = vol² T` against `k = ln(K/F)`, with `x = k − m`:
//
//     w(k)  = a + b ( rho x + sqrt(x² + sigma²) )
//     w′(k) = b ( rho + x / sqrt(x² + sigma²) )
//     w″(k) = b sigma² / (x² + sigma²)^(3/2)
//
// The smile is a hyperbola in `k`: two straight wings of slopes `−b (1 − rho)`
// and `b (1 + rho)`, joined by a turn of width `sigma` at `k = m`.
//
// `golden/svi_slice.json` holds the volatility of nineteen slices to QuantLib's
// `SviSmileSection`, and `golden/SVI-SCHEMA.md` says what that file is worth.

#pragma once

#include <touchstone/black_scholes.hpp>

#include <cstddef>
#include <vector>

namespace touchstone {

/// One expiry's smile: the five raw parameters of equation 3.1, in the paper's
/// order, and the expiry they are a smile at.
struct SviSlice {
    /// Lifts the whole curve: the level of total variance. May be negative, so
    /// long as the least total variance is not (see `require_valid`).
    double a{};

    /// Scales both wings: the slopes of total variance far from the vertex are
    /// `b (1 − rho)` on the left and `b (1 + rho)` on the right. `b >= 0`, and
    /// `b = 0` is a flat smile, one constant volatility.
    double b{};

    /// Rotates the curve: tilts the right wing up and the left wing down as it
    /// rises towards 1, and the other way towards −1. A negative `rho` is an
    /// equity index's skew. `|rho| < 1`.
    double rho{};

    /// Translates the curve along `k`: the vertex, where the smile turns, is at
    /// `k = m`.
    double m{};

    /// Smooths the vertex: the width in `k` over which the curve turns from one
    /// wing to the other, so a smaller `sigma` is a sharper turn. `sigma > 0`.
    ///
    /// **A parameter of the curve, not a volatility.** It is in units of `k`; the
    /// library's volatilities are called `vol` everywhere else.
    double sigma{};

    /// `T`, in years, the expiry the smile belongs to. `vol` divides by it.
    double expiry_years{};
};

/// The largest wing slope a slice may have, as a slope of total variance
/// against `k`. A wing whose slope is this or more is too steep.
///
/// It is Lee's moment formula (Lee, "The moment formula for implied volatility at
/// extreme strikes", Mathematical Finance 14(3), 2004, Theorems 3.2 and 3.4),
/// which bounds the slope of total variance in each wing by 2. At exactly 2 a
/// raw SVI wing meets Lee's bound and still fails: Gatheral and Jacquier's Lemma
/// 2.2 needs `d₊` to tend to −∞ in the wing, and at a slope of 2 it tends to
/// zero. QuantLib 1.43 checks `b (1 + |rho|) <= 4` instead
/// (`checkSviParameters`), so it accepts and values slices that this library
/// reports as too steep.
inline constexpr double wing_slope_bound = 2.0;

/// Throws `std::invalid_argument`, naming the reason, unless:
///
///   - every field is finite;
///   - `b >= 0`;
///   - `|rho| < 1`;
///   - `sigma > 0`;
///   - the least total variance, `a + b sigma sqrt(1 − rho²)`, is above zero, and
///     a double holds it;
///   - `expiry_years > 0`.
///
/// **A least total variance of exactly zero is refused.** QuantLib 1.43 and the
/// paper allow it. Here the total variance is held above zero at every `k`, which
/// is what lets `vol` and `butterfly` divide by it, and that needs a least value
/// above zero.
///
/// Nothing about arbitrage is refused. A wing that is too steep, or a stretch of
/// negative density, is what `butterfly_test` reports, and a slice with either is
/// a valid value.
///
/// Every function below that takes a slice calls this first.
void require_valid(const SviSlice& slice);

/// `S e^{(r − q)T}`, the forward of the market at an expiry.
///
/// Throws `std::invalid_argument` for a market or an expiry the closed form
/// would refuse field by field — a spot that is negative or not finite, a rate
/// or dividend yield that is not finite, an expiry that is negative or not
/// finite — for a carry `(r − q)T` a double cannot hold, and for a forward a
/// double cannot hold: one that overflows, or a positive spot's forward that
/// underflows to zero.
///
/// Formed as the product where `e^{(r − q)T}` is a normal double, which is every
/// market this library is for; otherwise from logarithms, so that a forward a
/// double holds is formed even where the growth factor alone overflows or is
/// subnormal.
[[nodiscard]] double forward(const QuotedMarket& market, double expiry_years);

/// The coordinate `k = ln(K/F)`: positive for a strike above the forward.
///
/// `ClosedFormQuote::forward_log_moneyness` in `black_scholes.hpp` is `ln(F/K)`:
/// the same quantity with the opposite sign.
///
/// Throws `std::invalid_argument` for a strike or a forward that is not finite or
/// is zero or less. Any two finite positive doubles have a finite `k`: where
/// `K/F` overflows or leaves the normal range, `k` is formed as `ln K − ln F`.
[[nodiscard]] double log_strike_over_forward(double strike, double forward);

/// `w`, `w′` and `w″` at one `k`, from one evaluation.
struct TotalVariance {
    double value{};      ///< `w(k)`, total implied variance. Above zero at every `k`.
    double slope{};      ///< `w′(k) = dw/dk`.
    double curvature{};  ///< `w″(k) = d²w/dk²`. Never negative: a raw SVI slice is convex.
};

/// The total variance, its slope and its curvature at `k`.
///
/// Evaluated in a form that cannot fall below the least total variance:
///
///     w(k) = (a + b s) + b (rho h + x)² / (h + rho x + s),
///     h = sqrt(x² + sigma²),   s = sigma sqrt(1 − rho²)
///
/// It is equation 3.1 exactly, since `(h + rho x)² − s² = (rho h + x)²`, and both
/// of its terms are at least zero, so `w` is at least the least total variance
/// `require_valid` holds above zero. Equation 3.1 as written can round to zero
/// for an accepted slice. `h` is formed without squaring `x` or `sigma`, so the
/// three survive any `x` whose `h` a double holds.
///
/// **Nothing is clamped.** QuantLib 1.43 treats a total variance below zero as
/// zero. Here none can occur.
///
/// Each of the three may be `+inf` (the slope `−inf` or `+inf`) where its value
/// is too large for a double: an infinity is a saturated number that compares
/// correctly against a tolerance. None is ever a NaN.
///
/// Throws `std::invalid_argument` if `require_valid` refuses the slice, if `k`
/// is not finite, or if a double cannot hold `x = k − m` or `h`. Neither happens
/// unless `|k|`, `|m|` or `sigma` is within a factor of three of the largest
/// double.
[[nodiscard]] TotalVariance total_variance(const SviSlice& slice, double k);

/// `sqrt(w(k) / T)`, the Black volatility at `k`, annualised, as a decimal.
///
/// Formed as `sqrt(w) / sqrt(T)`, so that neither `w / T` overflowing nor its
/// underflowing to zero can reach it: it is above zero at every `k`, and `+inf`
/// only where the volatility itself is too large for a double. Throws where
/// `total_variance` does.
///
/// **Nothing is clamped.** QuantLib 1.43 treats a strike below 0.000001 as
/// 0.000001. Here a strike is any positive double, through
/// `log_strike_over_forward`.
[[nodiscard]] double vol(const SviSlice& slice, double k);

/// The butterfly function and the density at one `k`.
struct Butterfly {
    /// Gatheral and Jacquier's equation 2.1:
    ///
    ///     g(k) = ( 1 − k w′ / (2w) )² − (w′² / 4) ( 1/w + 1/4 ) + w″ / 2
    ///
    /// The density below is `g` times a positive number, so the slice has a
    /// butterfly arbitrage wherever `g < 0`.
    double g{};

    /// `p(k) = g(k) exp(−d₋² / 2) / sqrt(2 π w)`, with `d₋ = −k / sqrt(w) − sqrt(w) / 2`.
    ///
    /// The density of `ln(S_T / F)` at `k`, under the measure the slice prices
    /// in: over `k`, it integrates to 1 for a slice with no arbitrage, and it is
    /// what a chart of the density draws against `k`.
    ///
    /// Divided by the strike `K = F e^k`, it is the density of `S_T` at `K`, which
    /// is the second derivative in the strike of the undiscounted call price:
    /// `p(k) / K = e^{rT} d²C / dK²`. That is how it is compared with prices.
    ///
    /// May be `±inf` where its value is too large for a double; never a NaN.
    double density{};
};

/// `g` and the density at `k`.
///
/// Returns a number or refuses. `g` is a difference of squares, and where its
/// terms overflow it would be `inf − inf`: a NaN, which `g < 0` reads as "no
/// arbitrage here". An overflowed term also leaves the sign of a finite sum in
/// doubt. So `g` is formed only from a finite total variance, slope and
/// curvature, and is returned only if it is finite itself; the density is then
/// a finite `g` times a normal density, over `sqrt(w) > 0`, and cannot be a NaN.
///
/// Throws `std::invalid_argument` where `total_variance` does; where the total
/// variance, its slope or its curvature at `k` is too large for a double; and
/// where `g` is. Each needs a number near the limits of a double at that `k`:
/// `|w′|` or `|k w′ / w|` above about 1e154, or `|w′ / w|`, `w′² / w` or `w″`
/// above about 1e308.
[[nodiscard]] Butterfly butterfly(const SviSlice& slice, double k);

/// Where and how finely a scan looks: `butterfly_test` here, and `calendar_test`
/// in `svi_surface.hpp`, which is the same walk over a different function.
struct ScanSettings {
    double lower{-2.5};        ///< The first `k` scanned.
    double upper{2.5};         ///< The last `k` scanned.
    std::size_t points{2001};  ///< Evenly spaced, both ends included.
};

/// Throws `std::invalid_argument` unless both ends of the range are finite,
/// `lower < upper`, a double holds `upper − lower`, and there are at least two
/// points.
void require_valid(const ScanSettings& settings);

/// What `butterfly_test` concluded. When more than one applies, the first in
/// this order is the verdict; the report carries every fact either way.
enum class ButterflyVerdict {
    /// A wing's slope is `wing_slope_bound` or more. True whatever range is
    /// scanned, so it comes first.
    WingTooSteep,
    /// `g < 0` at a scanned point.
    NegativeDensity,
    /// Neither, on the range scanned. Nothing is claimed outside it.
    NoneFound,
};

/// A stretch of `k` on which the scanned function is below zero: `g` for
/// `butterfly_test`, and the gap in total variance between two expiries for
/// `calendar_test`.
///
/// Each end is a root of that function, found by `brent` between the two
/// neighbouring scanned points of opposite sign — except where the stretch runs
/// to an end of the range, which has no root there: that end is the range's own,
/// and says so.
struct NegativeStretch {
    double lower{};
    double upper{};
    bool lower_is_range_end{};  ///< `lower` is the range's end, not a root.
    bool upper_is_range_end{};  ///< `upper` is the range's end, not a root.
};

/// Everything `butterfly_test` found, whichever verdict it gives.
struct ButterflyTestReport {
    /// The range and the number of points looked at.
    ScanSettings scanned{};

    double least_g{};     ///< The least `g` at a scanned point.
    double least_g_at{};  ///< The first scanned `k` at which it was found.

    /// Every stretch where `g < 0`, in ascending `k`. A scanned point where `g`
    /// is exactly zero is not negative and does not start one.
    std::vector<NegativeStretch> negative_stretches;

    double left_wing_slope{};   ///< `b (1 − rho)`: minus the slope of `w` as `k → −∞`.
    double right_wing_slope{};  ///< `b (1 + rho)`: the slope of `w` as `k → +∞`.
    bool left_wing_too_steep{};   ///< `left_wing_slope >= wing_slope_bound`.
    bool right_wing_too_steep{};  ///< `right_wing_slope >= wing_slope_bound`.

    ButterflyVerdict verdict{ButterflyVerdict::NoneFound};
};

/// Scan the slice for butterfly arbitrage, with a bounded claim.
///
/// `g` is evaluated at `settings.points` evenly spaced `k` from `settings.lower`
/// to `settings.upper`, both ends included. The report gives the least `g` found
/// and where; each stretch where `g < 0`; the slope of each wing against
/// `wing_slope_bound`; and a verdict.
///
/// **It claims nothing outside the range it names, and a stretch narrower than
/// the spacing between two scanned points can be missed** — 0.0025 in `k` at the
/// defaults, 2,001 points from −2.5 to 2.5.
///
/// Throws `std::invalid_argument` if `require_valid` refuses the slice or the
/// settings, or if `butterfly` would refuse `g` at a `k` the scan or a root
/// search evaluates: a verdict is never reached through a value that could not be
/// compared. Throws `std::runtime_error` if a root search runs out of steps,
/// rather than report a point it did not converge to as the end of a stretch.
[[nodiscard]] ButterflyTestReport butterfly_test(const SviSlice& slice,
                                                 const ScanSettings& settings = {});

}  // namespace touchstone
