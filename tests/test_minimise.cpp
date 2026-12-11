// Nelder and Mead's simplex, held to functions whose minima are known: a
// quadratic bowl in two and three variables, Rosenbrock's valley, a start
// already at the minimum; then its budget, its determinism, values that are not
// finite, and its refusals.

#include <touchstone/minimise.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

using touchstone::SimplexResult;
using touchstone::SimplexSearch;

constexpr double not_a_number = std::numeric_limits<double>::quiet_NaN();
constexpr double infinity = std::numeric_limits<double>::infinity();

/// `sum of weight_j (x_j − centre_j)²`: least, zero, at `centre`.
template <std::size_t N>
struct Bowl {
    std::array<double, N> centre{};
    std::array<double, N> weight{};

    double operator()(const std::array<double, N>& x) const
    {
        double sum = 0.0;
        for (std::size_t j = 0; j < N; ++j) {
            sum += weight[j] * (x[j] - centre[j]) * (x[j] - centre[j]);
        }
        return sum;
    }
};

/// Rosenbrock's function, least, zero, at (1, 1), at the end of a long curved
/// valley.
double rosenbrock(const std::array<double, 2>& x)
{
    const double along = x[1] - x[0] * x[0];
    const double across = 1.0 - x[0];
    return 100.0 * along * along + across * across;
}

/// The largest distance, in any variable, from `found` to `expected`.
template <std::size_t N>
double distance(const std::array<double, N>& found, const std::array<double, N>& expected)
{
    double worst = 0.0;
    for (std::size_t j = 0; j < N; ++j) {
        worst = std::max(worst, std::abs(found[j] - expected[j]));
    }
    return worst;
}

/// A function that remembers every point it was called at and every value it
/// returned.
template <std::size_t N, class F>
struct Recorded {
    F f;
    std::vector<std::array<double, N>> points{};
    std::vector<double> values{};

    double operator()(const std::array<double, N>& x)
    {
        points.push_back(x);
        values.push_back(f(x));
        return values.back();
    }
};

template <std::size_t N, class F>
Recorded<N, F> recorded(F f)
{
    return Recorded<N, F>{f};
}

/// The bowl centred at (0.2, 0.1), except a NaN where `x₀ > 0.5`, `+inf` where
/// `x₁ > 0.5` and `−inf` where `x₀ < −0.5`.
double holed_bowl(const std::array<double, 2>& x)
{
    if (x[0] > 0.5) {
        return not_a_number;
    }
    if (x[1] > 0.5) {
        return infinity;
    }
    if (x[0] < -0.5) {
        return -infinity;
    }
    return Bowl<2>{{0.2, 0.1}, {1.0, 3.0}}(x);
}

}  // namespace

