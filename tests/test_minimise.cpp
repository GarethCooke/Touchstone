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
#include <utility>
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

    TEST_CASE("every refusal, at its boundary, naming its reason")
    {
        const Bowl<2> bowl{{0.0, 0.0}, {1.0, 1.0}};
        const auto with = [](auto change) {
            SimplexSearch search{};
            change(search);
            return search;
        };
        const auto refused = [&](const SimplexSearch& search, const char* reason) {
            CAPTURE(reason);
            CHECK_THROWS_WITH_AS(touchstone::require_valid(search), doctest::Contains(reason),
                                 std::invalid_argument);
            CHECK_THROWS_WITH_AS((void)touchstone::nelder_mead(bowl, {1.0, 1.0}, search),
                                 doctest::Contains(reason), std::invalid_argument);
        };
        const auto accepted = [&](const SimplexSearch& search) {
            CHECK_NOTHROW(touchstone::require_valid(search));
            CHECK_NOTHROW((void)touchstone::nelder_mead(bowl, {1.0, 1.0}, search));
        };
        constexpr double tiny = std::numeric_limits<double>::denorm_min();
        const char* step = "initial_step must be finite and above zero";
        const char* tolerances = "x_tolerance and f_tolerance must be finite and at least zero";

        refused(with([](SimplexSearch& s) { s.initial_step = 0.0; }), step);
        accepted(with([](SimplexSearch& s) { s.initial_step = tiny; }));
        refused(with([](SimplexSearch& s) { s.initial_step = infinity; }), step);
        refused(with([](SimplexSearch& s) { s.initial_step = not_a_number; }), step);

        refused(with([](SimplexSearch& s) { s.x_tolerance = -tiny; }), tolerances);
        accepted(with([](SimplexSearch& s) { s.x_tolerance = 0.0; }));
        refused(with([](SimplexSearch& s) { s.x_tolerance = not_a_number; }), tolerances);
        refused(with([](SimplexSearch& s) { s.x_tolerance = infinity; }), tolerances);

        refused(with([](SimplexSearch& s) { s.f_tolerance = -tiny; }), tolerances);
        accepted(with([](SimplexSearch& s) { s.f_tolerance = 0.0; }));
        refused(with([](SimplexSearch& s) { s.f_tolerance = not_a_number; }), tolerances);
        refused(with([](SimplexSearch& s) { s.f_tolerance = infinity; }), tolerances);

        accepted(with([](SimplexSearch& s) { s.max_evaluations = 0; }));

        const char* start = "every coordinate of the start must be finite";
        CHECK_THROWS_WITH_AS((void)touchstone::nelder_mead(bowl, {not_a_number, 1.0}),
                             doctest::Contains(start), std::invalid_argument);
        CHECK_THROWS_WITH_AS((void)touchstone::nelder_mead(bowl, {1.0, -infinity}),
                             doctest::Contains(start), std::invalid_argument);
    }

    TEST_CASE("a budget of nothing evaluates nothing")
    {
        auto f = recorded<2>(rosenbrock);
        SimplexSearch search{};
        search.max_evaluations = 0;
        const SimplexResult<2> found = touchstone::nelder_mead(f, {-1.2, 1.0}, search);
        CHECK(f.values.empty());
        CHECK(found.evaluations == 0);
        CHECK(found.point == std::array<double, 2>{-1.2, 1.0});
        CHECK(found.value == infinity);
        CHECK_FALSE(found.converged);
    }

    TEST_CASE("each step is the one its coefficients make")
    {
        // In one variable, from 0 with a step of 1, every point the search can
        // make is a sum of halves, quarters and whole numbers, so each is exact.
        // A table gives the values that force each step in turn; anywhere else
        // the function is 100.
        const auto run = [](std::vector<std::pair<double, double>> table, std::size_t budget) {
            auto f = recorded<1>([table](const std::array<double, 1>& x) {
                for (const auto& [at, value] : table) {
                    if (x[0] == at) {
                        return value;
                    }
                }
                return 100.0;
            });
            SimplexSearch search{};
            search.initial_step = 1.0;
            search.max_evaluations = budget;
            (void)touchstone::nelder_mead(f, {0.0}, search);
            std::vector<double> points;
            for (const auto& point : f.points) {
                points.push_back(point[0]);
            }
            return points;
        };
        using Points = std::vector<double>;

        // The first simplex is 0 and 1. The reflection of the worst, 1, through
        // the centroid, 0, is −1; it beats the best, so the expansion, twice as
        // far, −2, is tried.
        CHECK(run({{0.0, 5.0}, {1.0, 10.0}, {-1.0, 1.0}, {-2.0, 0.0}}, 4)
              == Points{0.0, 1.0, -1.0, -2.0});

        // −1 is no better than the best but better than the worst, 1: the
        // outside contraction, halfway from the centroid to −1, is −0.5, and it
        // is kept because it is no worse than −1. Then 0 and −0.5: the
        // reflection, 0.5, is no better than the worst, so the inside
        // contraction is −0.25; it is no better than the worst either, so the
        // simplex shrinks halfway towards the best, which moves −0.5 to −0.25.
        CHECK(run({{0.0, 0.0}, {1.0, 10.0}, {-1.0, 5.0}, {-0.5, 5.0}, {0.5, 6.0}, {-0.25, 7.0}}, 7)
              == Points{0.0, 1.0, -1.0, -0.5, 0.5, -0.25, -0.25});

        // Of two vertices with one value the first is the best, so the second,
        // 1, is the one reflected, to −1.
        CHECK(run({{0.0, 1.0}, {1.0, 1.0}}, 3) == Points{0.0, 1.0, -1.0});
    }

    TEST_CASE("both stopping tests must hold")
    {
        // A valley so steep that the simplex is within x_tolerance long before
        // the values at its vertices are within f_tolerance: with f_tolerance
        // too large to matter it stops there; with f_tolerance at zero it goes
        // on until its vertices agree, within a rounding of the floor.
        const double floor_at = std::sqrt(2.0) - 1.0;
        const auto steep = [floor_at](const std::array<double, 1>& x) {
            return 1e30 * (x[0] - floor_at) * (x[0] - floor_at);
        };
        SimplexSearch search{};
        search.x_tolerance = 1e-6;

        search.f_tolerance = 1e300;
        const SimplexResult<1> loose = touchstone::nelder_mead(steep, {0.0}, search);
        search.f_tolerance = 0.0;
        const SimplexResult<1> strict = touchstone::nelder_mead(steep, {0.0}, search);

        CHECK(loose.converged);
        CHECK(strict.converged);
        CHECK(std::abs(loose.point[0] - floor_at) > 1e-12);
        CHECK(std::abs(strict.point[0] - floor_at) <= 1e-15);
        CHECK(strict.evaluations > loose.evaluations);
        MESSAGE("a steep valley: within x_tolerance alone, " << std::abs(loose.point[0] - floor_at)
                << " from its floor in " << loose.evaluations << " evaluations; with f_tolerance "
                << "0 as well, " << std::abs(strict.point[0] - floor_at) << " in "
                << strict.evaluations);
    }

    TEST_CASE("the search's defaults are the header's")
    {
        const SimplexSearch s{};
        CHECK(s.initial_step == 0.1);
        CHECK(s.x_tolerance == 1e-10);
        CHECK(s.f_tolerance == 1e-14);
        CHECK(s.max_evaluations == 2000);
    }
}
