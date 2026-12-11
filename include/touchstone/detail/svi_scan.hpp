// The parts of the butterfly test and the calendar test that are the same test:
// a walk along evenly spaced `k` that keeps the least value of a function and
// where it was first found, and finds each stretch where the function is below
// zero; and the butterfly test of any smile given by its three numbers at each
// `k` and its two wing slopes, which a slice and a surface both are.
//
// One walk serves both tests and one butterfly test serves both smiles, so that
// what each reports, and the claim each makes, cannot differ between them.

#pragma once

#include <touchstone/root_finding.hpp>
#include <touchstone/svi.hpp>

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace touchstone::detail {

/// Gatheral and Jacquier's `g` at `k`, from the total variance, its slope and its
/// curvature there, or a refusal: never a value that is not finite. `svi.hpp`'s
/// `butterfly` says when it refuses.
[[nodiscard]] double svi_butterfly_function(const TotalVariance& at, double k);

/// `g` and the density at `k`, from the three numbers there: `butterfly`'s
/// answer for whichever smile they are the numbers of.
[[nodiscard]] Butterfly svi_butterfly(const TotalVariance& at, double k);

/// What a walk along a scan's range found of one function.
struct ScanFindings {
    double least{};     ///< The least value at a scanned point.
    double least_at{};  ///< The first scanned `k` at which it was found.

    /// Every stretch where the value is below zero, in ascending `k`. A scanned
    /// point where it is exactly zero is not below zero and does not start one.
    std::vector<NegativeStretch> negative_stretches;
};

/// Brent's budget for one end of a stretch. Bisection alone narrows any finite
/// bracket to its tolerance in fewer than 1,100 halvings — the widest bracket a
/// double can hold, down to an absolute 1e-14 — and this is several times that.
/// Brent's method has no proven bound that small, so a search that runs out is
/// refused rather than reported as a root; on a bracket of one scan's spacing it
/// takes a few dozen steps.
inline constexpr std::size_t scan_root_budget = 4000;

/// The `k` of point `i` of a scan, counted from zero: `lower + i * spacing`, with
/// the spacing `(upper − lower) / (points − 1)`, except that the last point is
/// `upper` itself rather than that sum's rounding of it.
[[nodiscard]] inline double scan_point(const ScanSettings& settings, std::size_t i) noexcept
{
    const std::size_t last = settings.points - 1;
    if (i == last) {
        return settings.upper;
    }
    const double spacing = (settings.upper - settings.lower) / static_cast<double>(last);
    return settings.lower + static_cast<double>(i) * spacing;
}

/// `f` at `settings.points` evenly spaced `k` from `settings.lower` to
/// `settings.upper`, both ends included: the least value and where, and each
/// stretch below zero with its ends found by `brent` between the two neighbouring
/// scanned points of opposite sign, or the range's own end where a stretch runs
/// to it. The settings must be ones `require_valid` accepts.
///
/// Whatever `f` throws, the walk throws. Throws `std::runtime_error`, naming
/// `test`, if a root search runs out of steps, rather than report a point it did
/// not converge to as the end of a stretch.
template <RealFunction F>
[[nodiscard]] ScanFindings scan_below_zero(F&& f, const ScanSettings& settings, const char* test)
{
    RootSearch search{};
    search.max_iterations = scan_root_budget;
    const auto root_between = [&](double one, double other) {
        const RootResult found = brent(f, one, other, search);
        if (!found.converged) {
            throw std::runtime_error(
                std::string(test) + ": the root search for the end of a stretch ran out of steps");
        }
        return found.root;
    };

    ScanFindings findings{};
    double previous_k = settings.lower;
    bool in_stretch = false;

    for (std::size_t i = 0; i < settings.points; ++i) {
        const double k = scan_point(settings, i);
        const double value = f(k);

        if (i == 0 || value < findings.least) {
            findings.least = value;
            findings.least_at = k;
        }

        const bool negative = value < 0.0;
        if (negative && !in_stretch) {
            NegativeStretch stretch{};
            if (i == 0) {
                stretch.lower = settings.lower;
                stretch.lower_is_range_end = true;
            } else {
                stretch.lower = root_between(previous_k, k);
            }
            findings.negative_stretches.push_back(stretch);
            in_stretch = true;
        } else if (!negative && in_stretch) {
            findings.negative_stretches.back().upper = root_between(previous_k, k);
            in_stretch = false;
        }
        previous_k = k;
    }
    if (in_stretch) {
        findings.negative_stretches.back().upper = settings.upper;
        findings.negative_stretches.back().upper_is_range_end = true;
    }
    return findings;
}

/// The butterfly test of a smile: `at(k)` is its `TotalVariance` at `k`, and its
/// wings' slopes are `left_wing_slope` and `right_wing_slope`, as magnitudes. The
/// settings must be ones `require_valid` accepts.
template <class Smile>
[[nodiscard]] ButterflyTestReport svi_butterfly_test(Smile&& at,
                                                     double left_wing_slope,
                                                     double right_wing_slope,
                                                     const ScanSettings& settings)
{
    ButterflyTestReport report{};
    report.scanned = settings;
    report.left_wing_slope = left_wing_slope;
    report.right_wing_slope = right_wing_slope;
    report.left_wing_too_steep = left_wing_slope >= wing_slope_bound;
    report.right_wing_too_steep = right_wing_slope >= wing_slope_bound;

    ScanFindings g = scan_below_zero(
        [&](double k) { return svi_butterfly_function(at(k), k); }, settings, "butterfly test");
    report.least_g = g.least;
    report.least_g_at = g.least_at;
    report.negative_stretches = std::move(g.negative_stretches);

    if (report.left_wing_too_steep || report.right_wing_too_steep) {
        report.verdict = ButterflyVerdict::WingTooSteep;
    } else if (!report.negative_stretches.empty()) {
        report.verdict = ButterflyVerdict::NegativeDensity;
    } else {
        report.verdict = ButterflyVerdict::NoneFound;
    }
    return report;
}

}  // namespace touchstone::detail
