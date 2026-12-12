// Nelder and Mead's simplex method, on any function of a few real variables.
//
// It needs no derivatives, only values, and it finds a local minimum of a
// function that is smooth near it: what a search over two or three variables of
// a fit needs, where each value costs a small solve and a derivative would cost
// more. Like `brent`, it is here as a general method so that it can be tested on
// functions whose minima are known, not only through the one caller that uses
// it.

#pragma once

#include <touchstone/detail/callable.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace touchstone {

/// A real function of `N` real variables: callable with a
/// `const std::array<double, N>&`, returning something that converts to a
/// `double`.
template <class F, std::size_t N>
concept RealFunctionOf = detail::returns_double<F, const std::array<double, N>&>;

/// Where the first simplex is, and when to stop.
struct SimplexSearch {
    /// The first simplex is the starting point and, for each variable, the
    /// starting point with that variable increased by this. Absolute, in the
    /// variables' own units, so it should be about the distance over which the
    /// function changes appreciably.
    double initial_step{0.1};

    /// Converged once every vertex is within this of the best one in every
    /// variable (absolute)...
    double x_tolerance{1e-10};

    /// ...and the worst value at a vertex is within this of the best (absolute),
    /// and the best is finite. Both must hold.
    double f_tolerance{1e-14};

    /// The most evaluations of the function the search may make, the first
    /// simplex's `N + 1` included.
    std::size_t max_evaluations{2000};
};

/// Throws `std::invalid_argument` unless `initial_step` is finite and above
/// zero and both tolerances are finite and at least zero. Any budget is valid:
/// one too small to finish is answered with `converged = false`.
inline void require_valid(const SimplexSearch& search)
{
    if (!std::isfinite(search.initial_step) || !(search.initial_step > 0.0)) {
        throw std::invalid_argument("nelder_mead: initial_step must be finite and above zero");
    }
    if (!std::isfinite(search.x_tolerance) || !(search.x_tolerance >= 0.0)
        || !std::isfinite(search.f_tolerance) || !(search.f_tolerance >= 0.0)) {
        throw std::invalid_argument(
            "nelder_mead: x_tolerance and f_tolerance must be finite and at least zero");
    }
}

/// Where the search stopped.
template <std::size_t N>
struct SimplexResult {
    /// The best point seen: the one with the least value of every point
    /// evaluated, the first of equals.
    std::array<double, N> point{};

    /// The function's value there, as ranked: a value that is not finite is
    /// `+inf` (see `nelder_mead`).
    double value{};

    std::size_t evaluations{};  ///< How many times the function was called.
    bool converged{};           ///< Both of `SimplexSearch`'s tests held.
};

