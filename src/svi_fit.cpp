#include <touchstone/svi_fit.hpp>

#include <touchstone/detail/scales.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace touchstone {
namespace {

using Vector3 = std::array<double, 3>;
constexpr double infinity = std::numeric_limits<double>::infinity();
constexpr double epsilon = std::numeric_limits<double>::epsilon();

/// The inner problem holds each wing this far inside its limit, so that the
/// slopes `butterfly_test` forms from the slice are still below the limit after
/// the roundings of `b = c / sigma`, `rho = d / c` and their products: a few
/// ulps, against a margin of about 4,500.
constexpr double wing_margin = 1.0 - 1e-12;

/// A diagonal entry of a triangular factor this small, against the largest, is
/// taken as zero: the columns it came from are dependent to within rounding.
/// The reflections form each entry to within a few ulps of the largest, so a
/// small multiple of epsilon is the least that is not rounding; anything much
/// larger would discard a face that a wide `sigma` makes nearly dependent but
/// that still holds the answer (at a `sigma` of 300 over the market's quotes,
/// about 1e-7).
constexpr double rank_tolerance = 64.0 * epsilon;

// --- Least squares by Householder reflections -----------------------------------

/// Reduce the `rows × cols` matrix `m` (stored by column, `cols <= 3`) to upper
/// triangular form in place by Householder reflections, applying each to `rhs`
/// as well. The triangle's diagonal goes to `diagonal`; its entries above the
/// diagonal are left in `m`. False if a column is zero or not finite.
///
/// Orthogonal reflections keep the problem's condition number as it is, where
/// the normal equations would square it: a narrow `sigma` makes `y` and
/// `sqrt(y² + 1)` nearly dependent on the quotes on one side of `m`.
bool reduce(double* m, std::size_t rows, std::size_t cols, double* rhs, Vector3& diagonal)
{
    for (std::size_t j = 0; j < cols; ++j) {
        double* column = m + j * rows;
        double scale = 0.0;
        for (std::size_t i = j; i < rows; ++i) {
            scale = std::max(scale, std::abs(column[i]));
        }
        if (!std::isfinite(scale) || !(scale > 0.0)) {
            return false;
        }
        double sum = 0.0;
        for (std::size_t i = j; i < rows; ++i) {
            const double scaled = column[i] / scale;
            sum += scaled * scaled;
        }
        const double norm = scale * std::sqrt(sum);
        const double alpha = column[j] > 0.0 ? -norm : norm;
        column[j] -= alpha;
        double length = 0.0;
        for (std::size_t i = j; i < rows; ++i) {
            length += column[i] * column[i];
        }
        const auto reflect = [&](double* target) {
            double dot = 0.0;
            for (std::size_t i = j; i < rows; ++i) {
                dot += column[i] * target[i];
            }
            const double factor = 2.0 * dot / length;
            for (std::size_t i = j; i < rows; ++i) {
                target[i] -= factor * column[i];
            }
        };
        for (std::size_t l = j + 1; l < cols; ++l) {
            reflect(m + l * rows);
        }
        reflect(rhs);
        diagonal[j] = alpha;
    }
    return true;
}

/// The least-squares solution of `m t = rhs` for `m` as `reduce` takes it, and
/// its residual sum of squares. False if `m` is rank-deficient to within
/// rounding, or anything formed is not finite. `m` and `rhs` are overwritten.
bool solve(double* m, std::size_t rows, std::size_t cols, double* rhs, Vector3& t, double& residual)
{
    Vector3 diagonal{};
    if (!reduce(m, rows, cols, rhs, diagonal)) {
        return false;
    }
    double largest = 0.0;
    for (std::size_t j = 0; j < cols; ++j) {
        largest = std::max(largest, std::abs(diagonal[j]));
    }
    for (std::size_t j = 0; j < cols; ++j) {
        if (!(std::abs(diagonal[j]) > rank_tolerance * largest)) {
            return false;
        }
    }
    for (std::size_t j = cols; j-- > 0;) {
        double sum = rhs[j];
        for (std::size_t l = j + 1; l < cols; ++l) {
            sum -= m[l * rows + j] * t[l];
        }
        t[j] = sum / diagonal[j];
    }
    residual = 0.0;
    for (std::size_t i = cols; i < rows; ++i) {
        residual += rhs[i] * rhs[i];
    }
    for (std::size_t j = 0; j < cols; ++j) {
        if (!std::isfinite(t[j])) {
            return false;
        }
    }
    return std::isfinite(residual);
}

// --- The inner problem: A, d and c for one m and sigma ---------------------------

/// The quotes as the inner problem uses them, in ascending `k`: each row of the
/// weighted problem is divided by `2 vol T`, and its target is `vol² T` so
/// divided.
struct Prepared {
    std::vector<double> k;
    std::vector<double> scale;   ///< `2 vol T`
    std::vector<double> target;  ///< `vol² T / (2 vol T)`
    std::vector<double> vol;
    double scale_of_objective{};  ///< `sum of target²`: the objective of `w = 0`.
    double a_floor{};
    double a_ceiling{};
};

/// A limit on `d` and `c`: `along_d d + along_c c <= bound`.
struct Line {
    double along_d{};
    double along_c{};
    double bound{};
};

/// The five limits on `(d, c)`, in this order: `c >= 0`; `d <= rho_max c` and
/// `−d <= rho_max c`; `c + d` and `c − d` at most the wing limit times `sigma`.
/// `(c + d) / sigma` is the right wing's slope and `(c − d) / sigma` the left's.
enum LineIndex : std::size_t { c_floor, rho_upper, rho_lower, right_wing, left_wing, line_count };

using Lines = std::array<Line, line_count>;

Lines lines_for(const SviFitSettings& settings, double sigma)
{
    const double rho = settings.max_abs_rho;
    const double wing = wing_margin * settings.max_wing_slope * sigma;
    return Lines{Line{0.0, -1.0, 0.0}, Line{1.0, -rho, 0.0}, Line{-1.0, -rho, 0.0},
                 Line{1.0, 1.0, wing}, Line{-1.0, 1.0, wing}};
}

/// Where `A` is held: free, on its floor, or on its ceiling.
enum class Level { free, floor, ceiling };

/// One face, edge or corner of the limits: `A`'s level, and the lines on which
/// `(d, c)` is held, none, one or two.
struct Face {
    Level level{Level::free};
    unsigned active{};  ///< One bit a line.
};

/// The inner problem's answer at one `(m, sigma)`.
struct Inner {
    Vector3 x{};  ///< `A`, `d`, `c`.
    double objective{infinity};
    Face face{};
};

/// The weighted problem reduced to `|| R x − r̂ ||² + tail`: `R` upper
/// triangular. Every face's problem is then solved on `R` alone, and compared by
/// `|| R x − r̂ ||²`, which no large constant has been added to.
struct Reduced {
    std::array<Vector3, 3> r{};  ///< `r[i][j]`, zero below the diagonal.
    Vector3 r_hat{};
    double tail{};
};

/// The least objective on a face: `x = x0 + E t` with `t` free, `E`'s `count`
/// columns the face's free directions.
bool solve_on_face(const Reduced& reduced, const Vector3& x0, const std::array<Vector3, 3>& directions,
                   std::size_t count, Vector3& x, double& objective)
{
    std::array<double, 9> m{};
    Vector3 rhs{};
    for (std::size_t i = 0; i < 3; ++i) {
        double fixed = 0.0;
        for (std::size_t j = i; j < 3; ++j) {
            fixed += reduced.r[i][j] * x0[j];
        }
        rhs[i] = reduced.r_hat[i] - fixed;
        for (std::size_t l = 0; l < count; ++l) {
            double sum = 0.0;
            for (std::size_t j = i; j < 3; ++j) {
                sum += reduced.r[i][j] * directions[l][j];
            }
            m[l * 3 + i] = sum;
        }
    }
    x = x0;
    double residual = 0.0;
    if (count == 0) {
        for (const double value : rhs) {
            residual += value * value;
        }
    } else {
        Vector3 t{};
        if (!solve(m.data(), 3, count, rhs.data(), t, residual)) {
            return false;
        }
        for (std::size_t l = 0; l < count; ++l) {
            for (std::size_t j = 0; j < 3; ++j) {
                x[j] += t[l] * directions[l][j];
            }
        }
    }
    objective = residual + reduced.tail;
    return std::isfinite(objective);
}

/// Every limit the face does not hold is satisfied at `x`. The ones it holds are
/// satisfied by construction, to rounding, and are not tested again.
bool inside(const Vector3& x, const Face& face, const Lines& lines, const Prepared& quotes)
{
    if (face.level != Level::floor && !(x[0] >= quotes.a_floor)) {
        return false;
    }
    if (face.level != Level::ceiling && !(x[0] <= quotes.a_ceiling)) {
        return false;
    }
    for (std::size_t i = 0; i < line_count; ++i) {
        if ((face.active & (1u << i)) == 0u) {
            const Line& line = lines[i];
            if (!(line.along_d * x[1] + line.along_c * x[2] <= line.bound)) {
                return false;
            }
        }
    }
    return true;
}

/// The point of `(d, c)` the face's lines fix, and the directions it leaves
/// free. False for two lines that are parallel.
bool place(unsigned active, const Lines& lines, double& d0, double& c0,
           std::array<std::array<double, 2>, 2>& open, std::size_t& count)
{
    std::array<std::size_t, 2> held{};
    std::size_t n = 0;
    for (std::size_t i = 0; i < line_count; ++i) {
        if ((active & (1u << i)) != 0u) {
            held[n++] = i;
        }
    }
    if (n == 0) {
        d0 = c0 = 0.0;
        open = {{{1.0, 0.0}, {0.0, 1.0}}};
        count = 2;
        return true;
    }
    if (n == 1) {
        const Line& line = lines[held[0]];
        const double length = line.along_d * line.along_d + line.along_c * line.along_c;
        d0 = line.bound * line.along_d / length;
        c0 = line.bound * line.along_c / length;
        open[0] = {-line.along_c, line.along_d};
        count = 1;
        return true;
    }
    const Line& one = lines[held[0]];
    const Line& two = lines[held[1]];
    const double determinant = one.along_d * two.along_c - two.along_d * one.along_c;
    if (determinant == 0.0) {
        return false;
    }
    d0 = (one.bound * two.along_c - two.bound * one.along_c) / determinant;
    c0 = (one.along_d * two.bound - two.along_d * one.bound) / determinant;
    count = 0;
    return true;
}

/// Every set of at most two of the five lines: none, each alone, each pair.
constexpr std::array<unsigned, 16> line_sets = [] {
    std::array<unsigned, 16> sets{};
    std::size_t n = 1;
    for (unsigned i = 0; i < line_count; ++i) {
        sets[n++] = 1u << i;
    }
    for (unsigned i = 0; i < line_count; ++i) {
        for (unsigned j = i + 1; j < line_count; ++j) {
            sets[n++] = (1u << i) | (1u << j);
        }
    }
    return sets;
}();

/// The best `A`, `d` and `c` at one `(m, sigma)`: the stationary point if it is
/// inside the limits, otherwise the least objective over every face, edge and
/// corner of them, the first of equals in the order `Level` then `line_sets`.
Inner solve_inner(const Prepared& quotes, const SviFitSettings& settings, double m, double sigma,
                  std::vector<double>& design, std::vector<double>& rhs)
{
    const std::size_t n = quotes.k.size();
    for (std::size_t i = 0; i < n; ++i) {
        const double y = (quotes.k[i] - m) / sigma;
        design[i] = 1.0 / quotes.scale[i];
        design[n + i] = y / quotes.scale[i];
        design[2 * n + i] = std::hypot(y, 1.0) / quotes.scale[i];
        rhs[i] = quotes.target[i];
    }
    Inner best{};
    Vector3 diagonal{};
    if (!reduce(design.data(), n, 3, rhs.data(), diagonal)) {
        return best;
    }
    Reduced reduced{};
    for (std::size_t i = 0; i < 3; ++i) {
        reduced.r[i][i] = diagonal[i];
        for (std::size_t j = i + 1; j < 3; ++j) {
            reduced.r[i][j] = design[j * n + i];
        }
        reduced.r_hat[i] = rhs[i];
    }
    for (std::size_t i = 3; i < n; ++i) {
        reduced.tail += rhs[i] * rhs[i];
    }

    const Lines lines = lines_for(settings, sigma);
    const auto try_face = [&](const Face& face) {
        double d0{};
        double c0{};
        std::array<std::array<double, 2>, 2> free_dc{};
        std::size_t free_count{};
        if (!place(face.active, lines, d0, c0, free_dc, free_count)) {
            return false;
        }
        std::array<Vector3, 3> directions{};
        std::size_t count = 0;
        Vector3 x0{0.0, d0, c0};
        switch (face.level) {
        case Level::free:
            directions[count++] = {1.0, 0.0, 0.0};
            break;
        case Level::floor:
            x0[0] = quotes.a_floor;
            break;
        case Level::ceiling:
            x0[0] = quotes.a_ceiling;
            break;
        }
        for (std::size_t l = 0; l < free_count; ++l) {
            directions[count++] = {0.0, free_dc[l][0], free_dc[l][1]};
        }
        Vector3 x{};
        double objective{};
        if (!solve_on_face(reduced, x0, directions, count, x, objective)
            || !inside(x, face, lines, quotes) || !(objective < best.objective)) {
            return false;
        }
        best = Inner{x, objective, face};
        return true;
    };

    if (try_face(Face{})) {
        return best;
    }
    for (const Level level : {Level::free, Level::floor, Level::ceiling}) {
        for (const unsigned active : line_sets) {
            try_face(Face{level, active});
        }
    }
    return best;
}

/// `sigma` from the searched variable `ln sigma`, on its floor wherever that is
/// below it.
double sigma_from(double log_sigma, const SviFitSettings& settings)
{
    return std::max(std::exp(log_sigma), settings.min_sigma);
}

Prepared prepare(std::span<const SviQuote> given, double expiry_years, const SviFitSettings& settings)
{
    if (!std::isfinite(expiry_years) || !(expiry_years > 0.0)) {
        throw std::invalid_argument("svi fit: expiry_years must be finite and above zero");
    }
    if (given.size() < settings.min_quotes) {
        throw std::invalid_argument("svi fit: there must be at least min_quotes quotes ("
                                    + std::to_string(settings.min_quotes) + ")");
    }
    std::vector<SviQuote> quotes(given.begin(), given.end());
    for (const SviQuote& quote : quotes) {
        if (!std::isfinite(quote.k)) {
            throw std::invalid_argument("svi fit: every quote's k must be finite");
        }
        if (!std::isfinite(quote.vol) || !(quote.vol > 0.0)) {
            throw std::invalid_argument("svi fit: every quote's vol must be finite and above zero");
        }
    }
    std::sort(quotes.begin(), quotes.end(),
              [](const SviQuote& one, const SviQuote& other) { return one.k < other.k; });
    for (std::size_t i = 1; i < quotes.size(); ++i) {
        if (quotes[i].k == quotes[i - 1].k) {
            throw std::invalid_argument("svi fit: two quotes are at the same k");
        }
    }

    Prepared prepared{};
    double largest_total_variance = 0.0;
    for (const SviQuote& quote : quotes) {
        const double total = detail::total_variance(quote.vol, expiry_years);
        const double scale = detail::total_variance_per_vol(quote.vol, expiry_years);
        if (!std::isfinite(total) || !(total > 0.0) || !std::isfinite(scale) || !(scale > 0.0)) {
            throw std::invalid_argument(
                "svi fit: a double cannot hold a quote's total variance vol^2 T, or 2 vol T, "
                "above zero");
        }
        prepared.k.push_back(quote.k);
        prepared.vol.push_back(quote.vol);
        prepared.scale.push_back(scale);
        prepared.target.push_back(total / scale);
        prepared.scale_of_objective += prepared.target.back() * prepared.target.back();
        largest_total_variance = std::max(largest_total_variance, total);
    }
    prepared.a_floor = settings.min_a;
    prepared.a_ceiling = settings.max_a_over_largest_total_variance * largest_total_variance;
    if (!std::isfinite(prepared.a_ceiling)) {
        throw std::invalid_argument("svi fit: the ceiling on a overflows a double");
    }
    if (!(prepared.a_floor <= prepared.a_ceiling)) {
        throw std::invalid_argument("svi fit: the floor on a is above its ceiling for these quotes");
    }
    return prepared;
}

/// The slice the inner answer `x` is, at `m` and `sigma`, and the limits it sits on.
SviFit to_fit(const Inner& inner, double m, double sigma, double expiry_years,
              const SviFitSettings& settings)
{
    const auto [a, d, c] = inner.x;
    SviFit fit{};
    SviFitLimits& on = fit.report.on_limit;
    fit.slice = SviSlice{a, 0.0, 0.0, m, sigma, expiry_years};
    if (c > 0.0) {
        fit.slice.b = c / sigma;
        on.rho = (inner.face.active & ((1u << rho_upper) | (1u << rho_lower))) != 0u;
        // On a rho line `d / c` is the limit only to a rounding, which can fall
        // on either side of it; the slice carries the limit itself.
        fit.slice.rho = on.rho ? std::copysign(settings.max_abs_rho, d)
                               : std::clamp(d / c, -settings.max_abs_rho, settings.max_abs_rho);
    } else {
        on.flat = true;
    }
    on.right_wing = (inner.face.active & (1u << right_wing)) != 0u;
    on.left_wing = (inner.face.active & (1u << left_wing)) != 0u;
    on.sigma = sigma == settings.min_sigma;
    on.a_floor = inner.face.level == Level::floor;
    on.a_ceiling = inner.face.level == Level::ceiling;
    return fit;
}

}  // namespace

