#include <touchstone/svi_surface.hpp>

#include <touchstone/detail/scales.hpp>
#include <touchstone/detail/svi_scan.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace touchstone {
namespace {

/// A double in a refusal's message, to as many digits as it takes to tell it from
/// its neighbours: C's `%.17g`, which is also what a stream at a precision of 17
/// writes in the classic locale.
///
/// Not a stream: a `std::ostringstream` brings iostreams and locales into every
/// program that links the library, the WebAssembly module among them, for one
/// number in a message. `std::to_chars` would bring large tables of its own.
/// `snprintf` is already linked for `std::to_string`.
///
/// The text depends on the C locale, as `std::to_string`'s does: a program that
/// sets `LC_NUMERIC` to a locale whose decimal point is not '.' gets its point
/// here.
[[nodiscard]] std::string number(double value)
{
    // Measured, then written. In the C locale the text is at most 24 characters
    // (a sign, seventeen digits, the point and an exponent of "e-324"), but the
    // point is the locale's, and C does not limit it to one byte. The null
    // `snprintf` writes after the text lands on the string's own terminator.
    const auto write = [value](char* to, std::size_t size) {
        return std::snprintf(to, size, "%.17g", value);
    };
    std::string text(static_cast<std::size_t>(write(nullptr, 0)), '\0');
    write(text.data(), text.size() + 1);
    return text;
}

/// Where an expiry sits on a surface `require_valid` has accepted: at a slice's
/// own expiry, or between two neighbouring slices at a weight towards the later.
struct Place {
    const SviSlice* earlier{};  ///< The slice itself, at a slice's own expiry.
    const SviSlice* later{};    ///< None at a slice's own expiry: the line is not formed.
    double weight{};            ///< `t`, between two slices.
};

[[nodiscard]] Place locate(const SviSurface& surface, double expiry_years)
{
    if (!std::isfinite(expiry_years)) {
        throw std::invalid_argument("svi surface: expiry_years must be finite");
    }
    const std::vector<SviSlice>& slices = surface.slices;
    const double first = slices.front().expiry_years;
    const double last = slices.back().expiry_years;
    if (!(first <= expiry_years && expiry_years <= last)) {
        throw std::invalid_argument("svi surface: expiry_years " + number(expiry_years)
                                    + " is outside the surface, whose expiries run from "
                                    + number(first) + " to " + number(last));
    }

    // The first slice whose expiry is not before this one. The range check puts
    // one there, and an expiry above the first has a slice before it.
    const auto later = std::lower_bound(
        slices.begin(), slices.end(), expiry_years,
        [](const SviSlice& slice, double years) { return slice.expiry_years < years; });
    if (later->expiry_years == expiry_years) {
        return Place{&*later, nullptr, 0.0};
    }
    const SviSlice& earlier = *(later - 1);
    return Place{&earlier, &*later,
                 detail::svi_join_weight(expiry_years, earlier.expiry_years, later->expiry_years)};
}

/// The line between the two slices' `what` at one `k`, or a refusal where it
/// would be a NaN. Neither number is a NaN, so the line is one only where an
/// infinity meets a weight of zero or the opposite infinity: its value there has
/// no sign the two numbers can give.
[[nodiscard]] double joined(double earlier, double later, double weight, const char* what)
{
    const double value = detail::svi_join(earlier, later, weight);
    if (std::isnan(value)) {
        throw std::invalid_argument(std::string("svi surface: the two slices' ") + what
                                    + " cannot be joined here: an infinity from one meets the "
                                      "opposite infinity or a weight of zero");
    }
    return value;
}

[[nodiscard]] TotalVariance total_variance_at(const Place& place, double k)
{
    const TotalVariance earlier = total_variance(*place.earlier, k);
    if (place.later == nullptr) {
        return earlier;
    }
    const TotalVariance later = total_variance(*place.later, k);
    const double value = joined(earlier.value, later.value, place.weight, "total variances");
    // Two total variances above zero join to a number above zero, except where
    // both are so near the smallest double that their weighted sum underflows.
    if (!(value > 0.0)) {
        throw std::invalid_argument(
            "svi surface: the two slices' total variances join to zero here: both are too "
            "near the smallest double for their line to be held above zero");
    }
    return TotalVariance{
        value,
        joined(earlier.slope, later.slope, place.weight, "slopes"),
        joined(earlier.curvature, later.curvature, place.weight, "curvatures"),
    };
}

/// The later slice's total variance less the earlier's at `k`, formed only from
/// two finite numbers.
[[nodiscard]] double calendar_gap(const SviSlice& earlier, const SviSlice& later, double k)
{
    const double before = total_variance(earlier, k).value;
    const double after = total_variance(later, k).value;
    if (!std::isfinite(before) || !std::isfinite(after)) {
        throw std::invalid_argument(
            "calendar test: a slice's total variance at this k overflows a double, so the gap "
            "cannot be formed");
    }
    return after - before;
}

}  // namespace

