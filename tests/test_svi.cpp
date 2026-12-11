// The SVI slice, held three ways and at its edges, and its fit to quotes.
//
// To QuantLib: every volatility in `golden/svi_slice.json`, at the file's own
// tolerance. To itself: the slope and curvature against differences of the
// value. To prices: the density against the second difference in the strike of
// closed-form calls, and the sign of `g` against the sign of each butterfly, on
// slices that pass and slices built to fail. Then the scan's known answers, the
// wing bound at its edge, every refusal, and a sweep for a NaN or a total
// variance at or below zero. The fit is the last suite, `svi-fit`, introduced there.
//
// The slices and the strike ladder are read from the slice file, and the market
// and QuantLib's fit from theirs; none is retyped here.

#include "errors.hpp"
#include "json_file.hpp"

#include <touchstone/black_scholes.hpp>
#include <touchstone/normal.hpp>
#include <touchstone/svi_fit.hpp>
#include <touchstone/detail/scales.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef TOUCHSTONE_SVI_SLICE_PATH
#error "TOUCHSTONE_SVI_SLICE_PATH must name golden/svi_slice.json; tests/CMakeLists defines it."
#endif
#ifndef TOUCHSTONE_HESTON_QUOTES_PATH
#error "TOUCHSTONE_HESTON_QUOTES_PATH must name the generated market's file; tests/CMakeLists defines it."
#endif

namespace {

using touchstone::ButterflyTestReport;
using touchstone::ButterflyTestSettings;
using touchstone::ButterflyVerdict;
using touchstone::QuotedMarket;
using touchstone::SviSlice;
using touchstone::TotalVariance;
using touchstone::testing::scaled_error;

constexpr double largest = std::numeric_limits<double>::max();
constexpr double smallest = std::numeric_limits<double>::denorm_min();
constexpr double infinity = std::numeric_limits<double>::infinity();
constexpr double epsilon = std::numeric_limits<double>::epsilon();

// --- The two files ------------------------------------------------------------

/// One slice of the file, with the forward its rows were valued at.
struct Reference {
    std::string label;
    SviSlice slice{};
    double forward{};
};

/// One row: a slice at a strike, and QuantLib's volatility there.
struct ReferenceRow {
    Reference reference;
    double expiry_years{};  ///< As the row writes it, beside the slice's own.
    double strike{};
    double vol{};
    double tolerance{};  ///< The row's block's, from the file.
};

struct SliceFile {
    std::vector<Reference> slices;  ///< The main block's eleven, then the edge block's eight.
    std::vector<double> strikes;    ///< The main block's 41.
    std::vector<ReferenceRow> rows;
    std::size_t declared_rows{};
};

/// A slice from a row or from the file's tables. `expiry_years` is
/// `expiry_days / 365`, which is the file's own definition of it; the test of
/// the file's structure holds each row's `expiry_years` to it.
Reference read_reference(const nlohmann::json& j)
{
    using touchstone::testing::days_per_year;
    Reference r{};
    r.label = j.at("label").get<std::string>();
    r.slice = SviSlice{j.at("a").get<double>(),
                       j.at("b").get<double>(),
                       j.at("rho").get<double>(),
                       j.at("m").get<double>(),
                       j.at("sigma").get<double>(),
                       j.at("expiry_days").get<int>() / days_per_year};
    r.forward = j.at("forward").get<double>();
    return r;
}

SliceFile load_slice_file()
{
    using touchstone::testing::fixture_path;
    const std::string path = fixture_path("TOUCHSTONE_SVI_SLICE_PATH", TOUCHSTONE_SVI_SLICE_PATH);
    const nlohmann::json document = touchstone::testing::read_json(path, "slice file");
    touchstone::testing::require_schema(document, "touchstone/golden/svi_slice@1", "slice file");

    SliceFile file{};
    for (const char* block : {"slices", "edge_slices"}) {
        for (const auto& j : document.at(block)) {
            file.slices.push_back(read_reference(j));
        }
    }
    file.strikes = document.at("strikes").get<std::vector<double>>();
    for (const char* block : {"cases", "edge_cases"}) {
        const double tolerance = document.at("tolerances").at(block).get<double>();
        for (const auto& j : document.at(block)) {
            file.rows.push_back(ReferenceRow{read_reference(j),
                                             j.at("expiry_years").get<double>(),
                                             j.at("strike").get<double>(),
                                             j.at("vol").get<double>(),
                                             tolerance});
        }
    }
    file.declared_rows = document.at("counts").at("total").get<std::size_t>();
    return file;
}

const SliceFile& slice_file()
{
    static const SliceFile file = load_slice_file();
    return file;
}

const Reference& reference(const char* label)
{
    for (const Reference& r : slice_file().slices) {
        if (r.label == label) {
            return r;
        }
    }
    throw std::runtime_error(std::string("slice file: no slice labelled '") + label + "'");
}

/// The generated market: its spot, rate and dividend yield, the forward of the
/// first quote at each expiry, and its quotes as the file holds them.
struct MarketFile {
    QuotedMarket market{};
    std::vector<std::pair<double, double>> forwards;  ///< (expiry_years, forward)
    nlohmann::json quotes;
};

MarketFile load_market_file()
{
    using touchstone::testing::fixture_path;
    const std::string path =
        fixture_path("TOUCHSTONE_HESTON_QUOTES_PATH", TOUCHSTONE_HESTON_QUOTES_PATH);
    const nlohmann::json document = touchstone::testing::read_json(path, "market file");
    touchstone::testing::require_schema(document, "touchstone/golden/heston_quotes@1",
                                        "market file");
    MarketFile file{QuotedMarket{}, {}, document.at("quotes")};
    const auto& market = document.at("market");
    file.market = QuotedMarket{market.at("spot").get<double>(), market.at("rate").get<double>(),
                               market.at("dividend_yield").get<double>()};
    int previous_days = -1;
    for (const auto& quote : file.quotes) {
        const int days = quote.at("expiry_days").get<int>();
        if (days != previous_days) {
            file.forwards.emplace_back(quote.at("expiry_years").get<double>(),
                                       quote.at("forward").get<double>());
            previous_days = days;
        }
    }
    return file;
}

const MarketFile& market_file()
{
    static const MarketFile file = load_market_file();
    return file;
}

// --- Where a sweep's worst case was -------------------------------------------

/// A slice, and a point on it: `k`, or a strike where the sweep is over strikes.
struct Where {
    std::string label;
    double at{};
    const char* coordinate{"k"};
};

std::string describe(const Where& where)
{
    std::ostringstream out;
    out << std::setprecision(17) << '[' << where.label << "] " << where.coordinate << '='
        << where.at;
    return out.str();
}

using Worst = touchstone::testing::Largest<Where>;

std::string report(const char* what, const Worst& worst, double tolerance)
{
    std::ostringstream out;
    out << std::setprecision(3) << what << ": worst " << worst.value() << " against "
        << tolerance << " at " << worst.at();
    return out.str();
}

std::string to_string(ButterflyVerdict verdict)
{
    switch (verdict) {
    case ButterflyVerdict::WingTooSteep:
        return "wing too steep";
    case ButterflyVerdict::NegativeDensity:
        return "negative density";
    case ButterflyVerdict::NoneFound:
        return "none found";
    }
    return "?";
}

/// The `k` at which the derivatives are compared: 301 evenly spaced from −1.5 to
/// 1.5, where every smile in the file is drawn, and 201 across the vertex, from
/// `m − 5 sigma` to `m + 5 sigma`, where the curve bends.
std::vector<double> derivative_points(const SviSlice& slice)
{
    std::vector<double> ks;
    const auto spread = [&](double lower, double upper, int count) {
        for (int i = 0; i < count; ++i) {
            ks.push_back(lower + (upper - lower) * i / (count - 1));
        }
    };
    spread(-1.5, 1.5, 301);
    spread(slice.m - 5.0 * slice.sigma, slice.m + 5.0 * slice.sigma, 201);
    return ks;
}

[[nodiscard]] double w_at(const SviSlice& slice, double k)
{
    return touchstone::total_variance(slice, k).value;
}

/// The worst scaled error, over every slice of the file at `derivative_points`,
/// between one of the library's derivatives and a difference of the value whose
/// step is `sigma / steps_per_sigma`: the curve bends over a distance of sigma,
/// so the step that resolves it is tied to sigma.
template <class Difference>
Worst derivative_errors(double TotalVariance::*derivative, double steps_per_sigma,
                        Difference difference)
{
    Worst worst;
    for (const Reference& r : slice_file().slices) {
        const double step = r.slice.sigma / steps_per_sigma;
        for (const double k : derivative_points(r.slice)) {
            const auto w = [&](double at) { return w_at(r.slice, at); };
            const double error = scaled_error(touchstone::total_variance(r.slice, k).*derivative,
                                              difference(w, k, step));
            worst.observe(error, Where{r.label, k});
        }
    }
    return worst;
}

/// A row's volatility against QuantLib's, scaled as the file says.
[[nodiscard]] double row_error(const ReferenceRow& row)
{
    const double k = touchstone::log_strike_over_forward(row.strike, row.reference.forward);
    return scaled_error(touchstone::vol(row.reference.slice, k), row.vol);
}

// --- The density against prices -----------------------------------------------

/// The density and `g` at one strike of the ladder, beside the butterfly of
/// closed-form calls there.
struct Butterflied {
    double strike{};
    double g{};
    double density_over_strike{};  ///< `p(k) / K`.
    double from_prices{};          ///< `e^{rT} (C(K − h) − 2 C(K) + C(K + h)) / h²`.
};

struct Ladder {
    std::vector<Butterflied> strikes;
    double peak{};  ///< The largest `|p(k) / K|` on the ladder.
};

/// One slice on the generated market's spot, rate and yield, at every strike of
/// the ladder, with the forward from `touchstone::forward` rather than the
/// file's. Each call is the closed form at the slice's own volatility at its own
/// strike, so the butterfly is of prices the slice itself would quote.
Ladder butterflies(const SviSlice& slice)
{
    const QuotedMarket& market = market_file().market;
    const double t = slice.expiry_years;
    const double f = touchstone::forward(market, t);
    const auto call = [&](double strike) {
        const double v = touchstone::vol(slice, touchstone::log_strike_over_forward(strike, f));
        return touchstone::price({strike, t, touchstone::OptionType::Call}, market.at(v));
    };

    Ladder ladder{};
    for (const double strike : slice_file().strikes) {
        const double h = 1e-4 * strike;
        const double k = touchstone::log_strike_over_forward(strike, f);
        const touchstone::Butterfly at = touchstone::butterfly(slice, k);
        const double second =
            (call(strike - h) - 2.0 * call(strike) + call(strike + h)) / (h * h);
        const double density_over_strike = at.density / strike;
        ladder.strikes.push_back(Butterflied{strike, at.g, density_over_strike,
                                             std::exp(market.rate * t) * second});
        ladder.peak = std::max(ladder.peak, std::abs(density_over_strike));
    }
    return ladder;
}

// --- The scan's known answers -------------------------------------------------

struct KnownStretch {
    double lower{};
    double upper{};
    bool upper_is_range_end{};
};

struct KnownScan {
    std::vector<std::string> labels;  ///< Slices that share this answer.
    double least_g{};
    double least_g_at{};
    std::vector<KnownStretch> stretches;
    ButterflyVerdict verdict{};
};

/// At the defaults, from a transcription of equations 2.1 and 3.1 into Python
/// with scipy's `brentq`, independent of this library.
const std::vector<KnownScan>& known_scans()
{
    static const std::vector<KnownScan> known{
        {{"vogt"}, -0.03286334036758335, 0.88,
         {{0.6424078778693806, 1.256912991932128, false}}, ButterflyVerdict::NegativeDensity},
        {{"fails-near-the-money"}, -0.9329902554747604, -0.035,
         {{-0.2843673807796881, -0.018557738282665378, false},
          {0.018557738282665378, 0.2843673807796881, false}},
         ButterflyVerdict::NegativeDensity},
        {{"least-variance-1e-8"}, -0.029184898148018418, 0.435,
         {{0.3487250051005399, 0.5994721912036423, false}}, ButterflyVerdict::NegativeDensity},
        {{"wing-slope-2"}, -0.6192491306647658, 0.47, {{0.21540897227710293, 2.5, true}},
         ButterflyVerdict::WingTooSteep},
        {{"wing-slope-3"}, -1.2272519816504226, 0.4825, {{0.20187488007766557, 2.5, true}},
         ButterflyVerdict::WingTooSteep},
        {{"wing-slope-4"}, -2.024880734196155, 0.46, {{0.17228924949230412, 2.5, true}},
         ButterflyVerdict::WingTooSteep},
        {{"flat"}, 1.0, -2.5, {}, ButterflyVerdict::NoneFound},
        {{"skew-91d"}, 0.27364516927653576, -2.5, {}, ButterflyVerdict::NoneFound},
        {{"skew-182d"}, 0.2774429372919099, -2.5, {}, ButterflyVerdict::NoneFound},
        // The scan depends on neither the forward nor the expiry, so the two
        // forwards of the edge block have the answer of the slice they copy.
        {{"skew-365d", "tiny-forward", "large-forward"}, 0.31713525830578737, -2.5, {},
         ButterflyVerdict::NoneFound},
        {{"skew-730d"}, 0.35573235659593033, -2.5, {}, ButterflyVerdict::NoneFound},
        {{"symmetric"}, 0.2916450721457252, -2.5, {}, ButterflyVerdict::NoneFound},
        {{"sharp-vertex"}, 0.2603120582896223, -2.5, {}, ButterflyVerdict::NoneFound},
        {{"one-day"}, 0.25647936582079167, -2.5, {}, ButterflyVerdict::NoneFound},
        {{"ten-years"}, 0.46884796244729815, -2.5, {}, ButterflyVerdict::NoneFound},
        {{"rho-near-plus-one"}, 0.2485410746078907, 2.5, {}, ButterflyVerdict::NoneFound},
        {{"rho-near-minus-one"}, 0.2485410746078907, -2.5, {}, ButterflyVerdict::NoneFound},
    };
    return known;
}

constexpr double known_answer_tolerance = 1e-9;

/// Within `known_answer_tolerance` of a known value, scaled as everywhere else.
/// Returns the scaled difference, for the caller's worst case.
double check_known(double got, double expected)
{
    const double error = scaled_error(got, expected);
    CHECK(error <= known_answer_tolerance);
    return error;
}

/// The report agrees with a known answer: each stretch's ends and the least `g`
/// to `known_answer_tolerance`, and the rest exactly. Returns the worst of those
/// differences.
double check_scan(const ButterflyTestReport& got, const KnownScan& expected)
{
    double worst = check_known(got.least_g, expected.least_g);
    CHECK(std::abs(got.least_g_at - expected.least_g_at) <= 1e-12);
    REQUIRE(got.negative_stretches.size() == expected.stretches.size());
    for (std::size_t i = 0; i < expected.stretches.size(); ++i) {
        const auto& stretch = got.negative_stretches[i];
        CAPTURE(i);
        worst = std::max(worst, check_known(stretch.lower, expected.stretches[i].lower));
        worst = std::max(worst, check_known(stretch.upper, expected.stretches[i].upper));
        CHECK_FALSE(stretch.lower_is_range_end);
        CHECK(stretch.upper_is_range_end == expected.stretches[i].upper_is_range_end);
    }
    CHECK(to_string(got.verdict) == to_string(expected.verdict));
    return worst;
}

/// An accepted slice on which equation 3.1 written out rounds to a total
/// variance of exactly zero, at `rounds_to_zero_at`. Its least total variance,
/// formed as the check forms it, is 5.6e-17.
const SviSlice rounds_to_zero{-0.3204672288959963, 0.6544272020179931, -0.6633865695434463,
                              -0.42756371333245724, 0.6544251283094552, 1.0};
constexpr double rounds_to_zero_at = 0.15261838776681477;

/// An ordinary slice, for the refusals: each changes only what its rule guards.
const SviSlice ordinary{0.04, 0.1, -0.5, 0.0, 0.2, 1.0};

/// A least total variance of exactly zero, with every product exact:
/// 0.5 * 0.25 * sqrt(1 - 0) is 0.125.
const SviSlice least_exactly_zero{-0.125, 0.5, 0.0, 0.0, 0.25, 1.0};

/// The largest rho below one.
const double below_one = std::nextafter(1.0, 0.0);

/// The slice `butterfly_test` is checked at its own settings on: Gatheral and
/// Jacquier's Example 3.1, whose one stretch is the first in `known_scans`.
const KnownStretch& vogt_stretch()
{
    return known_scans().front().stretches.front();
}

}  // namespace

