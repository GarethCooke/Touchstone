// The SVI slice, held three ways and at its edges.
//
// To QuantLib: every volatility in `golden/svi_slice.json`, at the file's own
// tolerance. To itself: the slope and curvature against differences of the
// value. To prices: the density against the second difference in the strike of
// closed-form calls, and the sign of `g` against the sign of each butterfly, on
// slices that pass and slices built to fail. Then the scan's known answers, the
// wing bound at its edge, every refusal at its boundary, and a sweep of the
// accepted domain for a NaN or a total variance at or below zero.
//
// The nineteen slices and the strike ladder are read from the slice file, and
// the market from the generated market's file; none is retyped here.

#include "errors.hpp"
#include "json_file.hpp"

#include <touchstone/black_scholes.hpp>
#include <touchstone/normal.hpp>
#include <touchstone/svi.hpp>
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
    constexpr double days_per_year = 365.0;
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

/// The generated market: its spot, rate and dividend yield, and the forward of
/// the first quote at each expiry.
struct MarketFile {
    QuotedMarket market{};
    std::vector<std::pair<double, double>> forwards;  ///< (expiry_years, forward)
};

MarketFile load_market_file()
{
    using touchstone::testing::fixture_path;
    const std::string path =
        fixture_path("TOUCHSTONE_HESTON_QUOTES_PATH", TOUCHSTONE_HESTON_QUOTES_PATH);
    const nlohmann::json document = touchstone::testing::read_json(path, "market file");
    touchstone::testing::require_schema(document, "touchstone/golden/heston_quotes@1",
                                        "market file");

    MarketFile file{};
    const auto& market = document.at("market");
    file.market = QuotedMarket{market.at("spot").get<double>(), market.at("rate").get<double>(),
                               market.at("dividend_yield").get<double>()};
    int previous_days = -1;
    for (const auto& quote : document.at("quotes")) {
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
        ladder.strikes.push_back(Butterflied{strike, at.g, at.density / strike,
                                             std::exp(market.rate * t) * second});
        ladder.peak = std::max(ladder.peak, std::abs(at.density / strike));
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

/// The report agrees with a known answer: each stretch's ends and the least `g`
/// to `known_answer_tolerance`, and the rest exactly.
void check_scan(const ButterflyTestReport& got, const KnownScan& expected)
{
    CHECK(scaled_error(got.least_g, expected.least_g) <= known_answer_tolerance);
    CHECK(std::abs(got.least_g_at - expected.least_g_at) <= 1e-12);
    REQUIRE(got.negative_stretches.size() == expected.stretches.size());
    for (std::size_t i = 0; i < expected.stretches.size(); ++i) {
        const auto& stretch = got.negative_stretches[i];
        CAPTURE(i);
        CHECK(scaled_error(stretch.lower, expected.stretches[i].lower) <= known_answer_tolerance);
        CHECK(scaled_error(stretch.upper, expected.stretches[i].upper) <= known_answer_tolerance);
        CHECK_FALSE(stretch.lower_is_range_end);
        CHECK(stretch.upper_is_range_end == expected.stretches[i].upper_is_range_end);
    }
    CHECK(to_string(got.verdict) == to_string(expected.verdict));
}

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
            const double k = touchstone::log_strike_over_forward(row.strike, row.reference.forward);
            const double got = touchstone::vol(row.reference.slice, k);
            const double error = scaled_error(got, row.vol);
            worst.observe(error, Where{row.reference.label, k});
            tolerance = row.tolerance;
            CAPTURE(row.reference.label);
            CAPTURE(row.strike);
            CHECK(error <= row.tolerance);
        }
        MESSAGE(report("vol against QuantLib, 507 rows", worst, tolerance));
    }

    TEST_CASE("the slope against a central difference of the value")
    {
        constexpr double tolerance = 1e-7;
        Worst worst;
        for (const Reference& r : slice_file().slices) {
            const double step = r.slice.sigma / 10'000.0;
            for (const double k : derivative_points(r.slice)) {
                const double difference =
                    (w_at(r.slice, k + step) - w_at(r.slice, k - step)) / (2.0 * step);
                const double error =
                    scaled_error(touchstone::total_variance(r.slice, k).slope, difference);
                worst.observe(error, Where{r.label, k});
            }
        }
        MESSAGE(report("slope against a central difference", worst, tolerance));
        CHECK(worst.value() <= tolerance);
    }

    TEST_CASE("the curvature against a second difference of the value")
    {
        constexpr double tolerance = 1e-4;
        Worst worst;
        for (const Reference& r : slice_file().slices) {
            const double step = r.slice.sigma / 1'000.0;
            for (const double k : derivative_points(r.slice)) {
                const double difference = (w_at(r.slice, k + step) - 2.0 * w_at(r.slice, k)
                                           + w_at(r.slice, k - step))
                                          / (step * step);
                const double error =
                    scaled_error(touchstone::total_variance(r.slice, k).curvature, difference);
                worst.observe(error, Where{r.label, k});
            }
        }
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
            CHECK(touchstone::testing::relative_error(got, expected) <= 1e-14);
            worst = std::max(worst, touchstone::testing::relative_error(got, expected));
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
        // Accepted: its least total variance, formed as the check forms it, is
        // 5.6e-17. At this k equation 3.1 written out evaluates to exactly zero,
        // where the volatility would be zero and g would divide by it. The form
        // the library evaluates cannot fall below the least total variance.
        const SviSlice slice{-0.3204672288959963, 0.6544272020179931, -0.6633865695434463,
                             -0.42756371333245724, 0.6544251283094552, 1.0};
        const double k = 0.15261838776681477;

        // The premises, so that a change that makes this slice ordinary fails
        // here rather than silently retiring the test.
        const double least = touchstone::detail::svi_least_total_variance(slice.a, slice.b,
                                                                          slice.rho, slice.sigma);
        REQUIRE(least > 0.0);
        REQUIRE(least < 1e-16);
        const double x = k - slice.m;
        REQUIRE(slice.a + slice.b * (slice.rho * x + std::sqrt(x * x + slice.sigma * slice.sigma))
                == 0.0);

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

    TEST_CASE("the scan's known answers at the defaults")
    {
        std::size_t held = 0;
        for (const KnownScan& expected : known_scans()) {
            for (const std::string& label : expected.labels) {
                CAPTURE(label);
                const ButterflyTestReport got = touchstone::butterfly_test(reference(label.c_str()).slice);
                CHECK(got.scanned.lower == -2.5);
                CHECK(got.scanned.upper == 2.5);
                CHECK(got.scanned.points == 2001);
                check_scan(got, expected);
                ++held;
            }
        }
        CHECK(held == slice_file().slices.size());
    }

    TEST_CASE("the symmetric slice's least g is the same at both ends, and the first is reported")
    {
        const SviSlice& slice = reference("symmetric").slice;
        CHECK(touchstone::butterfly(slice, -2.5).g == touchstone::butterfly(slice, 2.5).g);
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
            CHECK(got.left_wing_too_steep == (got.left_wing_slope >= touchstone::wing_slope_bound));
            CHECK(got.right_wing_too_steep
                  == (got.right_wing_slope >= touchstone::wing_slope_bound));
        }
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
                const double k =
                    touchstone::log_strike_over_forward(row.strike, row.reference.forward);
                CHECK(scaled_error(touchstone::vol(row.reference.slice, k), row.vol)
                      <= row.tolerance);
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

        SUBCASE("a range that ends inside the stretch")
        {
            const ButterflyTestReport got = touchstone::butterfly_test(vogt, {0.0, 1.0, 401});
            CHECK(got.scanned.lower == 0.0);
            CHECK(got.scanned.upper == 1.0);
            CHECK(got.scanned.points == 401);
            REQUIRE(got.negative_stretches.size() == 1);
            const auto& stretch = got.negative_stretches.front();
            CHECK(scaled_error(stretch.lower, known.lower) <= known_answer_tolerance);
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
            CHECK(scaled_error(stretch.upper, known.upper) <= known_answer_tolerance);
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
            CHECK(scaled_error(got.negative_stretches[0].lower, known.lower) <= known_answer_tolerance);
            CHECK(scaled_error(got.negative_stretches[0].upper, known.upper) <= known_answer_tolerance);
        }

        SUBCASE("two points either side of the stretch see nothing: the claim is bounded")
        {
            const ButterflyTestReport got = touchstone::butterfly_test(vogt, {0.0, 2.0, 2});
            CHECK(got.negative_stretches.empty());
            CHECK(to_string(got.verdict) == to_string(ButterflyVerdict::NoneFound));
        }
    }

    TEST_CASE("a scanned point where g is exactly zero does not start a stretch")
    {
        // Scanned from a root of g: the first point starts a stretch at the
        // range's end only if g is below zero there. Zero, or the rounding of a
        // root to a positive g, leaves it to Brent, from that same point.
        const SviSlice& vogt = reference("vogt").slice;
        const double root = touchstone::butterfly_test(vogt).negative_stretches.front().lower;
        const double g_at_root = touchstone::butterfly(vogt, root).g;
        MESSAGE(std::setprecision(17) << "g at the root of vogt's stretch: " << g_at_root);
        const ButterflyTestReport got = touchstone::butterfly_test(vogt, {root, 1.0, 101});
        REQUIRE_FALSE(got.negative_stretches.empty());
        CHECK(got.negative_stretches.front().lower_is_range_end == (g_at_root < 0.0));
    }
}