void require_valid(const SviSurface& surface)
{
    if (surface.slices.empty()) {
        throw std::invalid_argument("svi surface: a surface needs at least one slice");
    }
    for (std::size_t i = 0; i < surface.slices.size(); ++i) {
        try {
            require_valid(surface.slices[i]);
        } catch (const std::invalid_argument& refused) {
            throw std::invalid_argument("svi surface: slice " + std::to_string(i) + " is refused: "
                                        + refused.what());
        }
        if (i > 0 && !(surface.slices[i].expiry_years > surface.slices[i - 1].expiry_years)) {
            throw std::invalid_argument(
                "svi surface: the expiries must be strictly ascending, and slice "
                + std::to_string(i) + "'s, " + number(surface.slices[i].expiry_years)
                + ", is not above slice " + std::to_string(i - 1) + "'s, "
                + number(surface.slices[i - 1].expiry_years));
        }
    }
}

TotalVariance total_variance(const SviSurface& surface, double k, double expiry_years)
{
    require_valid(surface);
    return total_variance_at(locate(surface, expiry_years), k);
}

double vol(const SviSurface& surface, double k, double expiry_years)
{
    return detail::vol_of_total_variance(total_variance(surface, k, expiry_years).value,
                                         expiry_years);
}

Butterfly butterfly(const SviSurface& surface, double k, double expiry_years)
{
    return detail::svi_butterfly(total_variance(surface, k, expiry_years), k);
}

ButterflyTestReport butterfly_test(const SviSurface& surface,
                                   double expiry_years,
                                   const ScanSettings& settings)
{
    require_valid(surface);
    require_valid(settings);
    const Place place = locate(surface, expiry_years);
    if (place.later == nullptr) {
        return butterfly_test(*place.earlier, settings);
    }

    const SviSlice& earlier = *place.earlier;
    const SviSlice& later = *place.later;
    const double left = joined(detail::svi_left_wing_slope(earlier.b, earlier.rho),
                               detail::svi_left_wing_slope(later.b, later.rho), place.weight,
                               "left wing slopes");
    const double right = joined(detail::svi_right_wing_slope(earlier.b, earlier.rho),
                                detail::svi_right_wing_slope(later.b, later.rho), place.weight,
                                "right wing slopes");
    return detail::svi_butterfly_test([&](double k) { return total_variance_at(place, k); },
                                      left, right, settings);
}

CalendarTestReport calendar_test(const SviSurface& surface, const ScanSettings& settings)
{
    require_valid(surface);
    require_valid(settings);

    CalendarTestReport report{};
    report.scanned = settings;
    bool flatter = false;
    bool cross = false;
    for (std::size_t i = 1; i < surface.slices.size(); ++i) {
        const SviSlice& earlier = surface.slices[i - 1];
        const SviSlice& later = surface.slices[i];

        detail::ScanFindings gap = detail::scan_below_zero(
            [&](double k) { return calendar_gap(earlier, later, k); }, settings, "calendar test");

        CalendarPair pair{};
        pair.earlier_expiry_years = earlier.expiry_years;
        pair.later_expiry_years = later.expiry_years;
        pair.least_gap = gap.least;
        pair.least_gap_at = gap.least_at;
        pair.negative_stretches = std::move(gap.negative_stretches);
        pair.earlier_left_wing_slope = detail::svi_left_wing_slope(earlier.b, earlier.rho);
        pair.earlier_right_wing_slope = detail::svi_right_wing_slope(earlier.b, earlier.rho);
        pair.later_left_wing_slope = detail::svi_left_wing_slope(later.b, later.rho);
        pair.later_right_wing_slope = detail::svi_right_wing_slope(later.b, later.rho);
        pair.later_left_wing_flatter = pair.later_left_wing_slope < pair.earlier_left_wing_slope;
        pair.later_right_wing_flatter = pair.later_right_wing_slope < pair.earlier_right_wing_slope;

        flatter = flatter || pair.later_left_wing_flatter || pair.later_right_wing_flatter;
        cross = cross || !pair.negative_stretches.empty();
        report.pairs.push_back(std::move(pair));
    }

    if (flatter) {
        report.verdict = CalendarVerdict::LaterWingFlatter;
    } else if (cross) {
        report.verdict = CalendarVerdict::SlicesCross;
    } else {
        report.verdict = CalendarVerdict::NoneFound;
    }
    return report;
}

double price(const EuropeanVanilla& option, const QuotedMarket& market, const SviSurface& surface)
{
    require_valid(surface);
    const double f = forward(market, option.expiry_years);
    const double k = log_strike_over_forward(option.strike, f);
    return price(option, market.at(vol(surface, k, option.expiry_years)));
}

}  // namespace touchstone
