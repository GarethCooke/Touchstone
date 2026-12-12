// The fit of one expiry's quotes to a raw SVI slice.
//
// The method is the quasi-explicit fit of De Marco and Martini ("Quasi-Explicit
// Calibration of Gatheral's SVI model", Zeliade Systems white paper ZWP-0005,
// 2009, revision 1.2.0 of 2012). With `m` and `sigma` held fixed, and
// `y = (k − m) / sigma`,
//
//     w = A + d y + c sqrt(y² + 1),     A = a,   c = b sigma,   d = rho b sigma
//
// is a straight-line combination of `A`, `d` and `c`, and every limit on the
// slice below is a straight line in them. So for each `(m, sigma)` the best
// three are a least-squares problem in three unknowns inside straight-line
// limits, which is solved exactly; only `m` and `sigma` are searched, by
// `nelder_mead`, from a fixed set of starting points, and the best answer of
// them all, the first of equals, is the fit. (The paper writes SVI for variance
// and carries a factor of `T`; in total variance against `k`, as here, there is
// none.)
//
// **What is minimised.** The squared error in volatility, every quote counted
// equally. The inner problem is linear in total variance, so each quote's error
// in total variance is divided by `2 vol T`, which makes it its error in
// volatility to first order:
//
//     sum over quotes of  ( (w(k_i) − vol_i² T) / (2 vol_i T) )²
//
// That is the fit's one approximation. The errors the report gives are the true
// differences in volatility, from `vol`.
//
// Each expiry is fitted on its own: nothing here keeps two fitted slices from
// crossing.

#pragma once

#include <touchstone/minimise.hpp>
#include <touchstone/svi.hpp>

#include <cstddef>
#include <span>
#include <vector>

namespace touchstone {

/// One quote of one expiry: where it is and the volatility quoted there.
struct SviQuote {
    double k{};    ///< `ln(K/F)`, as `log_strike_over_forward` forms it.
    double vol{};  ///< Black volatility, annualised, as a decimal.
};

/// The limits a fitted slice is held inside, where the search starts, and when
/// it stops.
struct SviFitSettings {
    /// `|rho|` at most this. `[0, 1)`.
    double max_abs_rho{0.999};

    /// Each wing's slope, `b (1 − rho)` and `b (1 + rho)`, is held **below**
    /// this, as `butterfly_test` computes them; at most `wing_slope_bound`.
    ///
    /// "Below" is made to hold after rounding: the inner problem holds
    /// `c + |d|` at or below `(1 − 1e-12)` of this times `sigma`, which is a
    /// thousand times wider than the rounding between those numbers and the
    /// slice's slopes, and the fit refuses to return a slice whose slope is not
    /// below it.
    double max_wing_slope{wing_slope_bound};

    /// `sigma` at least this. Above zero.
    double min_sigma{0.005};

    /// `a` at least this. Any finite number.
    ///
    /// The slice's own condition, a least total variance
    /// `a + b sigma sqrt(1 − rho²)` above zero, is not a straight line in the
    /// inner problem's unknowns, and the fit does not hold it as a limit. With
    /// `a` at zero or above, the least total variance is above zero wherever
    /// `a` or `b` is: `|rho|` below one and `sigma` above zero make its second
    /// term above zero wherever `b` is. Below zero lets the fit reach a slice
    /// whose `a` is negative, and the limits then no longer keep the least total
    /// variance above zero. Where the best fit found has none, the fit refuses
    /// it with `std::runtime_error`, as `fit_svi_slice` says, and does not look
    /// for a valid slice near it.
    double min_a{0.0};

    /// `a` at most this many times the largest quoted total variance,
    /// `max vol_i² T`. Above zero and finite. A slice's level above every quote
    /// is not what any quote asks for, and the ceiling keeps the search from
    /// trading a large `a` against a large `c` far from the quotes.
    double max_a_over_largest_total_variance{1.0};

    /// The fewest quotes a fit accepts. At least three, the number of unknowns
    /// of the inner problem.
    std::size_t min_quotes{5};

