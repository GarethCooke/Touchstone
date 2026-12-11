// One underlying's volatility surface: raw SVI slices at ascending expiries,
// joined across expiries in total variance; the volatility and the butterfly test
// at any expiry the surface covers; the calendar test between its slices; and a
// European vanilla priced from it.
//
// **The join.** For an expiry `T` between two neighbouring slices' `T₁ < T₂`, with
// `t = (T − T₁) / (T₂ − T₁)`,
//
//     w(k, T)  = (1 − t) w₁(k)  + t w₂(k)
//
// and the same line for the slope and the curvature against `k`, each slice's
// from its own `total_variance`. `k` is `ln(K/F)` with `F` the forward at `T`, so
// "the same `k`" is the same strike over forward at each expiry, not the same
// strike. At a slice's own expiry the surface is that slice: every number it
// returns there is the number the slice's own function returns, because the line
// is not formed there at all. An expiry is at a slice's when the two doubles are
// equal, so a caller that forms `days / 365` the same way both times gets the
// slice.
//
// **The smile between two expiries.**
//
//   - It is not a raw SVI slice. It has no five numbers; it has the three numbers
//     at each `k`.
//   - Its wing slopes are the same line between the two slices' wing slopes, and
//     that is what `butterfly_test` reports for it.
//   - If two neighbouring slices do not cross, then at every expiry between them
//     total variance at each `k` does not fall as the expiry rises: along the
//     line it moves from `w₁(k)` to `w₂(k)` at the constant rate
//     `(w₂(k) − w₁(k)) / (T₂ − T₁)`. So `calendar_test`, which looks at
//     neighbouring slices, is a test of the whole surface.
//   - Nothing is claimed about the butterfly test between expiries. Two slices
//     that each pass do not make the line between them pass, and the library does
//     not prove that they do, so it says nothing: `butterfly_test` at that expiry
//     is how a caller finds out.
//
// Each expiry is a slice the caller fitted, or built, on its own: nothing here
// fits two expiries together, and nothing keeps two slices from crossing. A
// surface whose slices cross is a valid surface, as a slice with a negative
// density is a valid slice: `calendar_test` reports it.

#pragma once

#include <touchstone/black_scholes.hpp>
#include <touchstone/contract.hpp>
#include <touchstone/svi.hpp>

#include <vector>

namespace touchstone {

/// The slices, in strictly ascending `expiry_years`: the surface's first and last
/// are the range of expiries it answers for.
struct SviSurface {
    std::vector<SviSlice> slices;
};

/// Throws `std::invalid_argument`, naming the reason, unless there is at least
/// one slice, `require_valid` accepts each slice, and each slice's expiry is
/// above the one before it. A slice it refuses is named by its place, counted
/// from zero, with the slice's own reason.
///
/// Nothing about arbitrage is refused: slices that cross are what
/// `calendar_test` reports, and a slice with a negative density what
/// `butterfly_test` reports.
///
/// Every function below that takes a surface calls this first.
void require_valid(const SviSurface& surface);

/// `w`, `w′` and `w″` against `k` at `expiry_years`: the slice's own at a slice's
/// expiry, and the join above between two. The total variance is above zero, as a
/// slice's is.
///
/// A slice's numbers may be `+inf` (its slope `±inf`) where they are too large
/// for a double, and the join keeps an infinity where it has a sign: two `+inf`,
/// or an infinity and a finite number, join to that infinity. Where the line
/// would be a NaN — an infinity from one slice and the opposite infinity from the
/// other, or an infinity whose weight has rounded to zero — it is refused. The
/// weight `t` is always formed: the expiries are above zero and strictly
/// ascending, so neither difference in it overflows or is zero, and `t` is in
/// `[0, 1]`.
///
/// Throws `std::invalid_argument` if `require_valid` refuses the surface; for an
/// `expiry_years` that is not finite, or is below the first slice's or above the
/// last's, naming both ends of the range; where a slice's own `total_variance`
/// refuses `k`; where the line would be a NaN; and where two total variances so
/// near the smallest double that their line underflows join to zero.
[[nodiscard]] TotalVariance total_variance(const SviSurface& surface, double k,
                                           double expiry_years);

/// `sqrt(w(k, T)) / sqrt(T)`, the Black volatility at `k` and `T = expiry_years`,
/// formed as the slice's `vol` forms it. Throws where `total_variance` does.
[[nodiscard]] double vol(const SviSurface& surface, double k, double expiry_years);

/// `g` and the density of the smile at `expiry_years`, at `k`, from the three
/// numbers `total_variance` gives there, by the slice's own formulas. Throws where
/// `total_variance` does, and where the slice's `butterfly` would refuse those
/// three numbers.
[[nodiscard]] Butterfly butterfly(const SviSurface& surface, double k, double expiry_years);

/// The butterfly test of the smile at `expiry_years`, by the slice's own scan,
/// with the same bounded claim: at a slice's expiry it is that slice's report;
/// between two it scans the joined smile's `g` and compares the joined wing
/// slopes with `wing_slope_bound`.
///
/// Throws `std::invalid_argument` if `require_valid` refuses the surface or the
/// settings, for an `expiry_years` `total_variance` refuses, where the joined
/// wing slopes would be a NaN, and wherever the slice's `butterfly_test` would
/// throw for the smile it scans; `std::runtime_error` where a root search runs
/// out of steps.
[[nodiscard]] ButterflyTestReport butterfly_test(const SviSurface& surface,
                                                 double expiry_years,
                                                 const ScanSettings& settings = {});

/// What `calendar_test` concluded. When more than one applies, over every pair,
/// the first in this order is the verdict; the report carries every fact
/// either way.
enum class CalendarVerdict {
    /// A later slice's wing is flatter than the earlier's: its slope is strictly
    /// less. The gap then falls without limit in that wing, so the later slice is
    /// lower somewhere far out, whatever range is scanned: it comes first.
    LaterWingFlatter,
    /// The later slice is lower than the earlier at a scanned point: the gap is
    /// below zero there.
    SlicesCross,
    /// Neither, on the range scanned. Nothing is claimed outside it.
    NoneFound,
};

/// What the calendar test found between two neighbouring slices.
struct CalendarPair {
    double earlier_expiry_years{};
    double later_expiry_years{};