TEST_SUITE("svi")
{
    TEST_CASE("the slice file is what these tests were written against")
    {
        const SliceFile& file = slice_file();
        CHECK(file.slices.size() == 19);
        CHECK(file.strikes.size() == 41);
        CHECK(file.rows.size() == file.declared_rows);
        // Every row is a slice of the file's tables, and its expiry_years is the
        // one `read_reference` makes from its expiry_days.
        for (const ReferenceRow& row : file.rows) {
            CAPTURE(row.reference.label);
            CHECK(row.expiry_years == row.reference.slice.expiry_years);
            CHECK(reference(row.reference.label.c_str()).forward == row.reference.forward);
        }
    }

    TEST_CASE("every volatility in the slice file, to the file's tolerance")
    {
        Worst worst;
        double tolerance = 0.0;
        for (const ReferenceRow& row : slice_file().rows) {
            const double error = row_error(row);
            worst.observe(error, Where{row.reference.label, row.strike, "K"});
            tolerance = row.tolerance;
            CAPTURE(row.reference.label);
            CAPTURE(row.strike);
            CHECK(error <= row.tolerance);
        }
        MESSAGE(report(("vol against QuantLib, every row of " + std::to_string(slice_file().rows.size())).c_str(),
                       worst, tolerance));
    }

    TEST_CASE("the slope against a central difference of the value")
    {
        constexpr double tolerance = 1e-7;
        const Worst worst = derivative_errors(
            &TotalVariance::slope, 10'000.0, [](const auto& w, double k, double step) {
                return (w(k + step) - w(k - step)) / (2.0 * step);
            });
        MESSAGE(report("slope against a central difference", worst, tolerance));
        CHECK(worst.value() <= tolerance);
    }

    TEST_CASE("the curvature against a second difference of the value")
    {
        constexpr double tolerance = 1e-4;
        const Worst worst = derivative_errors(
            &TotalVariance::curvature, 1'000.0, [](const auto& w, double k, double step) {
                return (w(k + step) - 2.0 * w(k) + w(k - step)) / (step * step);
            });
        MESSAGE(report("curvature against a second difference", worst, tolerance));
        CHECK(worst.value() <= tolerance);
    }

    TEST_CASE("the flat slice: one volatility, g of one, and a normal density")
    {
        // b = 0: the smile is a constant total variance w = a, so every vol is
        // sqrt(a / T), g is 1, and ln(S_T / F) is normal with variance w and the
        // mean −w/2 that makes F its forward.
        const Reference& flat = reference("flat");
        REQUIRE(flat.slice.b == 0.0);
        std::vector<double> ks;
        for (const double strike : slice_file().strikes) {
            ks.push_back(touchstone::log_strike_over_forward(strike, flat.forward));
        }
        for (const double k : {-2.5, -1e-3, 0.0, 1e-3, 2.5}) {
            ks.push_back(k);
        }

        double worst_density = 0.0;
        for (const double k : ks) {
            CAPTURE(k);
            CHECK(touchstone::vol(flat.slice, k) == 0.2);
            const TotalVariance at = touchstone::total_variance(flat.slice, k);
            CHECK(at.slope == 0.0);
            CHECK(at.curvature == 0.0);

            const touchstone::Butterfly b = touchstone::butterfly(flat.slice, k);
            CHECK(b.g == 1.0);
            const double sd = std::sqrt(at.value);
            const double normal = touchstone::norm_pdf((k + 0.5 * at.value) / sd) / sd;
            worst_density = std::max(worst_density, scaled_error(b.density, normal));
        }
        MESSAGE("flat slice's density against the normal: worst " << worst_density
                                                                   << " against 1e-15");
        CHECK(worst_density <= 1e-15);
    }

    TEST_CASE("the forward, against the generated market's")
    {
        // The market file's forward is QuantLib's, from its discount curves; this
        // one is S e^{(r − q)T}. They are the same number to a rounding.
        const MarketFile& file = market_file();
        REQUIRE(file.forwards.size() == 4);
        double worst = 0.0;
        for (const auto& [years, expected] : file.forwards) {
            const double expiry_years = years;
            const double got = touchstone::forward(file.market, expiry_years);
            CAPTURE(expiry_years);
            const double error = touchstone::testing::relative_error(got, expected);
            CHECK(error <= 1e-14);
            worst = std::max(worst, error);
        }
        MESSAGE("forward against the market file: worst " << worst << " against 1e-14");
    }

    TEST_CASE("log_strike_over_forward is minus the closed form's forward_log_moneyness")
    {
        // ln(K/F) and ln(S/K) + (r − q)T: one coordinate, two signs, formed by
        // different routes. Each route rounds a ratio, a logarithm and the
        // carry, so they agree to a few units in the last place of the larger of
        // 1 and |k|.
        constexpr double ulps = 4.0;
        const MarketFile& file = market_file();
        double worst = 0.0;
        for (const auto& entry : file.forwards) {
            const double expiry_years = entry.first;
            const double f = touchstone::forward(file.market, expiry_years);
            for (const double strike : slice_file().strikes) {
                const double k = touchstone::log_strike_over_forward(strike, f);
                const touchstone::ClosedFormQuote quote(
                    {strike, expiry_years, touchstone::OptionType::Call}, file.market);
                const double gap = std::abs(k + quote.forward_log_moneyness())
                                   / (epsilon * std::max(1.0, std::abs(k)));
                CAPTURE(expiry_years);
                CAPTURE(strike);
                CHECK(gap <= ulps);
                CHECK((k > 0.0) == (strike > f));
                worst = std::max(worst, gap);
            }
        }
        MESSAGE("k plus forward_log_moneyness: worst " << worst << " ulps of max(1, |k|), against "
                                                       << ulps);
    }

    TEST_CASE("a slice on which equation 3.1 as written rounds to a total variance of zero")
    {
        // At this k equation 3.1 written out evaluates to exactly zero, where the
        // volatility would be zero and g would divide by it. The form the library
        // evaluates cannot fall below the least total variance.
        const SviSlice& slice = rounds_to_zero;
        const double k = rounds_to_zero_at;

        // The premises, so that a change that makes this slice ordinary fails
        // here rather than silently retiring the test.
        const double least = touchstone::detail::svi_least_total_variance(slice.a, slice.b,
                                                                          slice.rho, slice.sigma);
        REQUIRE(least > 0.0);
        REQUIRE(least < 1e-16);
        // Equation 3.1 one operation to a statement: a compiler may fuse a multiply
        // and an add within one expression, rounding once where this rounds twice.
        const double x = k - slice.m;
        const double x_squared = x * x;
        const double sigma_squared = slice.sigma * slice.sigma;
        const double root = std::sqrt(x_squared + sigma_squared);
        const double tilted = slice.rho * x;
        const double bracket = tilted + root;
        const double scaled = slice.b * bracket;
        REQUIRE(slice.a + scaled == 0.0);

        CHECK_NOTHROW(touchstone::require_valid(slice));
        const TotalVariance at = touchstone::total_variance(slice, k);
        CHECK(at.value >= least);
        CHECK(touchstone::vol(slice, k) > 0.0);
        const touchstone::Butterfly b = touchstone::butterfly(slice, k);
        CHECK(std::isfinite(b.g));
        CHECK_FALSE(std::isnan(b.density));
        CHECK_NOTHROW(touchstone::butterfly_test(slice));
    }
}