TEST_SUITE("svi-limits")
{
    TEST_CASE("every refusal of the slice, at its boundary")
    {
        // One accepted slice and one refused per rule, differing only in what
        // the rule guards.
        struct Straddle {
            const char* what;
            SviSlice accepted;
            SviSlice refused;
        };
        const SviSlice base{0.04, 0.1, -0.5, 0.0, 0.2, 1.0};
        const auto with = [&](double SviSlice::*field, double value) {
            SviSlice s = base;
            s.*field = value;
            return s;
        };
        const double below_one = std::nextafter(1.0, 0.0);

        std::vector<Straddle> straddles{
            {"a finite", with(&SviSlice::a, largest), with(&SviSlice::a, infinity)},
            {"b finite", with(&SviSlice::b, largest), with(&SviSlice::b, infinity)},
            {"m finite", with(&SviSlice::m, largest), with(&SviSlice::m, -infinity)},
            {"sigma finite", with(&SviSlice::sigma, largest), with(&SviSlice::sigma, infinity)},
            {"expiry finite", with(&SviSlice::expiry_years, largest),
             with(&SviSlice::expiry_years, infinity)},
            {"rho not a NaN", with(&SviSlice::rho, 0.0), with(&SviSlice::rho, std::nan(""))},
            {"b >= 0", with(&SviSlice::b, 0.0), with(&SviSlice::b, -smallest)},
            {"rho < 1", with(&SviSlice::rho, below_one), with(&SviSlice::rho, 1.0)},
            {"rho > -1", with(&SviSlice::rho, -below_one), with(&SviSlice::rho, -1.0)},
            {"sigma > 0", with(&SviSlice::sigma, smallest), with(&SviSlice::sigma, 0.0)},
            {"expiry > 0", with(&SviSlice::expiry_years, smallest),
             with(&SviSlice::expiry_years, 0.0)},
            // Every product exact: 0.5 * 0.25 * sqrt(1 - 0) is 0.125, so the least
            // total variance is exactly zero, and one step of a above it is not.
            {"least total variance > 0", {std::nextafter(-0.125, 0.0), 0.5, 0.0, 0.0, 0.25, 1.0},
             {-0.125, 0.5, 0.0, 0.0, 0.25, 1.0}},
            // b sigma is the largest double, and one step of sigma beyond it is not.
            {"least total variance finite", {0.0, largest, 0.0, 0.0, 1.0, 1.0},
             {0.0, largest, 0.0, 0.0, std::nextafter(1.0, 2.0), 1.0}},
        };

        REQUIRE(touchstone::detail::svi_least_total_variance(-0.125, 0.5, 0.0, 0.25) == 0.0);
        for (const Straddle& s : straddles) {
            CAPTURE(s.what);
            CHECK_NOTHROW(touchstone::require_valid(s.accepted));
            CHECK_THROWS_AS(touchstone::require_valid(s.refused), std::invalid_argument);
            // Every entry point that takes a slice refuses it the same way.
            CHECK_THROWS_AS(touchstone::total_variance(s.refused, 0.0), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::vol(s.refused, 0.0), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::butterfly(s.refused, 0.0), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::butterfly_test(s.refused), std::invalid_argument);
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
            CHECK_THROWS_AS(touchstone::log_strike_over_forward(bad, 100.0), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::log_strike_over_forward(100.0, bad), std::invalid_argument);
        }
    }

    TEST_CASE("the refusals a double's range adds, either side of each")
    {
        const SviSlice base{0.04, 0.1, -0.5, 0.0, 0.2, 1.0};

        SUBCASE("k must be finite")
        {
            CHECK_NOTHROW(touchstone::total_variance(base, largest));
            CHECK_THROWS_AS(touchstone::total_variance(base, infinity), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::total_variance(base, std::nan("")), std::invalid_argument);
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
            CHECK_THROWS_AS(touchstone::total_variance(beyond, largest), std::invalid_argument);
        }

        SUBCASE("sqrt((k - m)^2 + sigma^2) must be finite")
        {
            SviSlice wide = base;
            wide.sigma = 1e300;
            SviSlice wider = base;
            wider.sigma = 1e308;
            CHECK_NOTHROW(touchstone::total_variance(wide, largest));
            CHECK_THROWS_AS(touchstone::total_variance(wider, largest), std::invalid_argument);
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
            CHECK_THROWS_AS(touchstone::butterfly(steeper, 1.0), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::butterfly_test(steeper), std::invalid_argument);
            // Its total variance is still a number, and so is its volatility.
            CHECK(std::isfinite(touchstone::total_variance(steeper, 1.0).value));

            // A total variance that overflows is +inf, and g is not formed from it.
            SviSlice largest_b = base;
            largest_b.b = largest;
            CHECK(std::isinf(touchstone::total_variance(largest_b, 1e300).value));
            CHECK(std::isinf(touchstone::vol(largest_b, 1e300)));
            CHECK_THROWS_AS(touchstone::butterfly(largest_b, 1e300), std::invalid_argument);
        }

        SUBCASE("the forward must be representable")
        {
            const QuotedMarket unit{1.0, 0.0, 0.0};
            const auto at_rate = [](double spot, double rate) { return QuotedMarket{spot, rate, 0.0}; };
            CHECK(std::isfinite(touchstone::forward(at_rate(1.0, 709.0), 1.0)));
            CHECK_THROWS_AS(touchstone::forward(at_rate(1.0, 710.0), 1.0), std::invalid_argument);
            CHECK(touchstone::forward(at_rate(1.0, -745.0), 1.0) > 0.0);
            CHECK_THROWS_AS(touchstone::forward(at_rate(1.0, -746.0), 1.0), std::invalid_argument);
            CHECK(touchstone::forward(at_rate(0.0, -746.0), 1.0) == 0.0);
            CHECK(touchstone::forward(at_rate(largest, 0.0), 1.0) == largest);
            CHECK_THROWS_AS(touchstone::forward(at_rate(largest, 1e-15), 1.0), std::invalid_argument);
            // r - q overflows, and over no time at all the carry is inf * 0.
            CHECK(touchstone::forward(QuotedMarket{1.0, largest, 0.0}, 0.0) == 1.0);
            CHECK_THROWS_AS(touchstone::forward(QuotedMarket{1.0, largest, -largest}, 0.0),
                            std::invalid_argument);
            // And the closed form's own rule for each field of the market.
            CHECK(touchstone::forward(unit, 0.0) == 1.0);
            CHECK_THROWS_AS(touchstone::forward({-smallest, 0.0, 0.0}, 1.0), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::forward({1.0, infinity, 0.0}, 1.0), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::forward({1.0, 0.0, std::nan("")}, 1.0), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::forward(unit, -smallest), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::forward(unit, infinity), std::invalid_argument);
        }
    }

    TEST_CASE("every refusal of the scan's settings, at its boundary")
    {
        const SviSlice& vogt = reference("vogt").slice;
        const auto accepted = [&](ButterflyTestSettings s) {
            CHECK_NOTHROW(touchstone::require_valid(s));
            CHECK_NOTHROW(touchstone::butterfly_test(vogt, s));
        };
        const auto refused = [&](ButterflyTestSettings s) {
            CHECK_THROWS_AS(touchstone::require_valid(s), std::invalid_argument);
            CHECK_THROWS_AS(touchstone::butterfly_test(vogt, s), std::invalid_argument);
        };
        accepted({-2.5, 2.5, 2});
        refused({-2.5, 2.5, 1});
        refused({-2.5, 2.5, 0});
        accepted({1.0, std::nextafter(1.0, 2.0), 3});
        refused({1.0, 1.0, 3});
        refused({2.5, -2.5, 3});
        refused({-infinity, 2.5, 3});
        refused({-2.5, std::nan(""), 3});
        accepted({-largest / 2.0, largest / 2.0, 3});
        refused({-largest / 2.0, std::nextafter(largest / 2.0, largest), 3});
    }

    TEST_CASE("nothing in the accepted domain produces a NaN or a total variance at or below zero")
    {
        // Every entry point, over the corners of the domain each accepts: either
        // a refusal, or numbers that are not NaN, a total variance above zero,
        // a g that is finite, and a scan whose report is consistent with itself.
        const std::vector<double> as{-1e300, -1.0, -1e-300, 0.0, 1e-300, 0.04, 1.0, 1e300, largest};
        const std::vector<double> bs{0.0, 1e-300, 0.1, 1.0, 2.0, 1e300, largest};
        const double edge_rho = std::nextafter(1.0, 0.0);
        const std::vector<double> rhos{-edge_rho, -0.5, 0.0, 0.5, edge_rho};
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
                        double a = -(b * sigma) * touchstone::detail::svi_rotation(rho);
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

            std::vector<ButterflyTestSettings> settings{{-2.5, 2.5, 11}, {-largest / 2.0, largest / 2.0, 5}};
            const double lower = s.m - 3.0 * s.sigma;
            const double upper = s.m + 3.0 * s.sigma;
            if (std::isfinite(lower) && std::isfinite(upper) && lower < upper
                && std::isfinite(upper - lower)) {
                settings.push_back({lower, upper, 11});
            }
            for (const ButterflyTestSettings& setting : settings) {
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
                const bool steep = r.left_wing_too_steep || r.right_wing_too_steep;
                const ButterflyVerdict expected =
                    steep ? ButterflyVerdict::WingTooSteep
                          : (r.negative_stretches.empty() ? ButterflyVerdict::NoneFound
                                                          : ButterflyVerdict::NegativeDensity);
                if (r.verdict != expected) {
                    fail(s, setting.lower, "a verdict the report's own facts contradict");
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