    /// The least gap in total variance, the later slice's less the earlier's, at
    /// a scanned point.
    double least_gap{};
    double least_gap_at{};  ///< The first scanned `k` at which it was found.

    /// Every stretch where the gap is below zero, in ascending `k`: where the
    /// later slice is lower. A scanned point where the gap is exactly zero is not
    /// below zero and does not start one.
    std::vector<NegativeStretch> negative_stretches;

    double earlier_left_wing_slope{};   ///< `b (1 − rho)` of the earlier slice.
    double earlier_right_wing_slope{};  ///< `b (1 + rho)` of the earlier slice.
    double later_left_wing_slope{};     ///< `b (1 − rho)` of the later slice.
    double later_right_wing_slope{};    ///< `b (1 + rho)` of the later slice.
    bool later_left_wing_flatter{};     ///< `later_left_wing_slope < earlier_left_wing_slope`.
    bool later_right_wing_flatter{};    ///< `later_right_wing_slope < earlier_right_wing_slope`.
};

/// Everything `calendar_test` found, whichever verdict it gives.
struct CalendarTestReport {
    /// The range and the number of points looked at, the same for every pair.
    ScanSettings scanned{};

    /// One per neighbouring pair of slices, in order of expiry. A surface of one
    /// slice has none.
    std::vector<CalendarPair> pairs;

    CalendarVerdict verdict{CalendarVerdict::NoneFound};
};

/// Scan each neighbouring pair of slices for calendar arbitrage, with a bounded
/// claim.
///
/// Total variance at a fixed `k` must not fall as the expiry rises (Gatheral and
/// Jacquier, Lemma 2.1, for dividends proportional to the price). A later slice
/// that is lower at some `k` breaks that there; a later wing that is flatter
/// breaks it somewhere far out, whatever the range scanned. For each pair the gap,
/// later less earlier, is evaluated at the scan's evenly spaced `k` by the walk
/// `butterfly_test` makes, with each stretch below zero ended by `brent`; and
/// both wings' slopes are compared. By the join, a surface whose neighbouring
/// slices do not cross does not cross at any expiry between them.
///
/// **It claims nothing outside the range it names, and a stretch narrower than
/// the spacing between two scanned points can be missed**, as `butterfly_test`'s.
///
/// Throws `std::invalid_argument` if `require_valid` refuses the surface or the
/// settings, or where a gap cannot be compared: a gap is formed only from two
/// finite total variances. Throws `std::runtime_error` if a root search runs out
/// of steps, rather than report a point it did not converge to as the end of a
/// stretch.
[[nodiscard]] CalendarTestReport calendar_test(const SviSurface& surface,
                                               const ScanSettings& settings = {});

/// A European vanilla priced from the surface: the forward at the option's expiry
/// from `forward(market, expiry)`, `k` from `log_strike_over_forward`, the
/// volatility from the surface at that `k` and expiry, and then the closed form's
/// `price` at `market.at(vol)`. `QuotedMarket` is the market without a
/// volatility, which is what a caller with a surface has.
///
/// European only: an American contract does not convert, and does not compile.
/// No Greek is read from a surface.
///
/// Returns a number or refuses, and every refusal is a piece's own, with its own
/// reason: `require_valid`'s for the surface, first; the forward's for the market
/// and the expiry; `log_strike_over_forward`'s for a strike of zero or less, or a
/// forward of zero; the surface's for an expiry outside it; and the closed form's
/// for a volatility too large for it.
[[nodiscard]] double price(const EuropeanVanilla& option,
                           const QuotedMarket& market,
                           const SviSurface& surface);

}  // namespace touchstone