TEST_SUITE("minimise")
{
    TEST_CASE("a quadratic bowl in two and in three variables, to its centre")
    {
        constexpr double tolerance = 1e-8;

        const Bowl<2> two{{1.5, -2.0}, {1.0, 10.0}};
        const SimplexResult<2> found2 = touchstone::nelder_mead(two, {0.0, 0.0});
        CHECK(found2.converged);
        const double error2 = distance(found2.point, two.centre);
        CHECK(error2 <= tolerance);

        const Bowl<3> three{{0.3, -0.7, 2.0}, {2.0, 1.0, 0.5}};
        const SimplexResult<3> found3 = touchstone::nelder_mead(three, {1.0, 1.0, 1.0});
        CHECK(found3.converged);
        const double error3 = distance(found3.point, three.centre);
        CHECK(error3 <= tolerance);

        MESSAGE("bowl, two variables: " << error2 << " from the centre in " << found2.evaluations
                                        << " evaluations; three variables: " << error3 << " in "
                                        << found3.evaluations << "; against " << tolerance);
    }

    TEST_CASE("Rosenbrock's function, from (-1.2, 1) to (1, 1)")
    {
        constexpr double tolerance = 1e-8;
        const SimplexResult<2> found = touchstone::nelder_mead(rosenbrock, {-1.2, 1.0});
        CHECK(found.converged);
        const double error = distance(found.point, {1.0, 1.0});
        CHECK(error <= tolerance);
        MESSAGE("Rosenbrock: " << error << " from (1, 1) in " << found.evaluations
                               << " evaluations, against " << tolerance);
    }

    TEST_CASE("a start already at the minimum is where the search ends")
    {
        const Bowl<2> bowl{{0.25, -4.0}, {1.0, 1.0}};
        const SimplexResult<2> found = touchstone::nelder_mead(bowl, bowl.centre);
        CHECK(found.converged);
        CHECK(found.point == bowl.centre);
        CHECK(found.value == 0.0);
    }

    TEST_CASE("a budget too small returns the best point seen, not converged")
    {
        for (const std::size_t budget : {std::size_t{1}, std::size_t{2}, std::size_t{3},
                                         std::size_t{10}, std::size_t{57}}) {
            CAPTURE(budget);
            auto f = recorded<2>(rosenbrock);
            SimplexSearch search{};
            search.max_evaluations = budget;
            const SimplexResult<2> found = touchstone::nelder_mead(f, {-1.2, 1.0}, search);

            CHECK_FALSE(found.converged);
            CHECK(found.evaluations == budget);
            REQUIRE(f.values.size() == budget);
            const auto least = std::min_element(f.values.begin(), f.values.end());
            const auto at = static_cast<std::size_t>(least - f.values.begin());
            CHECK(found.value == *least);
            CHECK(found.point == f.points[at]);
        }
    }

    TEST_CASE("the evaluations reported are the calls made")
    {
        auto f = recorded<2>(rosenbrock);
        const SimplexResult<2> found = touchstone::nelder_mead(f, {-1.2, 1.0});
        CHECK(found.evaluations == f.values.size());
        CHECK(found.evaluations <= SimplexSearch{}.max_evaluations);
    }

    TEST_CASE("the same call twice gives the same answer, bit for bit")
    {
        const SimplexResult<2> one = touchstone::nelder_mead(rosenbrock, {-1.2, 1.0});
        const SimplexResult<2> two = touchstone::nelder_mead(rosenbrock, {-1.2, 1.0});
        CHECK(one.point == two.point);
        CHECK(one.value == two.value);
        CHECK(one.evaluations == two.evaluations);
        CHECK(one.converged == two.converged);
    }

    TEST_CASE("a NaN or an infinity ranks as +inf and does not corrupt the search")
    {
        constexpr double tolerance = 1e-8;
        const std::array<double, 2> centre{0.2, 0.1};

        // From beside the NaN and the +inf: the first simplex has one vertex in
        // each. From inside the -inf: the start itself ranks as +inf.
        double worst = 0.0;
        for (const std::array<double, 2> start :
             {std::array<double, 2>{0.45, 0.45}, std::array<double, 2>{-0.55, -0.3}}) {
            CAPTURE(start[0]);
            auto f = recorded<2>(holed_bowl);
            const SimplexResult<2> found = touchstone::nelder_mead(f, start);
            CHECK(found.converged);
            CHECK(std::isfinite(found.value));
            worst = std::max(worst, distance(found.point, centre));
            const bool met_one = std::any_of(f.values.begin(), f.values.end(),
                                             [](double v) { return !std::isfinite(v); });
            CHECK(met_one);
        }
        CHECK(worst <= tolerance);
        MESSAGE("bowl with a NaN, a +inf and a -inf region: " << worst
                                                              << " from the centre, against "
                                                              << tolerance);

        // A function that is never finite: no value to converge on.
        const auto nowhere = [](const std::array<double, 2>&) { return not_a_number; };
        const SimplexResult<2> lost = touchstone::nelder_mead(nowhere, {0.0, 0.0});
        CHECK_FALSE(lost.converged);
        CHECK(lost.value == infinity);
        CHECK(lost.evaluations == SimplexSearch{}.max_evaluations);
        CHECK(lost.point == std::array<double, 2>{0.0, 0.0});
    }

    TEST_CASE("every refusal, at its boundary")
    {
        const Bowl<2> bowl{{0.0, 0.0}, {1.0, 1.0}};
        const auto with = [](auto change) {
            SimplexSearch search{};
            change(search);
            return search;
        };
        const auto refused = [&](const SimplexSearch& search) {
            CHECK_THROWS_AS(touchstone::nelder_mead(bowl, {1.0, 1.0}, search),
                            std::invalid_argument);
        };
        const auto accepted = [&](const SimplexSearch& search) {
            CHECK_NOTHROW(touchstone::nelder_mead(bowl, {1.0, 1.0}, search));
        };

        refused(with([](SimplexSearch& s) { s.initial_step = 0.0; }));
        accepted(with([](SimplexSearch& s) { s.initial_step = std::numeric_limits<double>::denorm_min(); }));
        refused(with([](SimplexSearch& s) { s.initial_step = infinity; }));
        refused(with([](SimplexSearch& s) { s.initial_step = not_a_number; }));

        refused(with([](SimplexSearch& s) { s.x_tolerance = -std::numeric_limits<double>::denorm_min(); }));
        accepted(with([](SimplexSearch& s) { s.x_tolerance = 0.0; }));
        refused(with([](SimplexSearch& s) { s.x_tolerance = not_a_number; }));
        refused(with([](SimplexSearch& s) { s.x_tolerance = infinity; }));

        refused(with([](SimplexSearch& s) { s.f_tolerance = -std::numeric_limits<double>::denorm_min(); }));
        accepted(with([](SimplexSearch& s) { s.f_tolerance = 0.0; }));
        refused(with([](SimplexSearch& s) { s.f_tolerance = not_a_number; }));
        refused(with([](SimplexSearch& s) { s.f_tolerance = infinity; }));

        accepted(with([](SimplexSearch& s) { s.max_evaluations = 0; }));

        CHECK_THROWS_AS(touchstone::nelder_mead(bowl, {not_a_number, 1.0}), std::invalid_argument);
        CHECK_THROWS_AS(touchstone::nelder_mead(bowl, {1.0, -infinity}), std::invalid_argument);
    }
}