TEST_SUITE("svi-butterfly")
{
    TEST_CASE("the density against the second difference of closed-form call prices")
    {
        constexpr double tolerance = 1e-4;  // Of the slice's peak density on the ladder.
        Worst worst;
        for (const Reference& r : slice_file().slices) {
            const Ladder ladder = butterflies(r.slice);
            Worst slice_worst;
            for (const Butterflied& at : ladder.strikes) {
                const double error = std::abs(at.density_over_strike - at.from_prices) / ladder.peak;
                worst.observe(error, Where{r.label, at.strike, "K"});
                slice_worst.observe(error, Where{r.label, at.strike, "K"});
            }
            MESSAGE(report(r.label.c_str(), slice_worst, tolerance));
        }
        MESSAGE(report("density against prices, as a fraction of the peak",
                       worst, tolerance));
        CHECK(worst.value() <= tolerance);
    }

    TEST_CASE("the sign of g against the sign of each butterfly of prices")
    {
        // Wherever the density is big enough to have a sign worth comparing: a
        // millionth of the slice's peak on the ladder.
        constexpr double floor = 1e-6;
        std::size_t compared = 0;
        std::size_t negative = 0;
        std::vector<std::string> disagreements;
        for (const Reference& r : slice_file().slices) {
            const Ladder ladder = butterflies(r.slice);
            for (const Butterflied& at : ladder.strikes) {
                if (std::abs(at.density_over_strike) < floor * ladder.peak) {
                    continue;
                }
                ++compared;
                if (at.g < 0.0) {
                    ++negative;
                }
                if ((at.g < 0.0) != (at.from_prices < 0.0)) {
                    std::ostringstream where;
                    where << std::setprecision(17) << r.label << " K=" << at.strike
                          << " g=" << at.g << " from prices=" << at.from_prices;
                    disagreements.push_back(where.str());
                }
            }
        }
        for (const std::string& d : disagreements) {
            MESSAGE("disagrees: " << d);
        }
        MESSAGE("sign of g against prices: " << disagreements.size() << " differ, of " << compared
                                             << " strikes compared, " << negative
                                             << " of them with g < 0");
        CHECK(disagreements.empty());
        CHECK(negative > 0);  // Slices built to fail are among them, and fail.
    }

    TEST_CASE("the density integrates to one on the slices whose scan finds nothing")
    {
        // The slices whose scan finds nothing, by the trapezoid rule over k from
        // −50 to 50 — far enough that the widest of them has no mass left outside
        // — at a step of a hundredth of the narrower of its vertex and its least
        // standard deviation, so that the turn and the peak are both resolved.
        constexpr double tolerance = 1e-9;
        constexpr double reach = 50.0;
        Worst worst;
        std::size_t integrated = 0;
        for (const KnownScan& known : known_scans()) {
            if (known.verdict != ButterflyVerdict::NoneFound) {
                continue;
            }
            for (const std::string& label : known.labels) {
                const SviSlice& slice = reference(label.c_str()).slice;
                const double least = touchstone::detail::svi_least_total_variance(
                    slice.a, slice.b, slice.rho, slice.sigma);
                const double step = std::min(std::sqrt(least), slice.sigma) / 100.0;
                const auto count = static_cast<std::size_t>(std::ceil(2.0 * reach / step));
                const double h = 2.0 * reach / static_cast<double>(count);
                double sum = 0.0;
                for (std::size_t i = 0; i <= count; ++i) {
                    const double k = -reach + h * static_cast<double>(i);
                    const double weight = (i == 0 || i == count) ? 0.5 : 1.0;
                    sum += weight * touchstone::butterfly(slice, k).density;
                }
                const double error = std::abs(sum * h - 1.0);
                worst.observe(error, Where{label, h, "step"});
                CAPTURE(label);
                CHECK(error <= tolerance);
                ++integrated;
            }
        }
        MESSAGE(report("the density's integral against 1", worst, tolerance));
        CHECK(integrated == 13);
    }

    TEST_CASE("the scan's known answers at the defaults")
    {
        std::size_t held = 0;
        Worst worst;
        for (const KnownScan& expected : known_scans()) {
            for (const std::string& label : expected.labels) {
                CAPTURE(label);
                const ButterflyTestReport got =
                    touchstone::butterfly_test(reference(label.c_str()).slice);
                CHECK(got.scanned.lower == -2.5);
                CHECK(got.scanned.upper == 2.5);
                CHECK(got.scanned.points == 2001);
                worst.observe(check_scan(got, expected), Where{label, got.least_g_at});
                ++held;
            }
        }
        CHECK(held == slice_file().slices.size());
        MESSAGE(report("the scan's least g and stretch ends against the known answers", worst,
                       known_answer_tolerance));
    }

    TEST_CASE("the symmetric slice's least g is the same at both ends, and the first is reported")
    {
        const SviSlice& slice = reference("symmetric").slice;
        const ButterflyTestReport got = touchstone::butterfly_test(slice);
        CHECK(touchstone::butterfly(slice, -2.5).g == touchstone::butterfly(slice, 2.5).g);
        CHECK(got.least_g == touchstone::butterfly(slice, 2.5).g);
        CHECK(got.least_g_at == -2.5);
    }

    TEST_CASE("each wing's reported slope is the limit of the slope of w")
    {
        // b (1 − rho) and b (1 + rho) are formed once, in butterfly_test. The
        // slope of w tends to −b (1 − rho) and b (1 + rho) as k leaves the vertex,
        // and far enough out — where sigma / |k − m| squares to below a rounding —
        // the library's own slope is exactly that.
        for (const Reference& r : slice_file().slices) {
            CAPTURE(r.label);
            const ButterflyTestReport got = touchstone::butterfly_test(r.slice);
            const double far = 1e9 * (r.slice.sigma + 1.0);
            CHECK(got.left_wing_slope == -touchstone::total_variance(r.slice, r.slice.m - far).slope);
            CHECK(got.right_wing_slope == touchstone::total_variance(r.slice, r.slice.m + far).slope);
        }
    }

    TEST_CASE("one steep wing is enough, and it comes before a negative density")
    {
        // The left wing alone: b (1 − rho) = 2.25 and b (1 + rho) = 0.75.
        SviSlice left = ordinary;
        left.b = 1.5;
        left.rho = -0.5;
        const ButterflyTestReport got = touchstone::butterfly_test(left);
        CHECK(got.left_wing_slope == 2.25);
        CHECK(got.right_wing_slope == 0.75);
        CHECK(got.left_wing_too_steep);
        CHECK_FALSE(got.right_wing_too_steep);
        CHECK(to_string(got.verdict) == to_string(ButterflyVerdict::WingTooSteep));
        // Its g is negative on the range too: the report keeps that fact, and the
        // verdict is still the wing's.
        CHECK_FALSE(got.negative_stretches.empty());
        CHECK(got.least_g < 0.0);
    }

    TEST_CASE("the wing bound at its edge")
    {
        SviSlice at_bound = reference("symmetric").slice;
        at_bound.b = 2.0;
        at_bound.rho = 0.0;
        const ButterflyTestReport steep = touchstone::butterfly_test(at_bound);
        CHECK(steep.left_wing_slope == 2.0);
        CHECK(steep.right_wing_slope == 2.0);
        CHECK(steep.left_wing_too_steep);
        CHECK(steep.right_wing_too_steep);
        CHECK(to_string(steep.verdict) == to_string(ButterflyVerdict::WingTooSteep));

        SviSlice below = at_bound;
        below.b = std::nextafter(2.0, 0.0);
        const ButterflyTestReport within = touchstone::butterfly_test(below);
        CHECK(within.left_wing_slope < 2.0);
        CHECK(within.right_wing_slope < 2.0);
        CHECK_FALSE(within.left_wing_too_steep);
        CHECK_FALSE(within.right_wing_too_steep);
        CHECK(to_string(within.verdict) != to_string(ButterflyVerdict::WingTooSteep));
    }

    TEST_CASE("QuantLib values two slices that the library reports too steep")
    {
        // QuantLib accepts a slice with b (1 + |rho|) <= 4. These two are within
        // that, are valued to the file's tolerance, and fail Lee's bound of 2.
        for (const char* label : {"wing-slope-3", "wing-slope-4"}) {
            CAPTURE(label);
            std::size_t valued = 0;
            for (const ReferenceRow& row : slice_file().rows) {
                if (row.reference.label != label) {
                    continue;
                }
                CHECK(row_error(row) <= row.tolerance);
                ++valued;
            }
            CHECK(valued == slice_file().strikes.size());

            const SviSlice& slice = reference(label).slice;
            CHECK(slice.b * (1.0 + std::abs(slice.rho)) <= 4.0);
            const ButterflyTestReport got = touchstone::butterfly_test(slice);
            CHECK(got.right_wing_too_steep);
            CHECK(to_string(got.verdict) == to_string(ButterflyVerdict::WingTooSteep));
        }
    }

    TEST_CASE("the scan at settings of its own, on vogt")
    {
        const SviSlice& vogt = reference("vogt").slice;
        const KnownStretch& known = vogt_stretch();
        // Each subcase runs the case afresh, so each prints its own worst.
        double worst = 0.0;
        const auto known_end = [&](double got, double expected) {
            worst = std::max(worst, check_known(got, expected));
        };

        SUBCASE("a range that ends inside the stretch")
        {
            const ButterflyTestReport got = touchstone::butterfly_test(vogt, {0.0, 1.0, 401});
            CHECK(got.scanned.lower == 0.0);
            CHECK(got.scanned.upper == 1.0);
            CHECK(got.scanned.points == 401);
            REQUIRE(got.negative_stretches.size() == 1);
            const auto& stretch = got.negative_stretches.front();
            known_end(stretch.lower, known.lower);
            CHECK_FALSE(stretch.lower_is_range_end);
            CHECK(stretch.upper == 1.0);
            CHECK(stretch.upper_is_range_end);
            CHECK(to_string(got.verdict) == to_string(ButterflyVerdict::NegativeDensity));
        }

        SUBCASE("a range that starts inside the stretch")
        {
            const ButterflyTestReport got = touchstone::butterfly_test(vogt, {1.0, 2.0, 11});
            REQUIRE(got.negative_stretches.size() == 1);
            const auto& stretch = got.negative_stretches.front();
            CHECK(stretch.lower == 1.0);
            CHECK(stretch.lower_is_range_end);
            known_end(stretch.upper, known.upper);
            CHECK_FALSE(stretch.upper_is_range_end);
            CHECK(got.least_g < 0.0);
        }

        SUBCASE("a range that misses it")
        {
            const ButterflyTestReport got = touchstone::butterfly_test(vogt, {-2.5, 0.5, 1001});
            CHECK(got.scanned.points == 1001);
            CHECK(got.negative_stretches.empty());
            CHECK(got.least_g > 0.0);
            CHECK(to_string(got.verdict) == to_string(ButterflyVerdict::NoneFound));
        }

        SUBCASE("fewer points on the default range find the same roots")
        {
            const ButterflyTestReport got = touchstone::butterfly_test(vogt, {-2.5, 2.5, 501});
            CHECK(got.scanned.points == 501);
            REQUIRE(got.negative_stretches.size() == 1);
            known_end(got.negative_stretches[0].lower, known.lower);
            known_end(got.negative_stretches[0].upper, known.upper);
        }

        SUBCASE("two points either side of the stretch see nothing: the claim is bounded")
        {
            const ButterflyTestReport got = touchstone::butterfly_test(vogt, {0.0, 2.0, 2});
            CHECK(got.negative_stretches.empty());
            CHECK(to_string(got.verdict) == to_string(ButterflyVerdict::NoneFound));
        }
        MESSAGE("vogt at settings of its own: worst stretch end " << worst << " against "
                                                                  << known_answer_tolerance);
    }

    TEST_CASE("a scanned point where g is exactly zero does not start a stretch")
    {
        // vogt's g crosses zero at the lower end of its stretch, and some double
        // there has a g of exactly zero. A scan that starts at it sees zero first
        // and negative next: the stretch starts at a root, found from the zero
        // itself, and not at the range's end.
        const SviSlice& vogt = reference("vogt").slice;
        const double root = touchstone::butterfly_test(vogt).negative_stretches.front().lower;
        double zero = std::nextafter(root, -infinity);
        int steps = 0;
        while (touchstone::butterfly(vogt, zero).g != 0.0 && steps < 1000) {
            zero = std::nextafter(zero, infinity);
            ++steps;
        }
        // Formatted apart: a precision set on the message's own stream would stay
        // set for every later test that prints.
        std::ostringstream found;
        found << std::setprecision(17) << "g is exactly zero at k = " << zero << ", " << steps
              << " doubles above the one below Brent's root " << root;
        MESSAGE(found.str());
        REQUIRE(touchstone::butterfly(vogt, zero).g == 0.0);
        REQUIRE(touchstone::butterfly(vogt, 1.0).g < 0.0);

        const ButterflyTestReport got = touchstone::butterfly_test(vogt, {zero, 1.0, 101});
        REQUIRE_FALSE(got.negative_stretches.empty());
        CHECK(got.negative_stretches.front().lower == zero);
        CHECK_FALSE(got.negative_stretches.front().lower_is_range_end);
        CHECK(got.least_g < 0.0);
    }
}