void require_valid(const SviFitSettings& settings)
{
    if (!std::isfinite(settings.max_abs_rho) || !(settings.max_abs_rho >= 0.0)
        || !(settings.max_abs_rho < 1.0)) {
        throw std::invalid_argument("svi fit: max_abs_rho must be at least zero and below one");
    }
    if (!std::isfinite(settings.max_wing_slope) || !(settings.max_wing_slope > 0.0)
        || !(settings.max_wing_slope <= wing_slope_bound)) {
        throw std::invalid_argument(
            "svi fit: max_wing_slope must be above zero and at most wing_slope_bound");
    }
    if (!std::isfinite(settings.min_sigma) || !(settings.min_sigma > 0.0)) {
        throw std::invalid_argument("svi fit: min_sigma must be finite and above zero");
    }
    if (!std::isfinite(settings.min_a)) {
        throw std::invalid_argument("svi fit: min_a must be finite");
    }
    if (!std::isfinite(settings.max_a_over_largest_total_variance)
        || !(settings.max_a_over_largest_total_variance > 0.0)) {
        throw std::invalid_argument(
            "svi fit: max_a_over_largest_total_variance must be finite and above zero");
    }
    if (settings.min_quotes < 3) {
        throw std::invalid_argument(
            "svi fit: min_quotes must be at least three, the unknowns of the inner problem");
    }
    if (settings.start_m.empty() || settings.start_sigma.empty()) {
        throw std::invalid_argument("svi fit: there must be at least one start_m and one start_sigma");
    }
    for (const double reach : settings.start_m) {
        if (!std::isfinite(reach) || !(std::abs(reach) <= 1.0)) {
            throw std::invalid_argument("svi fit: every start_m must be in [-1, 1]");
        }
    }
    for (const double sigma : settings.start_sigma) {
        if (!std::isfinite(sigma) || !(sigma > 0.0)) {
            throw std::invalid_argument("svi fit: every start_sigma must be finite and above zero");
        }
    }
    require_valid(settings.search);
}