    /// Where `m` starts, each as a reach towards one end of the quotes: a
    /// negative `r` starts `m` at `−r` times the lowest quoted `k`, a positive
    /// one at `r` times the highest. Each in `[−1, 1]`.
    std::vector<double> start_m{-0.5, 0.0, 0.5, 1.0};

    /// Where `sigma` starts. Each above zero; one below `min_sigma` starts on
    /// the floor. Every `start_m` is tried with every `start_sigma`.
    std::vector<double> start_sigma{0.05, 0.2, 0.6};

    /// The search over `m` and `ln sigma`, from each start: both are of order
    /// one over a market's range of `k`, so one step and one tolerance serve
    /// both. The values it compares are the objective above divided by
    /// `sum of (vol_i / 2)²`, the objective of a total variance of zero, so that
    /// `f_tolerance` is relative to the quotes' own size.
    SimplexSearch search{0.1, 1e-11, 1e-14, 2000};
};

/// Throws `std::invalid_argument` unless every number is finite and:
/// `0 <= max_abs_rho < 1`; `0 < max_wing_slope <= wing_slope_bound`;
/// `min_sigma > 0`; `max_a_over_largest_total_variance > 0`; `min_quotes >= 3`;
/// at least one start of each kind, each `start_m` in `[−1, 1]` and each
/// `start_sigma` above zero; and `require_valid` accepts `search`.
void require_valid(const SviFitSettings& settings);

/// Each limit, and whether the fitted slice sits on it.
struct SviFitLimits {
    bool rho{};          ///< `|rho| = max_abs_rho`.
    bool left_wing{};    ///< `b (1 − rho)` at its limit.
    bool right_wing{};   ///< `b (1 + rho)` at its limit.
    bool sigma{};        ///< `sigma = min_sigma`.
    bool a_floor{};      ///< `a = min_a`.
    bool a_ceiling{};    ///< `a` at its ceiling.
    bool flat{};         ///< `b = 0`: the slice is one volatility, and `rho` is 0.
};

/// What the fit found, beside the slice.
struct SviFitReport {
    double max_error{};  ///< The largest `|vol(slice, k_i) − vol_i|`.
    double rms_error{};  ///< `sqrt(sum of (vol(slice, k_i) − vol_i)² / n)`.

    /// The sum the search minimised, at the slice: the first-order squared
    /// error in volatility above, before any scaling.
    double objective{};
    SviFitLimits on_limit{};
    std::size_t evaluations{};  ///< Inner solves, over every start and the last.
    std::size_t starts{};       ///< Starting points searched from.
};

struct SviFit {
    SviSlice slice{};
    SviFitReport report{};
};

/// The raw SVI slice at `expiry_years` that best fits `quotes`, as the header
/// above sets out, inside the limits of `settings`.
///
/// The quotes may come in any order: they are taken in ascending `k`, so the
/// same quotes always give the same slice, bit for bit.
///
/// Throws `std::invalid_argument`, naming the reason, if `require_valid` refuses
/// the settings; for fewer than `min_quotes` quotes; for a `k` or a volatility
/// that is not finite, a volatility of zero or less, or two quotes at the same
/// `k`; for an expiry that is not finite or is zero or less; where a double
/// cannot hold a quote's total variance `vol² T` or `2 vol T` above zero; where
/// the ceiling on `a`, `max_a_over_largest_total_variance` times the largest
/// `vol² T`, overflows a double; and where the floor on `a` is above that
/// ceiling.
///
/// Throws `std::runtime_error`, saying why, rather than return a slice
/// `require_valid` refuses, one whose wing is not below `max_wing_slope`, one
/// whose report is not finite, or one from a search that ran out of evaluations
/// before it converged, unless its objective is already within the search's
/// `f_tolerance` of zero, which no fit can improve on by more than that: where
/// every `m` and `sigma` fit the quotes exactly, as for a flat smile, there is
/// nothing to converge to.
[[nodiscard]] SviFit fit_svi_slice(std::span<const SviQuote> quotes,
                                   double expiry_years,
                                   const SviFitSettings& settings = {});

}  // namespace touchstone