TEST_SUITE("svi-limits")
{
    TEST_CASE("every refusal of the slice, at its boundary")
    {
        // One accepted slice and one refused per rule, differing only in what
        // the rule guards.
        struct Straddle {
            const char* reason;  ///< What the refusal must say.
            SviSlice accepted;
            SviSlice refused;
        };
        const auto with = [](const SviSlice& from, double SviSlice::*field, double value) {
            SviSlice s = from;
            s.*field = value;
            return s;
        };
        const auto ordinary_with = [&](double SviSlice::*field, double value) {
            return with(ordinary, field, value);
        };
        const char* finite = "must be finite";

        std::vector<Straddle> straddles{
            {finite, ordinary_with(&SviSlice::a, largest), ordinary_with(&SviSlice::a, infinity)},
            {finite, ordinary_with(&SviSlice::b, largest), ordinary_with(&SviSlice::b, infinity)},
            {finite, ordinary_with(&SviSlice::m, largest), ordinary_with(&SviSlice::m, -infinity)},
            {finite, ordinary_with(&SviSlice::sigma, largest),
             ordinary_with(&SviSlice::sigma, infinity)},
            {finite, ordinary_with(&SviSlice::expiry_years, largest),
             ordinary_with(&SviSlice::expiry_years, infinity)},
            {finite, ordinary_with(&SviSlice::rho, 0.0), ordinary_with(&SviSlice::rho, std::nan(""))},
            {"b must be at least zero", ordinary_with(&SviSlice::b, 0.0),
             ordinary_with(&SviSlice::b, -smallest)},
            {"rho must be above -1 and below 1", ordinary_with(&SviSlice::rho, below_one),
             ordinary_with(&SviSlice::rho, 1.0)},
            {"rho must be above -1 and below 1", ordinary_with(&SviSlice::rho, -below_one),
             ordinary_with(&SviSlice::rho, -1.0)},
            {"sigma must be above zero", ordinary_with(&SviSlice::sigma, smallest),
             ordinary_with(&SviSlice::sigma, 0.0)},
            {"expiry_years must be above zero", ordinary_with(&SviSlice::expiry_years, smallest),
             ordinary_with(&SviSlice::expiry_years, 0.0)},
            // The least total variance is exactly zero, and one step of a above it
            // it is not.
            {"must be above zero",
             with(least_exactly_zero, &SviSlice::a, std::nextafter(least_exactly_zero.a, 0.0)),
             least_exactly_zero},
            // b sigma is the largest double, and one step of sigma beyond it is not.
            {"overflows a double", {0.0, largest, 0.0, 0.0, 1.0, 1.0},
             {0.0, largest, 0.0, 0.0, std::nextafter(1.0, 2.0), 1.0}},
        };

        REQUIRE(touchstone::detail::svi_least_total_variance(least_exactly_zero.a,
                                                             least_exactly_zero.b,
                                                             least_exactly_zero.rho,
                                                             least_exactly_zero.sigma)
                == 0.0);
        for (const Straddle& s : straddles) {
            CAPTURE(s.reason);
            const doctest::Contains reason(s.reason);
            CHECK_NOTHROW(touchstone::require_valid(s.accepted));
            CHECK_THROWS_WITH_AS(touchstone::require_valid(s.refused), reason,
                                 std::invalid_argument);
            // Every entry point that takes a slice refuses it the same way.
            CHECK_THROWS_WITH_AS(touchstone::total_variance(s.refused, 0.0), reason,
                                 std::invalid_argument);
            CHECK_THROWS_WITH_AS(touchstone::vol(s.refused, 0.0), reason, std::invalid_argument);
            CHECK_THROWS_WITH_AS(touchstone::butterfly(s.refused, 0.0), reason,
                                 std::invalid_argument);
            CHECK_THROWS_WITH_AS(touchstone::butterfly_test(s.refused), reason,
                                 std::invalid_argument);
            CHECK_NOTHROW(touchstone::total_variance(s.accepted, 0.0));
        }
    }

    TEST_CASE("every refusal of a strike and a forward, at its boundary")
    {
        for (const double good : {smallest, 1.0, largest}) {
            CHECK_NOTHROW(touchstone::log_strike_over_forward(good, 100.0));
            CHECK_NOTHROW(touchstone::log_strike_over_forward(100.0, good));
        }
        for (const double bad : {0.0, -0.0, -smallest, -1.0, infinity, std::nan("")}) {
            CAPTURE(bad);
            CHECK_THROWS_WITH_AS(touchstone::log_strike_over_forward(bad, 100.0),
                                 doctest::Contains("strike must be finite and above zero"),
                                 std::invalid_argument);
            CHECK_THROWS_WITH_AS(touchstone::log_strike_over_forward(100.0, bad),
                                 doctest::Contains("forward must be finite and above zero"),
                                 std::invalid_argument);
        }
    }

    TEST_CASE("a strike below 0.000001 is a strike, not 0.000001")
    {
        // QuantLib values any strike below 1e-6 at 1e-6. Here the two are two
        // strikes, with two volatilities.
        const Reference& skew = reference("skew-365d");
        const double floor = touchstone::vol(
            skew.slice, touchstone::log_strike_over_forward(1e-6, skew.forward));
        const double below = touchstone::vol(
            skew.slice, touchstone::log_strike_over_forward(1e-7, skew.forward));
        CHECK(below > floor);
    }

    TEST_CASE("the refusals a double's range adds, either side of each")
    {
        const SviSlice& base = ordinary;
        const auto refused = [](const auto& call, const char* reason) {
            CHECK_THROWS_WITH_AS(call(), doctest::Contains(reason), std::invalid_argument);
        };

        SUBCASE("k must be finite")
        {
            CHECK_NOTHROW(touchstone::total_variance(base, largest));
            refused([&] { return touchstone::total_variance(base, infinity); }, "k must be finite");
            refused([&] { return touchstone::total_variance(base, std::nan("")); },
                    "k must be finite");
        }

        SUBCASE("k - m must be finite")
        {
            // largest + 2^970 is a tie between the largest double and the next
            // power of two, and rounds to the even one, which is infinity.
            const double edge = std::ldexp(1.0, 970);
            SviSlice near = base;
            near.m = -std::nextafter(edge, 0.0);
            SviSlice beyond = base;
            beyond.m = -edge;
            REQUIRE(std::isfinite(largest - near.m));
            REQUIRE(std::isinf(largest - beyond.m));
            CHECK_NOTHROW(touchstone::total_variance(near, largest));
            refused([&] { return touchstone::total_variance(beyond, largest); },
                    "k - m overflows a double");
        }

        SUBCASE("sqrt((k - m)^2 + sigma^2) must be finite")
        {
            SviSlice wide = base;
            wide.sigma = 1e300;
            SviSlice wider = base;
            wider.sigma = 1e308;
            CHECK_NOTHROW(touchstone::total_variance(wide, largest));
            refused([&] { return touchstone::total_variance(wider, largest); },
                    "sigma^2) overflows a double");
            CHECK_NOTHROW(touchstone::total_variance(wider, 0.0));
        }

        SUBCASE("g must be finite, and so must what it is formed from")
        {
            // w′/4 squared: b of 1e150 leaves it finite and b of 1e300 does not.
            SviSlice steep = base;
            steep.b = 1e150;
            SviSlice steeper = base;
            steeper.b = 1e300;
            CHECK(std::isfinite(touchstone::butterfly(steep, 1.0).g));
            refused([&] { return touchstone::butterfly(steeper, 1.0); }, "g at this k overflows");
            refused([&] { return touchstone::butterfly_test(steeper); }, "g at this k overflows");
            // Its total variance is still a number, and so is its volatility.
            CHECK(std::isfinite(touchstone::total_variance(steeper, 1.0).value));

            // A total variance that overflows is +inf, and g is not formed from it:
            // formed from it, g would be a finite number with nothing behind it.
            SviSlice level = base;
            level.a = largest;
            level.b = 1.0;
            level.rho = 0.0;
            level.sigma = 1.0;
            CHECK(std::isinf(touchstone::total_variance(level, 1e300).value));
            CHECK(std::isinf(touchstone::vol(level, 1e300)));
            const char* saturated = "its slope or its curvature at this k overflows";
            refused([&] { return touchstone::butterfly(level, 1e300); }, saturated);
            // And so for a curvature that overflows where the value does not: a
            // vertex as narrow as a double allows, at the vertex.
            SviSlice narrow = base;
            narrow.sigma = smallest;
            REQUIRE(std::isinf(touchstone::total_variance(narrow, narrow.m).curvature));
            refused([&] { return touchstone::butterfly(narrow, narrow.m); }, saturated);
        }

        SUBCASE("the forward must be representable")
        {
            const QuotedMarket unit{1.0, 0.0, 0.0};
            const auto at_rate = [](double spot, double rate) { return QuotedMarket{spot, rate, 0.0}; };
            const auto forward_refused = [&](QuotedMarket market, double t, const char* reason) {
                refused([&] { return touchstone::forward(market, t); }, reason);
            };
            const char* overflows = "the forward S e^{(r - q)T} overflows";
            CHECK(std::isfinite(touchstone::forward(at_rate(1.0, 709.0), 1.0)));
            forward_refused(at_rate(1.0, 710.0), 1.0, overflows);
            CHECK(touchstone::forward(at_rate(1.0, -745.0), 1.0) > 0.0);
            forward_refused(at_rate(1.0, -746.0), 1.0, "underflows to zero");
            CHECK(touchstone::forward(at_rate(0.0, -746.0), 1.0) == 0.0);
            CHECK(touchstone::forward(at_rate(largest, 0.0), 1.0) == largest);
            forward_refused(at_rate(largest, 1e-15), 1.0, overflows);
            // A growth factor that overflows, or is subnormal, on a spot that brings
            // the forward back into range: formed, and accurately. The references
            // are the spots' doubles times e^{710} and e^{-740}, to 40 digits.
            CHECK(touchstone::testing::relative_error(touchstone::forward(at_rate(1e-300, 710.0), 1.0),
                                                      2.2339947661617111e8)
                  <= 1e-12);
            CHECK(touchstone::testing::relative_error(touchstone::forward(at_rate(1e300, -740.0), 1.0),
                                                      4.1887398800480492e-22)
                  <= 1e-12);
            // r - q overflows, and over no time at all the carry is inf * 0.
            CHECK(touchstone::forward(QuotedMarket{1.0, largest, 0.0}, 0.0) == 1.0);
            forward_refused(QuotedMarket{1.0, largest, -largest}, 0.0, "carry");
            // And the closed form's own rule for each field of the market.
            CHECK(touchstone::forward(unit, 0.0) == 1.0);
            forward_refused({-smallest, 0.0, 0.0}, 1.0, "spot must be finite and non-negative");
            forward_refused({1.0, infinity, 0.0}, 1.0, "rate must be finite");
            forward_refused({1.0, 0.0, std::nan("")}, 1.0, "dividend_yield must be finite");
            forward_refused(unit, -smallest, "expiry_years must be finite and non-negative");
            forward_refused(unit, infinity, "expiry_years must be finite and non-negative");
        }
    }

    TEST_CASE("every refusal of the scan's settings, at its boundary")
    {
        const SviSlice& vogt = reference("vogt").slice;
        const auto accepted = [&](ButterflyTestSettings s) {
            CHECK_NOTHROW(touchstone::require_valid(s));
            CHECK_NOTHROW(touchstone::butterfly_test(vogt, s));
        };
        const auto refused = [&](ButterflyTestSettings s, const char* reason) {
            CHECK_THROWS_WITH_AS(touchstone::require_valid(s), doctest::Contains(reason),
                                 std::invalid_argument);
            CHECK_THROWS_WITH_AS(touchstone::butterfly_test(vogt, s), doctest::Contains(reason),
                                 std::invalid_argument);
        };
        const char* too_few = "at least two points";
        const char* ascending = "lower must be below upper";
        const char* finite = "both ends of the range must be finite";
        accepted({-2.5, 2.5, 2});
        refused({-2.5, 2.5, 1}, too_few);
        refused({-2.5, 2.5, 0}, too_few);
        accepted({1.0, std::nextafter(1.0, 2.0), 3});
        refused({1.0, 1.0, 3}, ascending);
        refused({2.5, -2.5, 3}, ascending);
        refused({-infinity, 2.5, 3}, finite);
        refused({-2.5, std::nan(""), 3}, finite);
        accepted({-largest / 2.0, largest / 2.0, 3});
        refused({-largest / 2.0, std::nextafter(largest / 2.0, largest), 3}, "overflows a double");
    }

    TEST_CASE("nothing in the accepted domain produces a NaN or a total variance at or below zero")
    {
        // Every entry point, over the corners of the domain each accepts: either
        // a refusal, or numbers that are not NaN, a total variance above zero,
        // a g that is finite, and a scan whose stretches lie in its range and
        // agree with its least g. Which verdict a report gives is held by the
        // examples of the other suites, not restated here.
        const std::vector<double> as{-1e300, -1.0, -1e-300, 0.0, 1e-300, 0.04, 1.0, 1e300, largest};
        const std::vector<double> bs{0.0, 1e-300, 0.1, 1.0, 2.0, 1e300, largest};
        const std::vector<double> rhos{-below_one, -0.5, 0.0, 0.5, below_one};
        const std::vector<double> ms{-largest, -1.0, 0.0, 1.0, largest};
        const std::vector<double> sigmas{smallest, 1e-300, 1e-8, 0.1, 1.0, 1e300, largest};
        const std::vector<double> expiries{smallest, 1.0, largest};
        const std::vector<double> fixed_ks{-largest, -1e300, -1e154, -1e10, -2.5, -1.0, -1e-300,
                                           0.0,      1e-300, 1.0,    2.5,   1e10, 1e154, 1e300,
                                           largest};

        std::vector<SviSlice> slices;
        for (const double b : bs) {
            for (const double rho : rhos) {
                for (const double m : ms) {
                    for (const double sigma : sigmas) {
                        for (const double t : expiries) {
                            for (const double a : as) {
                                slices.push_back({a, b, rho, m, sigma, t});
                            }
                        }
                        // And the least total variance at its own edge: a at
                        // minus the wings' contribution, and a few steps above it.
                        double a = -touchstone::detail::svi_least_total_variance(0.0, b, rho, sigma);
                        for (int step = 0; step < 4; ++step) {
                            slices.push_back({a, b, rho, m, sigma, 1.0});
                            a = std::nextafter(a, infinity);
                        }
                    }
                }
            }
        }
        slices.push_back({-0.3204672288959963, 0.6544272020179931, -0.6633865695434463,
                          -0.42756371333245724, 0.6544251283094552, 1.0});

        std::uint64_t accepted = 0;
        std::uint64_t refused = 0;
        std::uint64_t points = 0;
        std::uint64_t k_refused = 0;
        std::uint64_t butterfly_refused = 0;
        std::uint64_t scans = 0;
        std::uint64_t scan_refused = 0;
        std::uint64_t infinite_values = 0;
        std::uint64_t broken = 0;
        std::string first_broken;

        const auto fail = [&](const SviSlice& s, double k, const char* what) {
            if (broken++ == 0) {
                std::ostringstream out;
                out << std::setprecision(17) << what << " at a=" << s.a << " b=" << s.b
                    << " rho=" << s.rho << " m=" << s.m << " sigma=" << s.sigma
                    << " T=" << s.expiry_years << " k=" << k;
                first_broken = out.str();
            }
        };

        for (const SviSlice& s : slices) {
            try {
                touchstone::require_valid(s);
            } catch (const std::invalid_argument&) {
                ++refused;
                continue;
            }
            ++accepted;

            std::vector<double> ks = fixed_ks;
            for (const double k : {s.m, s.m - s.sigma, s.m + s.sigma, std::nextafter(s.m, infinity),
                                   std::nextafter(s.m, -infinity)}) {
                if (std::isfinite(k)) {
                    ks.push_back(k);
                }
            }
            for (const double k : ks) {
                TotalVariance at{};
                try {
                    at = touchstone::total_variance(s, k);
                } catch (const std::invalid_argument&) {
                    ++k_refused;
                    continue;
                }
                ++points;
                if (std::isnan(at.value) || std::isnan(at.slope) || std::isnan(at.curvature)) {
                    fail(s, k, "a NaN from total_variance");
                }
                if (!(at.value > 0.0)) {
                    fail(s, k, "a total variance at or below zero");
                }
                if (!(at.curvature >= 0.0)) {
                    fail(s, k, "a negative curvature");
                }
                if (std::isinf(at.value)) {
                    ++infinite_values;
                }
                const double v = touchstone::vol(s, k);
                if (!(v > 0.0)) {
                    fail(s, k, "a volatility that is a NaN or not above zero");
                }
                // Over a year or more, a volatility is no larger than sqrt(w), so a
                // finite w has a finite volatility.
                if (std::isfinite(at.value) && s.expiry_years >= 1.0 && !std::isfinite(v)) {
                    fail(s, k, "an infinite volatility from a finite total variance");
                }

                touchstone::Butterfly b{};
                try {
                    b = touchstone::butterfly(s, k);
                } catch (const std::invalid_argument&) {
                    ++butterfly_refused;
                    continue;
                }
                if (!std::isfinite(b.g)) {
                    fail(s, k, "a g that is not finite");
                }
                if (std::isnan(b.density)) {
                    fail(s, k, "a NaN density");
                }
                if (b.density != 0.0 && (b.density < 0.0) != (b.g < 0.0)) {
                    fail(s, k, "a density whose sign is not g's");
                }
            }

            // Two ranges every slice shares, and one across its own vertex where a
            // double holds that range.
            const std::vector<ButterflyTestSettings> settings{
                {-2.5, 2.5, 11}, {-largest / 2.0, largest / 2.0, 5},
                {s.m - 3.0 * s.sigma, s.m + 3.0 * s.sigma, 11}};
            for (const ButterflyTestSettings& setting : settings) {
                try {
                    touchstone::require_valid(setting);
                } catch (const std::invalid_argument&) {
                    continue;
                }
                ++scans;
                ButterflyTestReport r{};
                try {
                    r = touchstone::butterfly_test(s, setting);
                } catch (const std::invalid_argument&) {
                    ++scan_refused;
                    continue;
                }
                if (!std::isfinite(r.least_g) || std::isnan(r.least_g_at)
                    || std::isnan(r.left_wing_slope) || std::isnan(r.right_wing_slope)) {
                    fail(s, setting.lower, "a scan's report with a NaN or an infinite least g");
                }
                if ((r.least_g < 0.0) == r.negative_stretches.empty()) {
                    fail(s, setting.lower, "a least g whose sign disagrees with the stretches");
                }
                for (const auto& stretch : r.negative_stretches) {
                    if (!(setting.lower <= stretch.lower && stretch.lower <= stretch.upper
                          && stretch.upper <= setting.upper)) {
                        fail(s, setting.lower, "a stretch outside the range, or backwards");
                    }
                }
            }
        }

        MESSAGE("slice sweep: " << accepted << " slices accepted, " << refused << " refused; "
                                << points << " points valued, " << k_refused
                                << " k refused as unrepresentable, " << infinite_values
                                << " total variances saturated at +inf; " << butterfly_refused
                                << " butterflies refused; " << scans << " scans, " << scan_refused
                                << " refused");
        if (broken > 0) {
            MESSAGE(broken << " broken, the first: " << first_broken);
        }
        CHECK(broken == 0);
        CHECK(accepted > 10'000);
        CHECK(refused > 0);
        CHECK(k_refused > 0);
        CHECK(butterfly_refused > 0);
        CHECK(scan_refused > 0);
    }

    TEST_CASE("the forward and the coordinate over the corners of their domains")
    {
        const std::vector<double> positives{smallest, 1e-300, 1e-8, 1.0, 100.0, 1e300, largest};
        std::uint64_t coordinates = 0;
        for (const double strike : positives) {
            for (const double f : positives) {
                const double k = touchstone::log_strike_over_forward(strike, f);
                CAPTURE(strike);
                CAPTURE(f);
                CHECK(std::isfinite(k));
                CHECK((k > 0.0) == (strike > f));
                CHECK((k == 0.0) == (strike == f));
                ++coordinates;
            }
        }

        const std::vector<double> spots{0.0, smallest, 1e-300, 1.0, 100.0, 1e300, largest};
        const std::vector<double> rates{-largest, -700.0, -0.05, 0.0, 0.05, 700.0, largest};
        const std::vector<double> times{0.0, smallest, 1.0, 1e300, largest};
        std::uint64_t formed = 0;
        std::uint64_t refused = 0;
        std::uint64_t broken = 0;
        for (const double spot : spots) {
            for (const double r : rates) {
                for (const double q : rates) {
                    for (const double t : times) {
                        double f{};
                        try {
                            f = touchstone::forward({spot, r, q}, t);
                        } catch (const std::invalid_argument&) {
                            ++refused;
                            continue;
                        }
                        ++formed;
                        if (!std::isfinite(f) || f < 0.0 || ((spot > 0.0) != (f > 0.0))) {
                            ++broken;
                        }
                    }
                }
            }
        }
        MESSAGE("coordinate sweep: " << coordinates << " pairs; forward sweep: " << formed
                                     << " formed, " << refused << " refused");
        CHECK(broken == 0);
        CHECK(formed > 0);
        CHECK(refused > 0);
    }
}

// --- The fit of a slice to quotes ---------------------------------------------
//
// Held to exact slices, which it must recover; to the generated market's quotes,
// within ten basis points; and to QuantLib's own fit of the same quotes, in
// `golden/svi_fit.json`, within one. Then where it lands, which limits it names,
// that what it returns is sound, every limit as a setting, every refusal at its
// boundary, and a sweep for a NaN.

#ifndef TOUCHSTONE_SVI_FIT_PATH
#error "TOUCHSTONE_SVI_FIT_PATH must name golden/svi_fit.json; tests/CMakeLists defines it."
#endif

namespace {

using touchstone::SviFit;
using touchstone::SviFitLimits;
using touchstone::SviFitSettings;
using touchstone::SviQuote;
using touchstone::testing::days_per_year;

/// One expiry of the generated market: its quotes in the file's order.
struct MarketExpiry {
    int days{};
    double years{};
    double forward{};
    std::vector<double> strikes;
    std::vector<double> vols;
};

std::vector<MarketExpiry> load_market_expiries()
{
    std::vector<MarketExpiry> expiries;
    for (const auto& quote : market_file().quotes) {
        const int days = quote.at("expiry_days").get<int>();
        if (expiries.empty() || expiries.back().days != days) {
            expiries.push_back(MarketExpiry{days, quote.at("expiry_years").get<double>(),
                                            quote.at("forward").get<double>(), {}, {}});
        }
        expiries.back().strikes.push_back(quote.at("strike").get<double>());
        expiries.back().vols.push_back(quote.at("vol").get<double>());
    }
    return expiries;
}

const std::vector<MarketExpiry>& market_expiries()
{
    static const std::vector<MarketExpiry> expiries = load_market_expiries();
    return expiries;
}

const MarketExpiry& market_expiry(int days)
{
    for (const MarketExpiry& expiry : market_expiries()) {
        if (expiry.days == days) {
            return expiry;
        }
    }
    throw std::runtime_error("market file: no expiry of " + std::to_string(days) + " days");
}

/// The market's expiry at the slice's own expiry.
const MarketExpiry& market_expiry_of(const SviSlice& slice)
{
    return market_expiry(static_cast<int>(std::lround(slice.expiry_years * days_per_year)));
}

/// QuantLib's fit: its fitted volatility at each quote, in the market's order.
struct FitFile {
    std::string market;
    double tolerance{};
    std::vector<int> days;
    std::vector<double> strikes;
    std::vector<double> vols;
};

FitFile load_fit_file()
{
    using touchstone::testing::fixture_path;
    const std::string path = fixture_path("TOUCHSTONE_SVI_FIT_PATH", TOUCHSTONE_SVI_FIT_PATH);
    const nlohmann::json document = touchstone::testing::read_json(path, "fit file");
    touchstone::testing::require_schema(document, "touchstone/golden/svi_fit@1", "fit file");
    FitFile file{};
    file.market = document.at("market").get<std::string>();
    file.tolerance = document.at("tolerances").at("fitted_vol").get<double>();
    for (const auto& row : document.at("fits")) {
        file.days.push_back(row.at("expiry_days").get<int>());
        file.strikes.push_back(row.at("strike").get<double>());
        file.vols.push_back(row.at("vol").get<double>());
    }
    return file;
}

const FitFile& fit_file()
{
    static const FitFile file = load_fit_file();
    return file;
}

/// Quotes at `strikes`, at `forward`, with the volatilities `vols`.
std::vector<SviQuote> quotes_at(const std::vector<double>& strikes, double forward,
                                const std::vector<double>& vols)
{
    std::vector<SviQuote> quotes;
    for (std::size_t i = 0; i < strikes.size(); ++i) {
        quotes.push_back(
            SviQuote{touchstone::log_strike_over_forward(strikes[i], forward), vols[i]});
    }
    return quotes;
}

std::vector<SviQuote> market_quotes(const MarketExpiry& expiry)
{
    return quotes_at(expiry.strikes, expiry.forward, expiry.vols);
}

/// The volatilities of `slice` at `strikes` and `forward`, by the library's own
/// `vol`, each times `scale`.
std::vector<double> vols_of(const SviSlice& slice, const std::vector<double>& strikes,
                            double forward, double scale = 1.0)
{
    std::vector<double> vols;
    for (const double strike : strikes) {
        vols.push_back(
            scale * touchstone::vol(slice, touchstone::log_strike_over_forward(strike, forward)));
    }
    return vols;
}

/// `slice` sampled at `strikes` and `forward`: quotes it fits exactly.
std::vector<SviQuote> sampled(const SviSlice& slice, const std::vector<double>& strikes,
                              double forward)
{
    return quotes_at(strikes, forward, vols_of(slice, strikes, forward));
}

SviFit fit(const std::vector<SviQuote>& quotes, double years, const SviFitSettings& settings = {})
{
    return touchstone::fit_svi_slice(quotes, years, settings);
}

/// The five numbers of a slice, each with its name.
struct Parameter {
    const char* name;
    double SviSlice::*field;
};
constexpr Parameter parameters[] = {{"a", &SviSlice::a},
                                     {"b", &SviSlice::b},
                                     {"rho", &SviSlice::rho},
                                     {"m", &SviSlice::m},
                                     {"sigma", &SviSlice::sigma}};

/// The five numbers' scaled errors, each observed into `worst` under `label`.
void observe_parameters(Worst& worst, const std::string& label, const SviSlice& found,
                        const SviSlice& expected)
{
    for (const Parameter& p : parameters) {
        worst.observe(scaled_error(found.*(p.field), expected.*(p.field)),
                      Where{label, expected.*(p.field), p.name});
    }
}

/// The largest and the root-mean-square `|vol(slice, k_i) − vol_i|` over
/// `quotes`, summed in their order.
struct VolErrors {
    double largest{};
    double rms{};
};

VolErrors vol_errors(const SviSlice& slice, const std::vector<SviQuote>& quotes)
{
    VolErrors errors{};
    double sum_of_squares = 0.0;
    for (const SviQuote& q : quotes) {
        const double error = touchstone::vol(slice, q.k) - q.vol;
        errors.largest = std::max(errors.largest, std::abs(error));
        sum_of_squares += error * error;
    }
    errors.rms = std::sqrt(sum_of_squares / static_cast<double>(quotes.size()));
    return errors;
}

/// The sum the fit minimises, formed from the slice: each quote's error in total
/// variance over `2 vol T`, squared.
double first_order_objective(const SviSlice& slice, const std::vector<SviQuote>& quotes)
{
    double sum = 0.0;
    for (const SviQuote& q : quotes) {
        const double error =
            (touchstone::total_variance(slice, q.k).value
             - touchstone::detail::total_variance(q.vol, slice.expiry_years))
            / touchstone::detail::total_variance_per_vol(q.vol, slice.expiry_years);
        sum += error * error;
    }
    return sum;
}

/// The largest quoted total variance, `max vol_i² T`.
double largest_total_variance(const std::vector<SviQuote>& quotes, double years)
{
    double most = 0.0;
    for (const SviQuote& q : quotes) {
        most = std::max(most, touchstone::detail::total_variance(q.vol, years));
    }
    return most;
}

std::string to_string(const SviFitLimits& on)
{
    std::string named;
    const auto add = [&](bool sits, const char* name) {
        if (sits) {
            named += named.empty() ? name : std::string(", ") + name;
        }
    };
    add(on.rho, "rho");
    add(on.left_wing, "left wing");
    add(on.right_wing, "right wing");
    add(on.sigma, "sigma");
    add(on.a_floor, "a floor");
    add(on.a_ceiling, "a ceiling");
    add(on.flat, "flat");
    return named.empty() ? "none" : named;
}

/// Where an independent implementation of the same method, in Python, lands on
/// the market: `(a, b, rho, m, sigma)` and the root-mean-square error, recorded
/// to six digits.
struct Landing {
    int days;
    SviSlice slice;
    double rms_error;
};

std::vector<Landing> recorded_landings()
{
    const auto at = [](int days, double a, double b, double rho, double m, double sigma,
                       double rms) {
        return Landing{days, SviSlice{a, b, rho, m, sigma, market_expiry(days).years}, rms};
    };
    return {at(91, 0.004625, 0.014446, -0.999, 0.109620, 0.047439, 0.000466696),
            at(182, 0.009373, 0.025005, -0.980592, 0.138072, 0.078581, 0.000354718),
            at(365, 0.016520, 0.043276, -0.811601, 0.217123, 0.179724, 0.000163436),
            at(730, 0.024501, 0.065787, -0.674178, 0.393791, 0.407916, 0.0000141393)};
}

/// The fit of each expiry of the market at the default settings, made once.
const std::vector<SviFit>& market_fits()
{
    static const std::vector<SviFit> fits = [] {
        std::vector<SviFit> out;
        for (const MarketExpiry& expiry : market_expiries()) {
            out.push_back(fit(market_quotes(expiry), expiry.years));
        }
        return out;
    }();
    return fits;
}

/// One value an expiry, on one line: `91d 0.000821, 182d ...`.
std::string by_expiry(const std::vector<double>& values)
{
    std::ostringstream out;
    out << std::setprecision(6);
    for (std::size_t i = 0; i < values.size(); ++i) {
        out << (i == 0 ? "" : ", ") << market_expiries()[i].days << "d " << values[i];
    }
    return out.str();
}

}  // namespace

TEST_SUITE("svi-fit")
{
    TEST_CASE("the fit file is QuantLib's fit of the market these tests read")
    {
        const FitFile& file = fit_file();
        const std::string market = touchstone::testing::fixture_path(
            "TOUCHSTONE_HESTON_QUOTES_PATH", TOUCHSTONE_HESTON_QUOTES_PATH);
        CHECK(market.substr(market.find_last_of("/\\") + 1) == file.market);
        std::size_t row = 0;
        for (const MarketExpiry& expiry : market_expiries()) {
            for (const double strike : expiry.strikes) {
                REQUIRE(row < file.days.size());
                CHECK(file.days[row] == expiry.days);
                CHECK(file.strikes[row] == strike);
                ++row;
            }
        }
        CHECK(row == file.days.size());
    }

    TEST_CASE("an exact slice sampled at the market's strikes is recovered")
    {
        constexpr double tolerance = 1e-9;
        Worst worst;
        const auto recover = [&](const char* label, const MarketExpiry& expiry) {
            const SviSlice& exact = reference(label).slice;
            const SviFit found =
                fit(sampled(exact, expiry.strikes, expiry.forward), exact.expiry_years);
            CHECK(found.slice.expiry_years == exact.expiry_years);
            observe_parameters(worst, label, found.slice, exact);
        };
        for (const char* label : {"skew-91d", "skew-182d", "skew-365d", "skew-730d"}) {
            recover(label, market_expiry_of(reference(label).slice));
        }
        recover("symmetric", market_expiry(365));
        CHECK(worst.value() <= tolerance);
        MESSAGE(report("the five numbers of an exact slice, scaled", worst, tolerance));
    }

    TEST_CASE("the fitted volatility at each of the market's quotes, and the report's sums")
    {
        constexpr double tolerance = 0.001;
        std::vector<double> worst;
        for (std::size_t i = 0; i < market_expiries().size(); ++i) {
            const SviFit& found = market_fits()[i];
            const std::vector<SviQuote> quotes = market_quotes(market_expiries()[i]);
            const VolErrors errors = vol_errors(found.slice, quotes);
            worst.push_back(errors.largest);
            CHECK(found.report.max_error == errors.largest);
            CHECK(found.report.rms_error == errors.rms);
            CHECK(found.report.objective
                  == doctest::Approx(first_order_objective(found.slice, quotes)).epsilon(1e-6));
            CHECK(worst.back() <= tolerance);
        }
        MESSAGE("fitted vol against the market's quotes, worst by expiry: "
                << by_expiry(worst) << "; against " << tolerance);
    }

    TEST_CASE("the fitted volatility against QuantLib's own fit, at each quote")
    {
        const FitFile& file = fit_file();
        std::vector<double> worst(market_expiries().size(), 0.0);
        std::size_t row = 0;
        for (std::size_t i = 0; i < market_expiries().size(); ++i) {
            const MarketExpiry& expiry = market_expiries()[i];
            for (const double strike : expiry.strikes) {
                const double ours = touchstone::vol(
                    market_fits()[i].slice,
                    touchstone::log_strike_over_forward(strike, expiry.forward));
                worst[i] = std::max(worst[i], std::abs(ours - file.vols[row]));
                ++row;
            }
            CHECK(worst[i] <= file.tolerance);
        }
        MESSAGE("fitted vol against QuantLib's fit, worst by expiry: "
                << by_expiry(worst) << "; against " << file.tolerance);
    }

    TEST_CASE("where the fit lands on the market, and the limits it names")
    {
        constexpr double tolerance = 1e-3;
        std::ostringstream landed;
        landed << std::setprecision(9);
        Worst worst;
        const std::vector<Landing> landings = recorded_landings();
        REQUIRE(landings.size() == market_expiries().size());
        for (std::size_t i = 0; i < landings.size(); ++i) {
            const Landing& expected = landings[i];
            const SviFit& found = market_fits()[i];
            REQUIRE(market_expiries()[i].days == expected.days);
            observe_parameters(worst, std::to_string(expected.days) + "d", found.slice,
                               expected.slice);

            // A larger sum of squares than the recorded one, beyond the rounding
            // of its six digits, would be a worse fit.
            const auto n = static_cast<double>(market_expiries()[i].strikes.size());
            const double ours = n * found.report.rms_error * found.report.rms_error;
            const double theirs = n * expected.rms_error * expected.rms_error;
            CHECK(found.report.rms_error <= expected.rms_error * (1.0 + 1e-5));

            // At 91 days rho is on its limit, and nothing else anywhere is.
            SviFitLimits named{};
            named.rho = expected.days == 91;
            CHECK(to_string(found.report.on_limit) == to_string(named));

            landed << "\n    " << expected.days << "d: a " << found.slice.a << ", b "
                   << found.slice.b << ", rho " << found.slice.rho << ", m " << found.slice.m
                   << ", sigma " << found.slice.sigma << "; rms " << found.report.rms_error
                   << ", sum of squares " << ours << " (recorded " << theirs << "); max "
                   << found.report.max_error << "; on its limits: "
                   << to_string(found.report.on_limit) << "; " << found.report.evaluations
                   << " evaluations from " << found.report.starts << " starts";
        }
        CHECK(worst.value() <= tolerance);
        MESSAGE(report("the fit's five numbers against the recorded landing's, scaled", worst,
                       tolerance)
                << landed.str());
    }

    TEST_CASE("the fitted slices are valid, and the butterfly test finds nothing")
    {
        std::vector<double> least_g;
        for (const SviFit& found : market_fits()) {
            CHECK_NOTHROW(touchstone::require_valid(found.slice));
            const ButterflyTestReport scan = touchstone::butterfly_test(found.slice);
            CHECK(scan.verdict == ButterflyVerdict::NoneFound);
            least_g.push_back(scan.least_g);
        }
        MESSAGE("least g of each fitted slice: " << by_expiry(least_g));
    }

    TEST_CASE("vogt, outside the limits, is not recovered, and the report says why")
    {
        const Reference& vogt = reference("vogt");
        const std::vector<SviQuote> quotes =
            sampled(vogt.slice, slice_file().strikes, vogt.forward);

        const SviFit held = fit(quotes, vogt.slice.expiry_years);
        CHECK(held.slice.a == 0.0);
        CHECK(to_string(held.report.on_limit) == "a floor");
        CHECK(held.report.max_error == doctest::Approx(0.024).epsilon(0.05));

        constexpr double tolerance = 1e-9;
        SviFitSettings below{};
        below.min_a = -0.1;
        const SviFit freed = fit(quotes, vogt.slice.expiry_years, below);
        Worst worst;
        observe_parameters(worst, "vogt", freed.slice, vogt.slice);
        CHECK(to_string(freed.report.on_limit) == "none");
        CHECK(worst.value() <= tolerance);
        MESSAGE("vogt at the defaults: a " << held.slice.a << ", on its limits: "
                                           << to_string(held.report.on_limit)
                                           << ", largest error " << held.report.max_error
                                           << "\n    "
                                           << report("vogt with a floor of -0.1, its five numbers",
                                                     worst, tolerance));
    }

    TEST_CASE("exact slices at the 41 wide strikes are recovered")
    {
        constexpr double tolerance = 1e-9;
        Worst worst;
        for (const char* label : {"skew-365d", "symmetric", "fails-near-the-money"}) {
            const Reference& r = reference(label);
            const SviFit found =
                fit(sampled(r.slice, slice_file().strikes, r.forward), r.slice.expiry_years);
            observe_parameters(worst, label, found.slice, r.slice);
        }
        CHECK(worst.value() <= tolerance);
        MESSAGE(report("wide strikes, the five numbers, scaled", worst, tolerance));
    }

    TEST_CASE("a slice far wider than its quotes is recovered at its sigma")
    {
        // At a sigma of 300, sqrt(y² + 1) is 1 to within a part in a million
        // over the quotes, and the inner problem's columns for A and c are that
        // nearly the same: the solve must still tell them apart.
        // sigma is held at the slice's own, so that only the inner problem is
        // asked to be exact.
        const MarketExpiry& expiry = market_expiry(365);
        const SviSlice wide{0.02, 0.0002, -0.3, 0.05, 300.0, expiry.years};
        SviFitSettings at_its_sigma{};
        at_its_sigma.min_sigma = wide.sigma;
        at_its_sigma.start_sigma = {wide.sigma};
        const SviFit found =
            fit(sampled(wide, expiry.strikes, expiry.forward), expiry.years, at_its_sigma);
        CHECK(found.report.on_limit.sigma);
        CHECK(found.report.max_error <= 1e-9);
        MESSAGE("a slice of sigma 300 at the market's strikes: largest error "
                << found.report.max_error << ", a " << found.slice.a << " against " << wide.a);
    }

    TEST_CASE("a wing pushed past its limit is held below it, and named")
    {
        // The wing-slope slices have right-hand slopes of 2, 3 and 4; mirrored
        // about k = 0, each has that slope on the left.
        std::ostringstream fitted_slopes;
        fitted_slopes << std::setprecision(17);
        for (const char* label : {"wing-slope-2", "wing-slope-3", "wing-slope-4"}) {
            for (const bool mirrored : {false, true}) {
                CAPTURE(label);
                CAPTURE(mirrored);
                const Reference& r = reference(label);
                SviSlice steep = r.slice;
                if (mirrored) {
                    steep.rho = -steep.rho;
                    steep.m = -steep.m;
                }
                const SviFit found =
                    fit(sampled(steep, slice_file().strikes, r.forward), steep.expiry_years);
                const ButterflyTestReport scan = touchstone::butterfly_test(found.slice);
                CHECK_FALSE(scan.left_wing_too_steep);
                CHECK_FALSE(scan.right_wing_too_steep);
                CHECK(found.report.on_limit.right_wing == !mirrored);
                CHECK(found.report.on_limit.left_wing == mirrored);
                const double held = mirrored ? scan.left_wing_slope : scan.right_wing_slope;
                CHECK(held >= touchstone::wing_slope_bound * (1.0 - 1e-11));
                fitted_slopes << "\n    " << label << (mirrored ? " mirrored" : "") << ": "
                              << held;
            }
        }
        MESSAGE("the steep wing's slope as fitted, below " << touchstone::wing_slope_bound << ":"
                                                           << fitted_slopes.str());
    }

    TEST_CASE("every limit is a setting")
    {
        // |rho| at most 0.95 instead of 0.999.
        SviFitSettings rho{};
        rho.max_abs_rho = 0.95;
        std::vector<double> errors;
        for (const int days : {91, 182}) {
            const MarketExpiry& expiry = market_expiry(days);
            const SviFit found = fit(market_quotes(expiry), expiry.years, rho);
            CHECK(found.slice.rho == -0.95);
            CHECK(to_string(found.report.on_limit) == "rho");
            errors.push_back(found.report.max_error);
        }
        CHECK(errors[0] == doctest::Approx(0.000837).epsilon(0.01));
        CHECK(errors[1] == doctest::Approx(0.000724).epsilon(0.01));

        const MarketExpiry& year = market_expiry(365);
        const std::vector<SviQuote> quotes = market_quotes(year);
        // Each of the others set to bind where the 365-day fit lands, at a sigma
        // of 0.180, an a of 0.0165 and a left wing of 0.08. Holding one limit
        // can put the answer on another, and the report names those too.
        std::ostringstream named;
        const auto held = [&](auto change, bool SviFitLimits::*limit, const char* what,
                              double largest_error) {
            CAPTURE(what);
            SviFitSettings settings{};
            change(settings);
            const SviFit found = fit(quotes, year.years, settings);
            CHECK(found.report.on_limit.*limit);
            CHECK(found.report.max_error == doctest::Approx(largest_error).epsilon(0.01));
            named << "\n    " << what << ": on " << to_string(found.report.on_limit)
                  << ", largest error " << found.report.max_error;
            return found.slice;
        };
        const SviSlice floored = held([](SviFitSettings& s) { s.min_sigma = 0.3; },
                                      &SviFitLimits::sigma, "sigma at least 0.3", 0.00154064);
        CHECK(floored.sigma == 0.3);
        // The m found is the best at that sigma, not the best at a narrower
        // one: moved either way, with the other numbers kept, it fits worse.
        const auto moved = [&](double by) {
            SviSlice other = floored;
            other.m += by;
            return first_order_objective(other, quotes);
        };
        CHECK(moved(1e-5) > moved(0.0));
        CHECK(moved(-1e-5) > moved(0.0));
        // A start below the floor starts on it.
        CHECK(held(
                  [](SviFitSettings& s) {
                      s.min_sigma = 0.3;
                      s.start_sigma = {0.001};
                  },
                  &SviFitLimits::sigma, "sigma at least 0.3, from a start below it", 0.00154064)
                  .sigma
              == 0.3);
        CHECK(held([](SviFitSettings& s) { s.min_a = 0.02; }, &SviFitLimits::a_floor,
                   "a at least 0.02", 0.000992355)
                  .a
              == 0.02);
        CHECK(held([](SviFitSettings& s) { s.max_a_over_largest_total_variance = 0.1; },
                   &SviFitLimits::a_ceiling, "a at most a tenth of the largest total variance",
                   0.000862855)
                  .a
              == 0.1 * largest_total_variance(quotes, year.years));
        const SviSlice gentle = held([](SviFitSettings& s) { s.max_wing_slope = 0.05; },
                                     &SviFitLimits::left_wing, "each wing below 0.05", 0.0285092);
        CHECK(touchstone::detail::svi_left_wing_slope(gentle.b, gentle.rho) < 0.05);
        CHECK(touchstone::detail::svi_right_wing_slope(gentle.b, gentle.rho) < 0.05);

        // Both wings at once: the symmetric slice's are 0.08, and held below
        // 0.04 the answer sits on both, which puts rho at 0.
        SviFitSettings both{};
        both.max_wing_slope = 0.04;
        const Reference& symmetric = reference("symmetric");
        const SviFit level = fit(sampled(symmetric.slice, slice_file().strikes, symmetric.forward),
                                 symmetric.slice.expiry_years, both);
        CHECK(level.report.on_limit.left_wing);
        CHECK(level.report.on_limit.right_wing);
        CHECK(level.slice.rho == 0.0);
        CHECK(level.slice.b < 0.04);
        CHECK(level.slice.b >= 0.04 * (1.0 - 1e-11));
        named << "\n    the symmetric slice, each wing below 0.04: on "
              << to_string(level.report.on_limit) << ", largest error " << level.report.max_error;

        // With rho held at 0, a smile that curves down, the same on each side of
        // k = 0, can only be fitted flat: c may not go below zero, where the
        // slice would curve down with it.
        SviFitSettings upright{};
        upright.max_abs_rho = 0.0;
        std::vector<SviQuote> frowning;
        for (int i = -4; i <= 4; ++i) {
            const double k = 0.1 * i;
            frowning.push_back(SviQuote{k, 0.3 - 0.5 * k * k});
        }
        const SviFit flat = fit(frowning, 1.0, upright);
        CHECK(flat.report.on_limit.flat);
        CHECK(flat.slice.b == 0.0);
        CHECK(flat.slice.rho == 0.0);
        CHECK(flat.report.objective
              == doctest::Approx(first_order_objective(flat.slice, frowning)).epsilon(1e-6));
        named << "\n    a frown with rho held at 0: on " << to_string(flat.report.on_limit)
              << ", largest error " << flat.report.max_error;

        // Five quotes are the default least; six can be asked for.
        SviFitSettings six{};
        six.min_quotes = 6;
        const std::vector<SviQuote> five(quotes.begin(), quotes.begin() + 5);
        CHECK_NOTHROW((void)fit(five, year.years));
        CHECK_THROWS_WITH_AS((void)fit(five, year.years, six),
                             doctest::Contains("at least min_quotes"), std::invalid_argument);

        MESSAGE("|rho| at most 0.95: largest errors " << errors[0] << " at 91d and " << errors[1]
                                                      << " at 182d; at 365d," << named.str());
    }

    TEST_CASE("every refusal, at its boundary")
    {
        const MarketExpiry& expiry = market_expiry(365);
        const std::vector<SviQuote> quotes = market_quotes(expiry);
        const std::vector<SviQuote> five(quotes.begin(), quotes.begin() + 5);
        const std::vector<SviQuote> four(quotes.begin(), quotes.begin() + 4);
        const double years = expiry.years;

        const auto refused = [&](const std::vector<SviQuote>& q, double t,
                                 const SviFitSettings& s, const char* reason) {
            CAPTURE(reason);
            CHECK_THROWS_WITH_AS((void)fit(q, t, s), doctest::Contains(reason),
                                 std::invalid_argument);
        };
        const auto accepted = [&](const std::vector<SviQuote>& q, double t,
                                  const SviFitSettings& s) {
            CHECK_NOTHROW((void)fit(q, t, s));
        };
        const auto five_with = [&](std::size_t i, SviQuote changed) {
            std::vector<SviQuote> q = five;
            q[i] = changed;
            return q;
        };
        const auto vol_at_2 = [&](double v) { return five_with(2, SviQuote{five[2].k, v}); };
        const auto k_at_2 = [&](double k) { return five_with(2, SviQuote{k, five[2].vol}); };
        const SviFitSettings defaults{};

        // How many, and where.
        accepted(five, years, defaults);
        refused(four, years, defaults, "at least min_quotes");
        refused(five_with(4, SviQuote{five[3].k, five[4].vol}), years, defaults, "at the same k");
        accepted(five_with(4, SviQuote{std::nextafter(five[3].k, five[4].k), five[4].vol}), years,
                 defaults);
        refused(k_at_2(infinity), years, defaults, "k must be finite");
        refused(k_at_2(std::nan("")), years, defaults, "k must be finite");

        // The volatility: above zero and finite, with a total variance a double
        // holds above zero.
        const char* positive = "vol must be finite and above zero";
        for (const double bad : {0.0, -0.0, -smallest, infinity, std::nan("")}) {
            refused(vol_at_2(bad), years, defaults, positive);
        }
        accepted(vol_at_2(1e-100), years, defaults);
        refused(vol_at_2(1e-200), years, defaults, "cannot hold a quote's total variance");
        accepted(vol_at_2(1e100), years, defaults);
        refused(vol_at_2(1e200), years, defaults, "cannot hold a quote's total variance");
        // Where 2 vol T overflows and vol² T does not.
        constexpr double far = 1.5e308;
        REQUIRE(std::isfinite(touchstone::detail::total_variance(0.9, far)));
        refused(vol_at_2(0.9), far, defaults, "cannot hold a quote's total variance");

        // The expiry.
        const char* expiry_reason = "expiry_years must be finite and above zero";
        for (const double bad : {0.0, -smallest, -years, infinity, std::nan("")}) {
            refused(five, bad, defaults, expiry_reason);
        }
        accepted(five, 1e-100, defaults);

        // Each setting.
        const auto with = [](auto change) {
            SviFitSettings s{};
            change(s);
            return s;
        };
        const auto setting_refused = [&](const SviFitSettings& s, const char* reason) {
            CAPTURE(reason);
            CHECK_THROWS_WITH_AS(touchstone::require_valid(s), doctest::Contains(reason),
                                 std::invalid_argument);
            refused(five, years, s, reason);
        };
        const auto setting_accepted = [&](const SviFitSettings& s) {
            CHECK_NOTHROW(touchstone::require_valid(s));
            accepted(five, years, s);
        };
        setting_accepted(defaults);
        setting_refused(with([](SviFitSettings& s) { s.max_abs_rho = std::nan(""); }),
                        "max_abs_rho");
        setting_refused(with([](SviFitSettings& s) { s.max_wing_slope = std::nan(""); }),
                        "max_wing_slope");
        setting_refused(with([](SviFitSettings& s) { s.min_sigma = std::nan(""); }), "min_sigma");
        setting_refused(with([](SviFitSettings& s) { s.start_m = {std::nan("")}; }),
                        "every start_m must be in [-1, 1]");
        setting_refused(with([](SviFitSettings& s) { s.start_sigma = {infinity}; }),
                        "every start_sigma");
        setting_refused(with([](SviFitSettings& s) { s.max_abs_rho = 1.0; }), "max_abs_rho");
        setting_accepted(with([](SviFitSettings& s) { s.max_abs_rho = below_one; }));
        setting_accepted(with([](SviFitSettings& s) { s.max_abs_rho = 0.0; }));
        setting_refused(with([](SviFitSettings& s) { s.max_abs_rho = -smallest; }),
                        "max_abs_rho");
        setting_refused(
            with([](SviFitSettings& s) { s.max_wing_slope = std::nextafter(2.0, 3.0); }),
            "max_wing_slope");
        setting_accepted(with([](SviFitSettings& s) { s.max_wing_slope = 2.0; }));
        setting_refused(with([](SviFitSettings& s) { s.max_wing_slope = 0.0; }),
                        "max_wing_slope");
        setting_refused(with([](SviFitSettings& s) { s.min_sigma = 0.0; }), "min_sigma");
        setting_accepted(with([](SviFitSettings& s) { s.min_sigma = smallest; }));
        setting_refused(with([](SviFitSettings& s) { s.min_sigma = infinity; }), "min_sigma");
        setting_refused(with([](SviFitSettings& s) { s.min_a = -infinity; }),
                        "min_a must be finite");
        setting_refused(with([](SviFitSettings& s) { s.min_a = std::nan(""); }),
                        "min_a must be finite");
        setting_refused(
            with([](SviFitSettings& s) { s.max_a_over_largest_total_variance = 0.0; }),
            "max_a_over_largest_total_variance");
        setting_refused(
            with([](SviFitSettings& s) { s.max_a_over_largest_total_variance = infinity; }),
            "max_a_over_largest_total_variance");
        setting_refused(with([](SviFitSettings& s) { s.min_quotes = 2; }),
                        "min_quotes must be at least three");
        setting_accepted(with([](SviFitSettings& s) { s.min_quotes = 3; }));
        setting_refused(with([](SviFitSettings& s) { s.start_m.clear(); }),
                        "at least one start_m and one start_sigma");
        setting_refused(with([](SviFitSettings& s) { s.start_sigma.clear(); }),
                        "at least one start_m and one start_sigma");
        setting_refused(with([](SviFitSettings& s) { s.start_m = {std::nextafter(1.0, 2.0)}; }),
                        "every start_m must be in [-1, 1]");
        setting_accepted(with([](SviFitSettings& s) { s.start_m = {1.0, -1.0}; }));
        setting_refused(with([](SviFitSettings& s) { s.start_sigma = {0.0}; }),
                        "every start_sigma");
        setting_refused(with([](SviFitSettings& s) { s.search.initial_step = 0.0; }),
                        "initial_step");

        // The floor on a above its ceiling, for these quotes.
        const double ceiling = largest_total_variance(five, years);
        refused(five, years,
                with([&](SviFitSettings& s) { s.min_a = std::nextafter(ceiling, 1.0); }),
                "floor on a is above its ceiling");
        accepted(five, years, with([&](SviFitSettings& s) { s.min_a = ceiling; }));

        // The ceiling on a, the largest vol² T times its setting, overflowing.
        const std::vector<SviQuote> high = vol_at_2(1e100);
        accepted(high, years,
                 with([](SviFitSettings& s) { s.max_a_over_largest_total_variance = 1e100; }));
        refused(high, years,
                with([](SviFitSettings& s) { s.max_a_over_largest_total_variance = 1e300; }),
                "the ceiling on a overflows");
    }

    TEST_CASE("the best of the starts is the answer")
    {
        // A smile with three dips, of which one slice can follow only one. From
        // the three starts below, the first and the last land in the middle dip
        // and the second in the left one, which fits better: the answer must be
        // the second's, though it is neither the first start nor the last.
        const double forward = 100.0;
        std::vector<double> strikes;
        std::vector<double> vols;
        for (double strike = 60.0; strike <= 160.0; strike += 5.0) {
            const double k = touchstone::log_strike_over_forward(strike, forward);
            const double left = (k + 0.35) * (k + 0.35) + 0.006;
            const double middle = (k - 0.05) * (k - 0.05);
            const double right = (k - 0.4) * (k - 0.4) + 0.006;
            strikes.push_back(strike);
            vols.push_back(0.2 + 0.8 * std::min({left, middle, right}));
        }
        const std::vector<SviQuote> quotes = quotes_at(strikes, forward, vols);
        SviFitSettings three{};
        three.start_m = {0.0, -0.5, 0.5};
        three.start_sigma = {0.2};
        const SviFit all = fit(quotes, 1.0, three);

        std::vector<SviFit> alone;
        for (const double m : three.start_m) {
            SviFitSettings one = three;
            one.start_m = {m};
            alone.push_back(fit(quotes, 1.0, one));
        }
        REQUIRE(alone.size() == 3);
        CHECK(alone[0].report.objective > 1.04 * alone[1].report.objective);
        CHECK(alone[2].report.objective > 1.04 * alone[1].report.objective);
        CHECK(all.report.objective == alone[1].report.objective);
        for (const Parameter& p : parameters) {
            CAPTURE(p.name);
            CHECK(all.slice.*(p.field) == alone[1].slice.*(p.field));
        }
        MESSAGE("three dips, each start alone: objective "
                << alone[0].report.objective << " at m " << alone[0].slice.m << "; "
                << alone[1].report.objective << " at m " << alone[1].slice.m << "; "
                << alone[2].report.objective << " at m " << alone[2].slice.m
                << "; the fit from all three: " << all.report.objective << " at m "
                << all.slice.m);
    }

    TEST_CASE("the same quotes give the same slice, bit for bit, in any order")
    {
        const MarketExpiry& expiry = market_expiry(182);
        std::vector<SviQuote> quotes = market_quotes(expiry);
        const SviFit one = fit(quotes, expiry.years);
        const SviFit two = fit(quotes, expiry.years);
        std::reverse(quotes.begin(), quotes.end());
        std::rotate(quotes.begin(), quotes.begin() + 5, quotes.end());
        const SviFit shuffled = fit(quotes, expiry.years);
        for (const SviFit* other : {&two, &shuffled}) {
            for (const Parameter& p : parameters) {
                CAPTURE(p.name);
                CHECK(one.slice.*(p.field) == other->slice.*(p.field));
            }
            CHECK(one.report.max_error == other->report.max_error);
            CHECK(one.report.rms_error == other->report.rms_error);
            CHECK(one.report.evaluations == other->report.evaluations);
        }
    }

    TEST_CASE("nothing the fit accepts produces a NaN")
    {
        // Shapes from the slice file, sampled at strike sets that are short,
        // one-sided, wide and narrow, scaled in volatility from far below a
        // market's to far above it, at expiries from a day to thirty years; and
        // smiles that are flat but for a last bit. Every answer is a valid slice
        // with a finite report. The fit may refuse with a runtime_error rather
        // than return anything else, and none of these needs it to.
        const double forward = 100.0;
        const std::vector<std::vector<double>> strike_sets{
            {90.0, 95.0, 100.0, 105.0, 110.0},           // five quotes only
            {101.0, 110.0, 125.0, 150.0, 200.0, 300.0},  // above the forward only
            {20.0, 40.0, 60.0, 80.0, 95.0},              // below the forward only
            slice_file().strikes,                        // wide
            {99.9, 99.95, 100.0, 100.05, 100.1},         // narrow
        };
        std::size_t fitted = 0;
        std::size_t refused = 0;
        std::size_t broken = 0;
        std::string first_broken;
        std::string refusals;
        const auto attempt = [&](const std::vector<double>& strikes, const std::vector<double>& vols,
                                 double years, const std::string& what) {
            try {
                const SviFit found = fit(quotes_at(strikes, forward, vols), years);
                touchstone::require_valid(found.slice);
                ++fitted;
                if (!std::isfinite(found.report.max_error) || !std::isfinite(found.report.rms_error)
                    || !std::isfinite(found.report.objective)) {
                    if (broken++ == 0) {
                        first_broken = "\n    the first not finite: " + what;
                    }
                }
            } catch (const std::runtime_error& error) {
                if (refused++ < 5) {
                    refusals += "\n    refused: " + what + ": " + error.what();
                }
            }
        };
        for (const char* label : {"skew-91d", "skew-730d", "symmetric", "vogt", "wing-slope-4",
                                  "fails-near-the-money", "flat"}) {
            const SviSlice& shape = reference(label).slice;
            for (const std::vector<double>& strikes : strike_sets) {
                for (const double scale : {1e-6, 1e-2, 1.0, 1e2, 1e5}) {
                    for (const double years : {1.0 / days_per_year, 1.0, 30.0}) {
                        std::ostringstream what;
                        what << label << " at " << strikes.size() << " strikes from "
                             << strikes.front() << ", vol times " << scale << ", T " << years;
                        attempt(strikes, vols_of(shape, strikes, forward, scale), years, what.str());
                    }
                }
            }
        }
        for (const double level : {1e-6, 0.2, 1e5}) {
            std::vector<double> vols(slice_file().strikes.size(), level);
            for (std::size_t i = 0; i < vols.size(); i += 2) {
                vols[i] = std::nextafter(level, infinity);
            }
            attempt(slice_file().strikes, vols, 1.0, "nearly flat");
        }
        MESSAGE("fit sweep: " << fitted << " fitted, " << refused
                              << " refused with a runtime_error, " << broken
                              << " with a report that is not finite" << first_broken
                              << refusals);
        CHECK(broken == 0);
        CHECK(refused == 0);
        CHECK(fitted > 0);
    }
    TEST_CASE("a flat smile is fitted flat, and a search cut short is refused")
    {
        // Every m and sigma fit a flat smile exactly, so the search from each
        // start has nothing to converge on; its objective is already as small
        // as any can be, and the fit is returned. On k that are the same on
        // each side of zero the answer is flat to the last bit. Every start's
        // objective is then zero, and the first start's answer, which is its
        // own starting point, is kept.
        std::vector<SviQuote> level;
        for (int i = -4; i <= 4; ++i) {
            level.push_back(SviQuote{0.1 * i, 0.2});
        }
        const SviFit flat = fit(level, 1.0);
        CHECK(flat.report.on_limit.flat);
        CHECK(flat.slice.b == 0.0);
        CHECK(flat.slice.rho == 0.0);
        CHECK(flat.report.max_error <= 1e-15);
        const SviFitSettings defaults{};
        CHECK(flat.slice.m == -defaults.start_m.front() * level.front().k);
        // The search holds sigma as its logarithm.
        CHECK(flat.slice.sigma == std::exp(std::log(defaults.start_sigma.front())));

        const MarketExpiry& expiry = market_expiry(365);
        SviFitSettings cut{};
        cut.search.max_evaluations = 3;
        CHECK_THROWS_WITH_AS((void)fit(market_quotes(expiry), expiry.years, cut),
                             doctest::Contains("ran out of evaluations before it converged"),
                             std::runtime_error);
    }

    TEST_CASE("the report counts every start, and every evaluation")
    {
        // Each start searched alone is the same search, so the fit's evaluations
        // are theirs, less each one's own last solve, and one last solve of its own.
        const MarketExpiry& expiry = market_expiry(365);
        const std::vector<SviQuote> quotes = market_quotes(expiry);
        const SviFitSettings defaults{};
        const SviFit all = fit(quotes, expiry.years);
        CHECK(all.report.starts == defaults.start_m.size() * defaults.start_sigma.size());
        std::size_t searched = 0;
        for (const double m : defaults.start_m) {
            for (const double sigma : defaults.start_sigma) {
                SviFitSettings one = defaults;
                one.start_m = {m};
                one.start_sigma = {sigma};
                const SviFit alone = fit(quotes, expiry.years, one);
                CHECK(alone.report.starts == 1);
                searched += alone.report.evaluations - 1;
            }
        }
        CHECK(all.report.evaluations == searched + 1);
    }

    TEST_CASE("the settings' defaults are the header's")
    {
        const SviFitSettings s{};
        CHECK(s.max_abs_rho == 0.999);
        CHECK(s.max_wing_slope == touchstone::wing_slope_bound);
        CHECK(s.min_sigma == 0.005);
        CHECK(s.min_a == 0.0);
        CHECK(s.max_a_over_largest_total_variance == 1.0);
        CHECK(s.min_quotes == 5);
        CHECK(s.start_m == std::vector<double>{-0.5, 0.0, 0.5, 1.0});
        CHECK(s.start_sigma == std::vector<double>{0.05, 0.2, 0.6});
        CHECK(s.search.initial_step == 0.1);
        CHECK(s.search.x_tolerance == 1e-11);
        CHECK(s.search.f_tolerance == 1e-14);
        CHECK(s.search.max_evaluations == 2000);
    }
}