SviFit fit_svi_slice(std::span<const SviQuote> quotes, double expiry_years,
                     const SviFitSettings& settings)
{
    require_valid(settings);
    const Prepared prepared = prepare(quotes, expiry_years, settings);

    const std::size_t n = prepared.k.size();
    std::vector<double> design(3 * n);
    std::vector<double> rhs(n);
    std::size_t evaluations = 0;
    const auto objective = [&](const std::array<double, 2>& at) {
        ++evaluations;
        return solve_inner(prepared, settings, at[0], sigma_from(at[1], settings), design, rhs)
                   .objective
               / prepared.scale_of_objective;
    };

    SimplexResult<2> best{};
    best.value = infinity;
    std::size_t starts = 0;
    for (const double reach : settings.start_m) {
        const double m = reach < 0.0 ? -reach * prepared.k.front() : reach * prepared.k.back();
        for (const double sigma : settings.start_sigma) {
            const SimplexResult<2> found =
                nelder_mead(objective, std::array<double, 2>{m, std::log(sigma)}, settings.search);
            ++starts;
            if (starts == 1 || found.value < best.value) {
                best = found;
            }
        }
    }
    // The objective is never below zero, so a best value within f_tolerance of
    // zero is within the stopping rule's own tolerance of the least any point
    // can have, converged or not: where every (m, sigma) fits exactly, as for a
    // flat smile, the search has nothing to converge on.
    if (!best.converged && !(best.value <= settings.search.f_tolerance)) {
        throw std::runtime_error(
            "svi fit: the search that found the best fit ran out of evaluations before it converged");
    }

    const double m = best.point[0];
    const double sigma = sigma_from(best.point[1], settings);
    ++evaluations;
    const Inner inner = solve_inner(prepared, settings, m, sigma, design, rhs);
    SviFit fit = to_fit(inner, m, sigma, expiry_years, settings);
    fit.report.objective = inner.objective;
    fit.report.evaluations = evaluations;
    fit.report.starts = starts;

    try {
        require_valid(fit.slice);
    } catch (const std::invalid_argument& refused) {
        throw std::runtime_error(std::string("svi fit: the best fit is not a valid slice: ")
                                 + refused.what());
    }
    if (!(detail::svi_left_wing_slope(fit.slice.b, fit.slice.rho) < settings.max_wing_slope)
        || !(detail::svi_right_wing_slope(fit.slice.b, fit.slice.rho) < settings.max_wing_slope)) {
        throw std::runtime_error("svi fit: the best fit has a wing at or above max_wing_slope");
    }

    double sum_of_squares = 0.0;
    try {
        for (std::size_t i = 0; i < n; ++i) {
            const double error = vol(fit.slice, prepared.k[i]) - prepared.vol[i];
            fit.report.max_error = std::max(fit.report.max_error, std::abs(error));
            sum_of_squares += error * error;
        }
    } catch (const std::invalid_argument& refused) {
        throw std::runtime_error(std::string("svi fit: the best fit cannot be valued at a quote: ")
                                 + refused.what());
    }
    fit.report.rms_error = std::sqrt(sum_of_squares / static_cast<double>(n));
    if (!std::isfinite(fit.report.max_error) || !std::isfinite(fit.report.rms_error)) {
        throw std::runtime_error("svi fit: the best fit's errors overflow a double");
    }
    return fit;
}

}  // namespace touchstone