/// Nelder and Mead, "A simplex method for function minimization", The Computer
/// Journal 7(4), 1965, in the form Lagarias, Reeds, Wright and Wright analyse
/// ("Convergence properties of the Nelder–Mead simplex method in low
/// dimensions", SIAM J. Optim. 9(1), 1998): reflection, expansion, contraction
/// outside and inside, and shrink, with the standard coefficients 1, 2, 1/2 and
/// 1/2.
///
/// Each step orders the `N + 1` vertices by value, the first of equals first,
/// and replaces the worst by a point on the line through it and the centroid of
/// the others, or shrinks the simplex towards the best vertex by half.
///
/// **A value that is not finite ranks as `+inf`:** worse than any finite value,
/// equal to every other such value. A NaN, an infinity of either sign, or an
/// overflow is therefore a point the search moves away from, never one it
/// settles on, and no arithmetic is done with the value itself. A search that
/// never sees a finite value cannot converge, since convergence needs a finite
/// best value.
///
/// **Deterministic:** nothing is random, and the same function, start and
/// settings give the same result, bit for bit.
///
/// Running out of evaluations is not an error: the result carries the best point
/// seen and `converged = false`, whatever the budget, one smaller than the first
/// simplex's `N + 1` included.
///
/// Throws `std::invalid_argument` if `require_valid` refuses the settings, or if
/// a coordinate of `start` is not finite.
template <std::size_t N, RealFunctionOf<N> Function>
[[nodiscard]] SimplexResult<N> nelder_mead(Function&& f,
                                           const std::array<double, N>& start,
                                           const SimplexSearch& search = {})
{
    static_assert(N >= 1, "a simplex needs at least one variable");
    using Point = std::array<double, N>;
    constexpr double infinity = std::numeric_limits<double>::infinity();

    require_valid(search);
    for (const double x : start) {
        if (!std::isfinite(x)) {
            throw std::invalid_argument("nelder_mead: every coordinate of the start must be finite");
        }
    }

    SimplexResult<N> result{};
    result.point = start;
    result.value = infinity;

    // Every evaluation passes through here: it counts, ranks a value that is
    // not finite as +inf, and keeps the best point seen. False once the budget
    // is spent, without evaluating.
    const auto evaluate = [&](const Point& x, double& value) {
        if (result.evaluations >= search.max_evaluations) {
            return false;
        }
        ++result.evaluations;
        const double raw = static_cast<double>(f(x));
        value = std::isfinite(raw) ? raw : infinity;
        if (result.evaluations == 1 || value < result.value) {
            result.point = x;
            result.value = value;
        }
        return true;
    };

    std::array<Point, N + 1> vertices{};
    std::array<double, N + 1> values{};
    for (std::size_t i = 0; i <= N; ++i) {
        vertices[i] = start;
        if (i > 0) {
            vertices[i][i - 1] += search.initial_step;
        }
        if (!evaluate(vertices[i], values[i])) {
            return result;
        }
    }

    // `x + t (y − x)`: every new point is one of these, with `x` the centroid
    // or the best vertex.
    const auto along = [](const Point& x, const Point& y, double t) {
        Point out{};
        for (std::size_t j = 0; j < N; ++j) {
            out[j] = x[j] + t * (y[j] - x[j]);
        }
        return out;
    };

    std::array<std::size_t, N + 1> order{};
    for (;;) {
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::stable_sort(order.begin(), order.end(),
                         [&](std::size_t i, std::size_t j) { return values[i] < values[j]; });
        const std::size_t best = order.front();
        const std::size_t worst = order.back();
        const std::size_t second_worst = order[N - 1];

        double size = 0.0;
        for (std::size_t i = 0; i <= N; ++i) {
            for (std::size_t j = 0; j < N; ++j) {
                size = std::max(size, std::abs(vertices[i][j] - vertices[best][j]));
            }
        }
        if (std::isfinite(values[best]) && size <= search.x_tolerance
            && values[worst] - values[best] <= search.f_tolerance) {
            result.converged = true;
            return result;
        }

        Point centroid{};
        for (std::size_t i = 0; i <= N; ++i) {
            if (i != worst) {
                for (std::size_t j = 0; j < N; ++j) {
                    centroid[j] += vertices[i][j];
                }
            }
        }
        for (double& c : centroid) {
            c /= static_cast<double>(N);
        }

        const auto replace_worst = [&](const Point& x, double value) {
            vertices[worst] = x;
            values[worst] = value;
        };

        const Point reflected = along(centroid, vertices[worst], -1.0);
        double reflected_value{};
        if (!evaluate(reflected, reflected_value)) {
            return result;
        }

        if (reflected_value < values[best]) {
            const Point expanded = along(centroid, vertices[worst], -2.0);
            double expanded_value{};
            if (!evaluate(expanded, expanded_value)) {
                return result;
            }
            if (expanded_value < reflected_value) {
                replace_worst(expanded, expanded_value);
            } else {
                replace_worst(reflected, reflected_value);
            }
            continue;
        }
        if (reflected_value < values[second_worst]) {
            replace_worst(reflected, reflected_value);
            continue;
        }

        // Contract: outside, between the centroid and the reflected point, if
        // the reflection improved on the worst vertex; inside, between the
        // centroid and the worst vertex, if it did not.
        const bool outside = reflected_value < values[worst];
        const Point contracted = along(centroid, vertices[worst], outside ? -0.5 : 0.5);
        double contracted_value{};
        if (!evaluate(contracted, contracted_value)) {
            return result;
        }
        if (outside ? contracted_value <= reflected_value : contracted_value < values[worst]) {
            replace_worst(contracted, contracted_value);
            continue;
        }

        // Shrink every vertex but the best halfway towards it.
        for (std::size_t i = 0; i <= N; ++i) {
            if (i != best) {
                vertices[i] = along(vertices[best], vertices[i], 0.5);
                if (!evaluate(vertices[i], values[i])) {
                    return result;
                }
            }
        }
    }
}

/// The same, with the start written as a braced list, `nelder_mead(f, {x, y})`,
/// from which `N` is deduced.
template <std::size_t N, RealFunctionOf<N> Function>
[[nodiscard]] SimplexResult<N> nelder_mead(Function&& f,
                                           const double (&start)[N],
                                           const SimplexSearch& search = {})
{
    std::array<double, N> point{};
    std::copy(std::begin(start), std::end(start), point.begin());
    return nelder_mead(std::forward<Function>(f), point, search);
}

}  // namespace touchstone
