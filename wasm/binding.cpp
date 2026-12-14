// The library, bound for JavaScript.
//
// Everything here is translation: plain JavaScript objects in, the library's
// value types across, plain JavaScript objects and `Float64Array`s back. No
// arithmetic is done on the way through. A number the tutorial shows is a number
// the library computed, which is the point of putting the library in the browser
// at all.
//
// The names and shapes are the tutorial's `PricingBackend` interface where it
// has one — camelCase fields, `'call'` and `'put'`, partial settings filled from
// the library's defaults — so that the site's backend is a thin wrapper around
// this module rather than a second translation. Beyond that interface: the Monte
// Carlo, the grid with its whole solution surface, and bump-and-revalue Greeks
// over any of the three pricers; the payoff, N(x) and the normal density; a
// sample of paths stepped from normals the caller supplies; the closed form at
// many points in one call; the Newton-then-Brent implied-volatility solver
// beside the safeguarded one; and the volatility surface: the forward and `k`, a
// slice's total variance, slope, curvature, volatility, `g` and density at many
// `k` and its butterfly test, the fit of one expiry's quotes to a slice, a
// surface's same six numbers at one expiry with its butterfly and calendar tests,
// and a vanilla priced from a surface. The demos need these and the site cannot
// add them itself.
//
// ## Arrays
//
// An array argument is a `Float64Array` or a plain array of numbers, copied into
// the module in one crossing; an array result is a `Float64Array` copy. Over many
// points, the loop is a library function called once where the library has one —
// the closed form at many points, a sample of paths — and otherwise it is this
// file's, calling the library's one-point function at each point: `k` at each
// strike, and the six numbers of a smile at each `k`. Either way a demo's redraw
// crosses the boundary a few times rather than once a point, and every number
// in the arrays is one the library computed.
//
// ## Errors
//
// The library refuses an input by throwing `std::invalid_argument`, and refuses
// to return a result it will not stand behind — a fit whose search ran out of
// evaluations, or whose best answer is not a slice it can return; a scan whose
// root search ran out of steps — by throwing `std::runtime_error`. Nothing may
// be thrown out of the module: an exception of either language that unwinds
// WebAssembly frames leaves the module's stack pointer where those frames had
// moved it, and enough refusals in a row exhaust the stack. So every bound
// function catches every C++ exception inside the module and *returns* a
// JavaScript error in its place — a `RangeError` for an input the library
// rejects, which is what the tutorial's TypeScript threw for the same inputs; a
// `TypeError` for an argument of the wrong shape, which the library never sees;
// a plain `Error` for a result the library will not return, or anything else —
// and `errors.post.js` throws it once the call has returned. A caller can so
// tell "this input was refused" from "the library would not return this". The
// functions are registered under `raw_` names and that file puts the throwing
// ones in their place.

#include <touchstone/black_scholes.hpp>
#include <touchstone/bump_greeks.hpp>
#include <touchstone/contract.hpp>
#include <touchstone/implied_vol.hpp>
#include <touchstone/monte_carlo.hpp>
#include <touchstone/normal.hpp>
#include <touchstone/paths.hpp>
#include <touchstone/pde.hpp>
#include <touchstone/rng.hpp>
#include <touchstone/svi.hpp>
#include <touchstone/svi_fit.hpp>
#include <touchstone/svi_surface.hpp>

#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

using emscripten::val;
using namespace touchstone;

// --- Errors ----------------------------------------------------------------

/// An argument JavaScript passed that is the wrong kind of thing: not an
/// object, a field that is not a number, a name that is not one of the allowed
/// strings. Raised as a `TypeError`.
struct ArgumentError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

/// `compute()`, or, if it throws, the JavaScript error the exception becomes.
///
/// The error is built inside the handler from the exception's own message,
/// without a C++ allocation that could itself throw, and returned: the
/// module's frames are left the ordinary way whatever happened in them.
template <class Compute>
val guarded(Compute&& compute)
{
    const auto error = [](const char* kind, const char* message) {
        return val::global(kind).new_(val::u8string(message));
    };
    try {
        return compute();
    } catch (const ArgumentError& thrown) {
        return error("TypeError", thrown.what());
    } catch (const std::invalid_argument& thrown) {
        return error("RangeError", thrown.what());
    } catch (const std::exception& thrown) {
        return error("Error", thrown.what());
    } catch (...) {
        return error("Error", "a C++ exception that is not a std::exception");
    }
}

// --- Names -----------------------------------------------------------------
//
// Each enumeration's JavaScript names, written once and read in both
// directions.

template <class E>
using NameTable = std::span<const std::pair<E, std::string_view>>;

constexpr std::array option_types{
    std::pair{OptionType::Call, std::string_view{"call"}},
    std::pair{OptionType::Put, std::string_view{"put"}},
};

constexpr std::array schemes{
    std::pair{Scheme::ExactTerminal, std::string_view{"exact"}},
    std::pair{Scheme::EulerMaruyama, std::string_view{"euler"}},
};

/// What `bumpGreeks` revalues with.
enum class Pricer { ClosedForm, CrankNicolson, MonteCarlo };

constexpr std::array pricers{
    std::pair{Pricer::ClosedForm, std::string_view{"closedForm"}},
    std::pair{Pricer::CrankNicolson, std::string_view{"crankNicolson"}},
    std::pair{Pricer::MonteCarlo, std::string_view{"monteCarlo"}},
};

constexpr std::array exercises{
    std::pair{Exercise::European, std::string_view{"european"}},
    std::pair{Exercise::American, std::string_view{"american"}},
};

constexpr std::array implied_vol_methods{
    std::pair{ImpliedVolMethod::Newton, std::string_view{"newton"}},
    std::pair{ImpliedVolMethod::Brent, std::string_view{"brent"}},
    std::pair{ImpliedVolMethod::Exact, std::string_view{"exact"}},
};

constexpr std::array butterfly_verdicts{
    std::pair{ButterflyVerdict::WingTooSteep, std::string_view{"wingTooSteep"}},
    std::pair{ButterflyVerdict::NegativeDensity, std::string_view{"negativeDensity"}},
    std::pair{ButterflyVerdict::NoneFound, std::string_view{"noneFound"}},
};

constexpr std::array calendar_verdicts{
    std::pair{CalendarVerdict::LaterWingFlatter, std::string_view{"laterWingFlatter"}},
    std::pair{CalendarVerdict::SlicesCross, std::string_view{"slicesCross"}},
    std::pair{CalendarVerdict::NoneFound, std::string_view{"noneFound"}},
};

[[nodiscard]] NameTable<OptionType> names_of(OptionType) { return option_types; }
[[nodiscard]] NameTable<Scheme> names_of(Scheme) { return schemes; }
[[nodiscard]] NameTable<Exercise> names_of(Exercise) { return exercises; }
[[nodiscard]] NameTable<Pricer> names_of(Pricer) { return pricers; }
[[nodiscard]] NameTable<ImpliedVolMethod> names_of(ImpliedVolMethod) { return implied_vol_methods; }
[[nodiscard]] NameTable<ButterflyVerdict> names_of(ButterflyVerdict) { return butterfly_verdicts; }
[[nodiscard]] NameTable<CalendarVerdict> names_of(CalendarVerdict) { return calendar_verdicts; }

template <class E>
[[nodiscard]] std::string_view name(E value)
{
    for (const auto& [candidate, text] : names_of(value)) {
        if (candidate == value) {
            return text;
        }
    }
    return {};
}

template <class E>
[[nodiscard]] std::string allowed_names()
{
    std::string list;
    for (const auto& [candidate, text] : names_of(E{})) {
        list += list.empty() ? "'" : ", '";
        list += text;
        list += "'";
    }
    return list;
}

// --- Reading one JavaScript value ------------------------------------------
//
// `path` is the argument's name as the caller would write it — `option.strike`
// — so that a refusal says which field it was.

void read_value(const val& value, const std::string& path, double& out)
{
    if (value.typeOf().as<std::string>() != "number") {
        throw ArgumentError(path + " must be a number");
    }
    out = value.as<double>();
}

void read_value(const val& value, const std::string& path, bool& out)
{
    if (value.typeOf().as<std::string>() != "boolean") {
        throw ArgumentError(path + " must be a boolean");
    }
    out = value.as<bool>();
}

/// An integer in `[0, max]`, exactly: no rounding, no wrapping.
template <class Integer>
void read_integer(const val& value, const std::string& path, Integer& out)
{
    double number{};
    read_value(value, path, number);
    constexpr double max = static_cast<double>(std::numeric_limits<Integer>::max());
    if (!(number >= 0.0 && number <= max && std::floor(number) == number)) {
        throw std::invalid_argument(path + " must be an integer from 0 to "
                                    + std::to_string(std::numeric_limits<Integer>::max()));
    }
    out = static_cast<Integer>(number);
}

void read_value(const val& value, const std::string& path, std::uint32_t& out)
{
    read_integer(value, path, out);
}

void read_value(const val& value, const std::string& path, std::size_t& out)
{
    read_integer(value, path, out);
}

template <class E>
    requires std::is_enum_v<E>
void read_value(const val& value, const std::string& path, E& out)
{
    if (value.typeOf().as<std::string>() == "string") {
        const std::string text = value.as<std::string>();
        for (const auto& [candidate, candidate_name] : names_of(E{})) {
            if (candidate_name == text) {
                out = candidate;
                return;
            }
        }
    }
    throw ArgumentError(path + " must be one of " + allowed_names<E>());
}

[[nodiscard]] val to_js(double value) { return val(value); }
[[nodiscard]] val to_js(bool value) { return val(value); }
[[nodiscard]] val to_js(std::uint32_t value) { return val(static_cast<double>(value)); }
[[nodiscard]] val to_js(std::size_t value) { return val(static_cast<double>(value)); }

template <class E>
    requires std::is_enum_v<E>
[[nodiscard]] val to_js(E value)
{
    return val(std::string(name(value)));
}

[[nodiscard]] val to_js(SafeguardedStatus status) { return val(std::string(to_string(status))); }

/// The elements of `value`, which must each be a number, or a `TypeError`
/// naming the first that is not.
void require_numbers(const val& value, const std::string& path)
{
    const auto length = value["length"].as<std::size_t>();
    for (std::size_t i = 0; i < length; ++i) {
        if (value[i].typeOf().as<std::string>() != "number") {
            throw ArgumentError(path + "[" + std::to_string(i) + "] must be a number");
        }
    }
}

/// An array argument: a `Float64Array`, or an array whose every element is a
/// number. NaN and the infinities are numbers, and reach the library as they
/// would at one value: the closed form and the paths refuse them, and the payoff
/// and the normal functions, which refuse nothing, answer them.
[[nodiscard]] std::vector<double> read_numbers(const val& value, const std::string& path)
{
    if (value.instanceof(val::global("Float64Array"))) {
        return emscripten::convertJSArrayToNumberVector<double>(value);
    }
    if (!val::global("Array").call<bool>("isArray", value)) {
        throw ArgumentError(path + " must be a Float64Array or an array of numbers");
    }
    // The copy turns anything into a number, a string or a hole included, so a
    // plain array's elements are checked. `Number.isFinite` over the whole
    // array is one crossing and passes nearly every array a caller sends; one
    // it fails is checked an element at a time, before the copy, which a BigInt
    // would make throw. It skips a hole, which the copy reads as NaN, so an
    // array it passes and whose copy holds a NaN is checked the same way.
    const bool finite = value.call<bool>("every", val::global("Number")["isFinite"]);
    if (!finite) {
        require_numbers(value, path);
    }
    std::vector<double> out = emscripten::convertJSArrayToNumberVector<double>(value);
    if (finite && std::ranges::any_of(out, [](double x) { return std::isnan(x); })) {
        require_numbers(value, path);
    }
    return out;
}

[[nodiscard]] val float64_array(std::span<const double> values)
{
    // A copy, not a view: a view into the module's memory is invalidated the
    // next time that memory grows.
    return val::global("Float64Array").new_(emscripten::typed_memory_view(values.size(), values.data()));
}

// --- Reading and writing whole objects -------------------------------------
//
// Each value type's JavaScript fields, written once as a table of names and
// members, and used both to read the type from an object and to write it to
// one.

template <class S, class M>
struct Field {
    const char* name;
    M S::*member;
};

template <class S>
struct Fields;

/// A value type with a table of its fields.
template <class S>
concept Described = requires { Fields<S>::list; };

/// Whether `T` is an array of value types that have tables: a surface's
/// slices, a report's stretches.
template <class T>
inline constexpr bool is_array_of_described = false;

template <Described S>
inline constexpr bool is_array_of_described<std::vector<S>> = true;

constexpr Field option_strike{"strike", &EuropeanVanilla::strike};
constexpr Field option_expiry{"expiryYears", &EuropeanVanilla::expiry_years};
constexpr Field option_type{"type", &EuropeanVanilla::type};

template <>
struct Fields<EuropeanVanilla> {
    static constexpr auto list = std::tuple{option_strike, option_expiry, option_type};
};

/// The fields of an option its payoff reads: the strike and the direction. Not
/// the expiry, on which the payoff does not depend, so that a caller drawing a
/// payoff is not made to supply one.
constexpr auto payoff_fields = std::tuple{option_strike, option_type};

constexpr Field market_spot{"spot", &BlackScholesMarket::spot};
constexpr Field market_vol{"vol", &BlackScholesMarket::vol};
constexpr Field market_rate{"rate", &BlackScholesMarket::rate};
constexpr Field market_dividend_yield{"dividendYield", &BlackScholesMarket::dividend_yield};

template <>
struct Fields<BlackScholesMarket> {
    static constexpr auto list = std::tuple{market_spot, market_vol, market_rate, market_dividend_yield};
};

/// The market's fields, less the volatility, under the market's names.
template <>
struct Fields<QuotedMarket> {
    static constexpr auto list = std::tuple{
        Field{market_spot.name, &QuotedMarket::spot},
        Field{market_rate.name, &QuotedMarket::rate},
        Field{market_dividend_yield.name, &QuotedMarket::dividend_yield},
    };
};

/// The seven outputs' names, in the order `price_and_greeks_columns` pairs each
/// output with its column, which says which member each name is.
constexpr std::array greek_names{"price", "delta", "gamma", "vega", "theta", "rho", "dividendRho"};
static_assert(greek_names.size() == price_and_greeks_columns.size());

template <>
struct Fields<PriceAndGreeks> {
    static constexpr auto list = []<std::size_t... I>(std::index_sequence<I...>) {
        return std::tuple{Field{greek_names[I], price_and_greeks_columns[I].second}...};
    }(std::make_index_sequence<greek_names.size()>{});
};

/// What a sweep holds fixed, under the option's and the market's names.
template <>
struct Fields<ClosedFormSweep> {
    static constexpr auto list = std::tuple{
        Field{option_strike.name, &ClosedFormSweep::strike},
        Field{option_type.name, &ClosedFormSweep::type},
        Field{market_vol.name, &ClosedFormSweep::vol},
        Field{market_rate.name, &ClosedFormSweep::rate},
        Field{market_dividend_yield.name, &ClosedFormSweep::dividend_yield},
    };
};

template <>
struct Fields<PathGrid> {
    static constexpr auto list = std::tuple{
        Field{"seed", &PathGrid::seed},
        Field{"horizon", &PathGrid::horizon},
    };
};

template <>
struct Fields<StepGrid> {
    static constexpr auto list = std::tuple{
        Field{"horizon", &StepGrid::horizon},
        Field{"steps", &StepGrid::steps},
    };
};

template <>
struct Fields<GbmDynamics> {
    static constexpr auto list = std::tuple{
        Field{"spot", &GbmDynamics::spot},
        Field{"drift", &GbmDynamics::drift},
        Field{"vol", &GbmDynamics::vol},
    };
};

template <>
struct Fields<ImpliedVolSettings> {
    static constexpr auto list = std::tuple{
        Field{"priceTolerance", &ImpliedVolSettings::price_tolerance},
        Field{"maxVol", &ImpliedVolSettings::max_vol},
        Field{"maxIterations", &ImpliedVolSettings::max_iterations},
    };
};

template <>
struct Fields<ImpliedVolResult> {
    static constexpr auto list = std::tuple{
        Field{"vol", &ImpliedVolResult::vol},
        Field{"priceResidual", &ImpliedVolResult::price_residual},
        Field{"vega", &ImpliedVolResult::vega},
        Field{"iterations", &ImpliedVolResult::iterations},
        Field{"method", &ImpliedVolResult::method},
        Field{"converged", &ImpliedVolResult::converged},
    };
};

template <>
struct Fields<SafeguardedSettings> {
    static constexpr auto list = std::tuple{
        Field{"initialVol", &SafeguardedSettings::initial_vol},
        Field{"minVol", &SafeguardedSettings::min_vol},
        Field{"maxVol", &SafeguardedSettings::max_vol},
        Field{"priceTolerance", &SafeguardedSettings::price_tolerance},
        Field{"volTolerance", &SafeguardedSettings::vol_tolerance},
        Field{"maxIterations", &SafeguardedSettings::max_iterations},
        Field{"trace", &SafeguardedSettings::record_steps},
    };
};

template <>
struct Fields<SafeguardedStep> {
    static constexpr auto list = std::tuple{
        Field{"iteration", &SafeguardedStep::iteration},
        Field{"vol", &SafeguardedStep::vol},
        Field{"price", &SafeguardedStep::price},
        Field{"priceError", &SafeguardedStep::price_error},
    };
};

template <>
struct Fields<SafeguardedResult> {
    static constexpr auto list = std::tuple{
        Field{"vol", &SafeguardedResult::vol},
        Field{"status", &SafeguardedResult::status},
        Field{"converged", &SafeguardedResult::converged},
        Field{"iterations", &SafeguardedResult::iterations},
        Field{"bisections", &SafeguardedResult::bisections},
        Field{"priceResidual", &SafeguardedResult::price_residual},
        Field{"vega", &SafeguardedResult::vega},
    };
};

template <>
struct Fields<MonteCarloSettings> {
    static constexpr auto list = std::tuple{
        Field{"seed", &MonteCarloSettings::seed},
        Field{"paths", &MonteCarloSettings::paths},
        Field{"scheme", &MonteCarloSettings::scheme},
        Field{"steps", &MonteCarloSettings::steps},
        Field{"antithetic", &MonteCarloSettings::antithetic},
    };
};

template <>
struct Fields<MonteCarloResult> {
    static constexpr auto list = std::tuple{
        Field{"price", &MonteCarloResult::price},
        Field{"priceStandardError", &MonteCarloResult::price_standard_error},
        Field{"delta", &MonteCarloResult::delta},
        Field{"deltaStandardError", &MonteCarloResult::delta_standard_error},
        Field{"paths", &MonteCarloResult::paths},
        Field{"samples", &MonteCarloResult::samples},
        Field{"inTheMoney", &MonteCarloResult::in_the_money},
    };
};

template <>
struct Fields<PdeSettings> {
    static constexpr auto list = std::tuple{
        Field{"spaceIntervals", &PdeSettings::space_intervals},
        Field{"timeSteps", &PdeSettings::time_steps},
        Field{"halfWidthSigmas", &PdeSettings::half_width_sigmas},
        Field{"rannacherSteps", &PdeSettings::rannacher_steps},
        Field{"smoothPayoff", &PdeSettings::smooth_payoff},
    };
};

template <>
struct Fields<PdeResult> {
    static constexpr auto list = std::tuple{
        Field{"price", &PdeResult::price},
        Field{"delta", &PdeResult::delta},
        Field{"gamma", &PdeResult::gamma},
        Field{"spaceIntervals", &PdeResult::space_intervals},
        Field{"timeSteps", &PdeResult::time_steps},
        Field{"spotIndex", &PdeResult::spot_index},
        Field{"logSpotStep", &PdeResult::log_spot_step},
        Field{"timeStep", &PdeResult::time_step},
        Field{"lowerLogSpot", &PdeResult::lower_log_spot},
        Field{"upperLogSpot", &PdeResult::upper_log_spot},
        Field{"meshPeclet", &PdeResult::mesh_peclet},
        Field{"resolutionInSigmas", &PdeResult::resolution_in_sigmas},
        Field{"dominanceMargin", &PdeResult::dominance_margin},
    };
};

template <>
struct Fields<SurfaceSampling> {
    static constexpr auto list = std::tuple{
        Field{"everySteps", &SurfaceSampling::every_steps},
    };
};

template <>
struct Fields<BumpSizes> {
    static constexpr auto list = std::tuple{
        Field{"spotRelative", &BumpSizes::spot_relative},
        Field{"spotRelativeForGamma", &BumpSizes::spot_relative_for_gamma},
        Field{"volAbsolute", &BumpSizes::vol_absolute},
        Field{"rateAbsolute", &BumpSizes::rate_absolute},
        Field{"dividendYieldAbsolute", &BumpSizes::dividend_yield_absolute},
        Field{"expiryAbsolute", &BumpSizes::expiry_absolute},
    };
};

// --- The volatility surface's value types ------------------------------------

template <>
struct Fields<SviSlice> {
    static constexpr auto list = std::tuple{
        Field{"a", &SviSlice::a},
        Field{"b", &SviSlice::b},
        Field{"rho", &SviSlice::rho},
        Field{"m", &SviSlice::m},
        Field{"sigma", &SviSlice::sigma},
        Field{option_expiry.name, &SviSlice::expiry_years},
    };
};

template <>
struct Fields<SviSurface> {
    static constexpr auto list = std::tuple{
        Field{"slices", &SviSurface::slices},
    };
};

template <>
struct Fields<ScanSettings> {
    static constexpr auto list = std::tuple{
        Field{"lower", &ScanSettings::lower},
        Field{"upper", &ScanSettings::upper},
        Field{"points", &ScanSettings::points},
    };
};

template <>
struct Fields<NegativeStretch> {
    static constexpr auto list = std::tuple{
        Field{"lower", &NegativeStretch::lower},
        Field{"upper", &NegativeStretch::upper},
        Field{"lowerIsRangeEnd", &NegativeStretch::lower_is_range_end},
        Field{"upperIsRangeEnd", &NegativeStretch::upper_is_range_end},
    };
};

template <>
struct Fields<ButterflyTestReport> {
    static constexpr auto list = std::tuple{
        Field{"scanned", &ButterflyTestReport::scanned},
        Field{"leastG", &ButterflyTestReport::least_g},
        Field{"leastGAt", &ButterflyTestReport::least_g_at},
        Field{"negativeStretches", &ButterflyTestReport::negative_stretches},
        Field{"leftWingSlope", &ButterflyTestReport::left_wing_slope},
        Field{"rightWingSlope", &ButterflyTestReport::right_wing_slope},
        Field{"leftWingTooSteep", &ButterflyTestReport::left_wing_too_steep},
        Field{"rightWingTooSteep", &ButterflyTestReport::right_wing_too_steep},
        Field{"verdict", &ButterflyTestReport::verdict},
    };
};

template <>
struct Fields<CalendarPair> {
    static constexpr auto list = std::tuple{
        Field{"earlierExpiryYears", &CalendarPair::earlier_expiry_years},
        Field{"laterExpiryYears", &CalendarPair::later_expiry_years},
        Field{"leastGap", &CalendarPair::least_gap},
        Field{"leastGapAt", &CalendarPair::least_gap_at},
        Field{"negativeStretches", &CalendarPair::negative_stretches},
        Field{"earlierLeftWingSlope", &CalendarPair::earlier_left_wing_slope},
        Field{"earlierRightWingSlope", &CalendarPair::earlier_right_wing_slope},
        Field{"laterLeftWingSlope", &CalendarPair::later_left_wing_slope},
        Field{"laterRightWingSlope", &CalendarPair::later_right_wing_slope},
        Field{"laterLeftWingFlatter", &CalendarPair::later_left_wing_flatter},
        Field{"laterRightWingFlatter", &CalendarPair::later_right_wing_flatter},
    };
};

template <>
struct Fields<CalendarTestReport> {
    static constexpr auto list = std::tuple{
        Field{"scanned", &CalendarTestReport::scanned},
        Field{"pairs", &CalendarTestReport::pairs},
        Field{"verdict", &CalendarTestReport::verdict},
    };
};

template <>
struct Fields<SimplexSearch> {
    static constexpr auto list = std::tuple{
        Field{"initialStep", &SimplexSearch::initial_step},
        Field{"xTolerance", &SimplexSearch::x_tolerance},
        Field{"fTolerance", &SimplexSearch::f_tolerance},
        Field{"maxEvaluations", &SimplexSearch::max_evaluations},
    };
};

template <>
struct Fields<SviFitSettings> {
    static constexpr auto list = std::tuple{
        Field{"maxAbsRho", &SviFitSettings::max_abs_rho},
        Field{"maxWingSlope", &SviFitSettings::max_wing_slope},
        Field{"minSigma", &SviFitSettings::min_sigma},
        Field{"minA", &SviFitSettings::min_a},
        Field{"maxAOverLargestTotalVariance", &SviFitSettings::max_a_over_largest_total_variance},
        Field{"minQuotes", &SviFitSettings::min_quotes},
        Field{"startM", &SviFitSettings::start_m},
        Field{"startSigma", &SviFitSettings::start_sigma},
        Field{"search", &SviFitSettings::search},
    };
};

template <>
struct Fields<SviFitLimits> {
    static constexpr auto list = std::tuple{
        Field{"rho", &SviFitLimits::rho},
        Field{"leftWing", &SviFitLimits::left_wing},
        Field{"rightWing", &SviFitLimits::right_wing},
        Field{"sigma", &SviFitLimits::sigma},
        Field{"aFloor", &SviFitLimits::a_floor},
        Field{"aCeiling", &SviFitLimits::a_ceiling},
        Field{"flat", &SviFitLimits::flat},
    };
};

template <>
struct Fields<SviFitReport> {
    static constexpr auto list = std::tuple{
        Field{"maxError", &SviFitReport::max_error},
        Field{"rmsError", &SviFitReport::rms_error},
        Field{"objective", &SviFitReport::objective},
        Field{"onLimit", &SviFitReport::on_limit},
        Field{"evaluations", &SviFitReport::evaluations},
        Field{"starts", &SviFitReport::starts},
    };
};

template <>
struct Fields<SviFit> {
    static constexpr auto list = std::tuple{
        Field{"slice", &SviFit::slice},
        Field{"report", &SviFit::report},
    };
};

/// What `sviSlice` and `sviSurface` return: at each `k`, the total variance, its
/// slope and curvature, the volatility, `g` and the density, one array each.
struct SmileColumns {
    std::vector<double> total_variance;
    std::vector<double> slope;
    std::vector<double> curvature;
    std::vector<double> vol;
    std::vector<double> g;
    std::vector<double> density;
};

template <>
struct Fields<SmileColumns> {
    static constexpr auto list = std::tuple{
        Field{"totalVariance", &SmileColumns::total_variance},
        Field{"slope", &SmileColumns::slope},
        Field{"curvature", &SmileColumns::curvature},
        Field{"vol", &SmileColumns::vol},
        Field{"g", &SmileColumns::g},
        Field{"density", &SmileColumns::density},
    };
};

/// Whether a field may be left out, and the library's default used for it.
enum class Presence { Required, Optional };

[[nodiscard]] bool is_absent(const val& value) { return value.isUndefined() || value.isNull(); }

/// The object `arguments[name]`, which must be an object unless it is optional
/// and absent.
void require_object(const val& object, const std::string& path, Presence presence)
{
    if (is_absent(object) && presence == Presence::Optional) {
        return;
    }
    if (object.typeOf().as<std::string>() != "object" || object.isNull()) {
        throw ArgumentError(path + " must be an object");
    }
}

/// An array argument of numbers, as `read_numbers` reads one.
void read_value(const val& value, const std::string& path, std::vector<double>& out)
{
    out = read_numbers(value, path);
}

template <class S, class List>
void read_fields(const val& object, const std::string& path, Presence presence, S& out, const List& fields);

/// One field's value into `out`: a value type with a table of its own is read
/// field by field, each held to `presence` as the enclosing type's are — so that
/// settings stay partial inside settings, from the enclosing type's defaults,
/// and a surface's slices are each read whole — and so is each element of an
/// array of them; anything else is one `read_value`.
template <class M>
void read_member(const val& value, const std::string& path, Presence presence, M& out)
{
    if constexpr (Described<M>) {
        require_object(value, path, Presence::Required);
        read_fields(value, path, presence, out, Fields<M>::list);
    } else if constexpr (is_array_of_described<M>) {
        if (!val::global("Array").call<bool>("isArray", value)) {
            throw ArgumentError(path + " must be an array");
        }
        const auto length = value["length"].as<std::size_t>();
        out.assign(length, typename M::value_type{});
        for (std::size_t i = 0; i < length; ++i) {
            read_member(value[i], path + "[" + std::to_string(i) + "]", presence, out[i]);
        }
    } else {
        read_value(value, path, out);
    }
}

/// `fields` of `out` read from `object`. A field left out keeps the value `out`
/// already has when `presence` allows it, and is refused when it does not.
template <class S, class List>
void read_fields(const val& object, const std::string& path, Presence presence, S& out, const List& fields)
{
    std::apply(
        [&](const auto&... field) {
            (
                [&] {
                    const val value = object[field.name];
                    const std::string field_path = path + "." + field.name;
                    if (is_absent(value)) {
                        if (presence == Presence::Required) {
                            throw ArgumentError(field_path + " is required");
                        }
                        return;
                    }
                    read_member(value, field_path, presence, out.*(field.member));
                }(),
                ...);
        },
        fields);
}

/// `S` read from `object`, starting from `S{}`: the library's defaults, which a
/// field left out keeps when `presence` allows it. `fields` is the type's whole
/// table unless a caller reads only some of it.
template <class S, class List = decltype(Fields<S>::list)>
[[nodiscard]] S read(const val& object,
                     const std::string& path,
                     Presence presence,
                     const List& fields = Fields<S>::list)
{
    require_object(object, path, presence);
    S out{};
    if (!is_absent(object)) {
        read_fields(object, path, presence, out, fields);
    }
    return out;
}

template <class S>
[[nodiscard]] val write(const S& in);

/// An array of numbers in a result, as `Float64Array`, as every other.
[[nodiscard]] val to_js(const std::vector<double>& values) { return float64_array(values); }

/// A value type with a table of its own, inside another, as an object of its own.
template <Described S>
[[nodiscard]] val to_js(const S& value)
{
    return write(value);
}

/// An array of them, as an array of objects.
template <Described S>
[[nodiscard]] val to_js(const std::vector<S>& values)
{
    val out = val::array();
    for (const S& value : values) {
        out.call<void>("push", write(value));
    }
    return out;
}

/// `in` as a new JavaScript object.
template <class S>
[[nodiscard]] val write(const S& in)
{
    val out = val::object();
    std::apply([&](const auto&... field) { (out.set(field.name, to_js(in.*(field.member))), ...); },
               Fields<S>::list);
    return out;
}

/// The columns as `priceAndGreeks`'s object, with a `Float64Array` in place of
/// each number: the same names, against the same pairing.
[[nodiscard]] val write(const PriceAndGreeksColumns& columns)
{
    val out = val::object();
    for (std::size_t f = 0; f < greek_names.size(); ++f) {
        out.set(greek_names[f], float64_array(columns.*(price_and_greeks_columns[f].first)));
    }
    return out;
}

// --- Contracts --------------------------------------------------------------

/// An option object: the three fields every vanilla has, and the exercise style
/// it asks for — `'european'` when it does not say.
struct OptionArgument {
    EuropeanVanilla fields;
    Exercise exercise{Exercise::European};
};

/// The exercise style `object.exercise` names, European when it names none.
[[nodiscard]] Exercise exercise_of(const val& object, const std::string& path)
{
    Exercise out = Exercise::European;
    const val exercise = object["exercise"];
    if (!is_absent(exercise)) {
        read_value(exercise, path + ".exercise", out);
    }
    return out;
}

[[nodiscard]] OptionArgument option_argument(const val& option)
{
    return OptionArgument{read<EuropeanVanilla>(option, "option", Presence::Required),
                          exercise_of(option, "option")};
}

/// Refuses an object that says it is American rather than reading it as
/// European, for the reason the library refuses one at compile time: the two
/// are different contracts, and pricing one as the other gives a number for the
/// wrong thing.
void require_european(Exercise exercise, const std::string& path)
{
    if (exercise != Exercise::European) {
        throw ArgumentError("this function prices a European vanilla only; " + path
                            + ".exercise is 'american', which only the finite-difference grid prices");
    }
}

/// A European vanilla.
[[nodiscard]] EuropeanVanilla european(const val& option)
{
    const OptionArgument argument = option_argument(option);
    require_european(argument.exercise, "option");
    return argument.fields;
}

/// `price(contract)` called with the option as the contract its `exercise`
/// field names: the grid's entry points, which take either.
template <class Price>
[[nodiscard]] val with_contract(const val& option, Price&& price)
{
    const OptionArgument argument = option_argument(option);
    if (argument.exercise == Exercise::American) {
        return price(with_exercise<Exercise::American>(argument.fields));
    }
    return price(argument.fields);
}

[[nodiscard]] BlackScholesMarket market(const val& object)
{
    return read<BlackScholesMarket>(object, "market", Presence::Required);
}

[[nodiscard]] QuotedMarket quoted_market(const val& object)
{
    return read<QuotedMarket>(object, "market", Presence::Required);
}

/// A count from JavaScript plus one, refused where the sum does not fit.
[[nodiscard]] std::size_t plus_one(std::size_t count, const std::string& path)
{
    if (count == std::numeric_limits<std::size_t>::max()) {
        throw std::invalid_argument(path + " is too large");
    }
    return count + 1;
}

// --- The tutorial's PricingBackend ------------------------------------------

/// `n` draws from the shared generator: uniforms or normals.
template <auto Draw>
[[nodiscard]] val draws(const val& seed, const val& n)
{
    return guarded([&] {
        std::uint32_t seed_value{};
        std::size_t count{};
        read_value(seed, "seed", seed_value);
        read_value(n, "n", count);
        Xoshiro128SS rng(seed_value);
        std::vector<double> out(count);
        for (double& value : out) {
            value = (rng.*Draw)();
        }
        return float64_array(out);
    });
}

/// The grid a path spec describes, and the number of values on it.
struct PathSpec {
    PathGrid grid;
    std::size_t values{};
};

[[nodiscard]] PathSpec path_spec(const val& spec)
{
    PathSpec out{read<PathGrid>(spec, "spec", Presence::Required), 0};
    std::size_t steps{};
    read_value(spec["steps"], "spec.steps", steps);
    out.values = plus_one(steps, "spec.steps");
    return out;
}

[[nodiscard]] val brownian(const val& spec)
{
    return guarded([&] {
        const PathSpec path = path_spec(spec);
        require_valid(path.grid, path.values);
        std::vector<double> out(path.values);
        brownian_path(path.grid, out);
        return float64_array(out);
    });
}

[[nodiscard]] val gbm(const val& spec)
{
    return guarded([&] {
        const PathSpec path = path_spec(spec);
        const GbmDynamics dynamics = read<GbmDynamics>(spec, "spec", Presence::Required);
        Scheme scheme{};
        read_value(spec["scheme"], "spec.scheme", scheme);
        require_valid(path.grid, dynamics, path.values);
        std::vector<double> out(path.values);
        gbm_path(path.grid, dynamics, scheme, out);
        return float64_array(out);
    });
}

[[nodiscard]] val closed_form(const val& option, const val& market_object)
{
    return guarded([&] { return write(price_and_greeks(european(option), market(market_object))); });
}

/// `{lower, upper}`: the price's range as the volatility runs from zero to
/// infinity.
[[nodiscard]] val bounds_of(const EuropeanVanilla& option, const QuotedMarket& quoted)
{
    val out = val::object();
    out.set("lower", lowest_price(option, quoted));
    out.set("upper", highest_price(option, quoted));
    return out;
}

[[nodiscard]] val bounds(const val& option, const val& market_object)
{
    return guarded([&] { return bounds_of(european(option), quoted_market(market_object)); });
}

/// What both implied-volatility solvers are asked: a contract, its market less
/// the volatility, and the price to invert.
struct ImpliedQuestion {
    EuropeanVanilla contract;
    QuotedMarket quoted;
    double target{};
};

[[nodiscard]] ImpliedQuestion implied_question(const val& option, const val& market_object, const val& price)
{
    ImpliedQuestion out{european(option), quoted_market(market_object), 0.0};
    read_value(price, "price", out.target);
    return out;
}

[[nodiscard]] val implied(const val& option, const val& market_object, const val& price, const val& settings)
{
    return guarded([&] {
        const auto [contract, quoted, target] = implied_question(option, market_object, price);
        const auto solve = read<SafeguardedSettings>(settings, "settings", Presence::Optional);

        const SafeguardedResult result = implied_vol_safeguarded(contract, quoted, target, solve);
        val out = write(result);
        out.set("bounds", bounds_of(contract, quoted));
        if (solve.record_steps) {
            val trace = val::array();
            for (const SafeguardedStep& step : result.steps) {
                trace.call<void>("push", write(step));
            }
            out.set("trace", trace);
        }
        return out;
    });
}

// --- Beyond the interface: Monte Carlo, the grid, bump Greeks ---------------

[[nodiscard]] val monte(const val& option, const val& market_object, const val& settings)
{
    return guarded([&] {
        return write(monte_carlo(european(option), market(market_object),
                                 read<MonteCarloSettings>(settings, "settings", Presence::Optional)));
    });
}

[[nodiscard]] val grid(const val& option, const val& market_object, const val& settings)
{
    return guarded([&] {
        const BlackScholesMarket state = market(market_object);
        const auto pde = read<PdeSettings>(settings, "settings", Presence::Optional);
        return with_contract(option, [&](const auto& contract) {
            return write(crank_nicolson(contract, state, pde));
        });
    });
}

/// The library's `PdeSurface`, for a heatmap: the grid's solution at every node
/// of the levels `sampling` keeps, with `values` level-major as it is there —
/// the value at level `l`, node `i` is `values[l * nodes + i]`.
[[nodiscard]] val surface(const val& option, const val& market_object, const val& settings, const val& sampling)
{
    return guarded([&] {
        const BlackScholesMarket state = market(market_object);
        const auto pde = read<PdeSettings>(settings, "settings", Presence::Optional);
        const auto kept = read<SurfaceSampling>(sampling, "sampling", Presence::Optional);
        return with_contract(option, [&](const auto& contract) {
            const PdeSurface surface = crank_nicolson_surface(contract, state, pde, kept);
            val out = val::object();
            out.set("logSpots", float64_array(surface.log_spots));
            out.set("timesToExpiry", float64_array(surface.times_to_expiry));
            out.set("values", float64_array(surface.values));
            out.set("nodes", to_js(surface.log_spots.size()));
            out.set("levels", to_js(surface.times_to_expiry.size()));
            out.set("result", write(surface.result));
            return out;
        });
    });
}

/// Bump-and-revalue Greeks over the pricer `pricer.method` names: the closed
/// form (the default), the grid, or the Monte Carlo, each with its settings.
/// The grid takes an American option; the other two do not.
[[nodiscard]] val bumped(const val& option, const val& market_object, const val& sizes_object, const val& pricer)
{
    return guarded([&] {
        const BlackScholesMarket state = market(market_object);
        const auto sizes = read<BumpSizes>(sizes_object, "sizes", Presence::Optional);
        require_object(pricer, "pricer", Presence::Optional);

        Pricer method = Pricer::ClosedForm;
        const val settings = is_absent(pricer) ? val::undefined() : pricer["settings"];
        if (!is_absent(pricer) && !is_absent(pricer["method"])) {
            read_value(pricer["method"], "pricer.method", method);
        }

        switch (method) {
            case Pricer::ClosedForm:
                return write(bump_greeks(european(option), state, sizes));
            case Pricer::CrankNicolson: {
                const auto pde = read<PdeSettings>(settings, "pricer.settings", Presence::Optional);
                return with_contract(option, [&]<Exercise E>(const Vanilla<E>& contract) {
                    // Bumped as the European contract it shares every field with,
                    // and priced as the one it is.
                    const auto price_on_grid = [&](const EuropeanVanilla& point, const BlackScholesMarket& at) {
                        return crank_nicolson(with_exercise<E>(point), at, pde).price;
                    };
                    return write(bump_greeks(with_exercise<Exercise::European>(contract), state, sizes, price_on_grid));
                });
            }
            case Pricer::MonteCarlo: {
                const auto mc = read<MonteCarloSettings>(settings, "pricer.settings", Presence::Optional);
                // The same seed at every bumped point: common random numbers,
                // without which the difference of two prices is mostly the
                // difference of two samples.
                const auto price_by_paths = [&](const EuropeanVanilla& point, const BlackScholesMarket& at) {
                    return monte_carlo(point, at, mc).price;
                };
                return write(bump_greeks(european(option), state, sizes, price_by_paths));
            }
        }
        throw std::logic_error("a pricer with no case");
    });
}

// --- Beyond the interface: what the demos draw from ----------------------------

/// The payoff at each spot. The option is read for its strike and direction
/// only, and the library is called with a European vanilla of those and an
/// expiry of zero: the payoff depends on neither the expiry nor the exercise
/// style.
[[nodiscard]] val payoffs(const val& option, const val& spots)
{
    return guarded([&] {
        const auto contract = read<EuropeanVanilla>(option, "option", Presence::Required, payoff_fields);
        return float64_array(payoff(contract, read_numbers(spots, "spots")));
    });
}

/// `N(x)` or the density at `x`. A NaN is a number, and gives a NaN, as the
/// library's function does.
template <auto Function>
[[nodiscard]] val normal(const val& x)
{
    return guarded([&] {
        double value{};
        read_value(x, "x", value);
        return val(Function(value));
    });
}

/// A sample of paths, path-major, stepped from the normals given: `steps + 1`
/// values for each run of `steps` of them.
[[nodiscard]] val gbm_sample(const val& spec, const val& normals)
{
    return guarded([&] {
        require_object(spec, "spec", Presence::Required);
        // A seed here would be a field nothing reads: the normals are the
        // sample's randomness, and a caller who set one would expect it to
        // matter.
        if (!is_absent(spec["seed"])) {
            throw ArgumentError(
                "spec.seed is not read: gbmPaths steps the normals it is given and draws none; "
                "draw them with normals(seed, paths * steps)");
        }
        const auto grid = read<StepGrid>(spec, "spec", Presence::Required);
        const auto dynamics = read<GbmDynamics>(spec, "spec", Presence::Required);
        Scheme scheme{};
        read_value(spec["scheme"], "spec.scheme", scheme);
        return float64_array(gbm_paths(grid, dynamics, scheme, read_numbers(normals, "normals")));
    });
}

/// The closed form at each (spot, time to expiry) pair, as one array per output.
[[nodiscard]] val closed_form_at(const val& sweep_object, const val& spots, const val& times_to_expiry)
{
    return guarded([&] {
        const auto sweep = read<ClosedFormSweep>(sweep_object, "sweep", Presence::Required);
        require_european(exercise_of(sweep_object, "sweep"), "sweep");
        return write(price_and_greeks(sweep, read_numbers(spots, "spots"),
                                      read_numbers(times_to_expiry, "timesToExpiry")));
    });
}

/// The library's default solver: Newton from Manaster and Koehler's point, with
/// Brent behind it. A price it cannot invert is refused, as `require_valid`
/// says, rather than answered with a status.
[[nodiscard]] val implied_newton_brent(const val& option,
                                       const val& market_object,
                                       const val& price,
                                       const val& settings)
{
    return guarded([&] {
        const auto [contract, quoted, target] = implied_question(option, market_object, price);
        return write(implied_vol(contract, quoted, target,
                                 read<ImpliedVolSettings>(settings, "settings", Presence::Optional)));
    });
}

// --- Beyond the interface: the volatility surface -----------------------------

/// The forward of the market at an expiry. A `vol` on the market is not read,
/// as the other functions that take the market without its volatility do not
/// read one: the forward does not depend on it.
[[nodiscard]] val forward_at(const val& market_object, const val& expiry_years)
{
    return guarded([&] {
        double expiry{};
        read_value(expiry_years, "expiryYears", expiry);
        return val(forward(quoted_market(market_object), expiry));
    });
}

/// `k = ln(K/F)` at each strike, for one forward.
[[nodiscard]] val log_strikes_over_forward(const val& strikes, const val& forward_value)
{
    return guarded([&] {
        double f{};
        read_value(forward_value, "forward", f);
        std::vector<double> out = read_numbers(strikes, "strikes");
        for (double& strike : out) {
            strike = log_strike_over_forward(strike, f);
        }
        return float64_array(out);
    });
}

[[nodiscard]] SviSlice slice_of(const val& object)
{
    return read<SviSlice>(object, "slice", Presence::Required);
}

[[nodiscard]] SviSurface surface_of(const val& object)
{
    return read<SviSurface>(object, "surface", Presence::Required);
}

/// What the library's three one-point functions of a smile return at one `k`:
/// `total_variance`, `vol` and `butterfly`.
struct SmilePoint {
    TotalVariance w;
    double vol{};
    Butterfly butterfly;
};

/// `point(k)` at each of `ks`, as six arrays. A `k` the library refuses refuses
/// the call, with the library's reason.
template <class Point>
[[nodiscard]] SmileColumns smile_columns(const std::vector<double>& ks, const Point& point)
{
    SmileColumns out;
    for (const double k : ks) {
        const SmilePoint at = point(k);
        out.total_variance.push_back(at.w.value);
        out.slope.push_back(at.w.slope);
        out.curvature.push_back(at.w.curvature);
        out.vol.push_back(at.vol);
        out.g.push_back(at.butterfly.g);
        out.density.push_back(at.butterfly.density);
    }
    return out;
}

/// A slice's six numbers at each of `ks`. The slice is validated first, as the
/// library validates it in every function that takes one, so that a slice it
/// refuses is refused whether or not there is a `k`.
[[nodiscard]] val svi_slice(const val& slice_object, const val& ks)
{
    return guarded([&] {
        const SviSlice slice = slice_of(slice_object);
        require_valid(slice);
        return write(smile_columns(read_numbers(ks, "ks"), [&](double k) {
            return SmilePoint{total_variance(slice, k), vol(slice, k), butterfly(slice, k)};
        }));
    });
}

[[nodiscard]] val svi_butterfly_test(const val& slice_object, const val& settings)
{
    return guarded([&] {
        return write(butterfly_test(slice_of(slice_object),
                                    read<ScanSettings>(settings, "settings", Presence::Optional)));
    });
}

/// One expiry's quotes, as `k` and the volatility there, fitted to a slice.
[[nodiscard]] val svi_fit(const val& ks_value, const val& vols_value, const val& expiry_years, const val& settings)
{
    return guarded([&] {
        const std::vector<double> ks = read_numbers(ks_value, "ks");
        const std::vector<double> vols = read_numbers(vols_value, "vols");
        if (ks.size() != vols.size()) {
            throw std::invalid_argument("sviFit: one vol for each k: " + std::to_string(ks.size()) + " ks and "
                                        + std::to_string(vols.size()) + " vols");
        }
        double expiry{};
        read_value(expiry_years, "expiryYears", expiry);
        std::vector<SviQuote> quotes;
        quotes.reserve(ks.size());
        for (std::size_t i = 0; i < ks.size(); ++i) {
            quotes.push_back(SviQuote{ks[i], vols[i]});
        }
        return write(fit_svi_slice(quotes, expiry, read<SviFitSettings>(settings, "settings", Presence::Optional)));
    });
}

/// A surface's six numbers at each of `ks`, at one expiry. The surface is
/// validated first, as for a slice.
[[nodiscard]] val svi_surface(const val& surface_object, const val& ks, const val& expiry_years)
{
    return guarded([&] {
        const SviSurface surface = surface_of(surface_object);
        require_valid(surface);
        double expiry{};
        read_value(expiry_years, "expiryYears", expiry);
        return write(smile_columns(read_numbers(ks, "ks"), [&](double k) {
            return SmilePoint{total_variance(surface, k, expiry), vol(surface, k, expiry),
                              butterfly(surface, k, expiry)};
        }));
    });
}

[[nodiscard]] val svi_surface_butterfly_test(const val& surface_object, const val& expiry_years, const val& settings)
{
    return guarded([&] {
        const SviSurface surface = surface_of(surface_object);
        double expiry{};
        read_value(expiry_years, "expiryYears", expiry);
        return write(butterfly_test(surface, expiry, read<ScanSettings>(settings, "settings", Presence::Optional)));
    });
}

[[nodiscard]] val svi_calendar_test(const val& surface_object, const val& settings)
{
    return guarded([&] {
        return write(calendar_test(surface_of(surface_object),
                                   read<ScanSettings>(settings, "settings", Presence::Optional)));
    });
}

/// A European vanilla priced from a surface. As for `forward`, a `vol` on the
/// market is not read: the volatility is the surface's.
[[nodiscard]] val price_from_surface(const val& option, const val& market_object, const val& surface_object)
{
    return guarded([&] {
        return val(price(european(option), quoted_market(market_object), surface_of(surface_object)));
    });
}

/// The library's default settings for every entry point that takes them, so
/// that a caller can show them without writing them down a second time.
[[nodiscard]] val defaults()
{
    return guarded([] {
        val out = val::object();
        out.set("impliedVol", write(SafeguardedSettings{}));
        out.set("impliedVolNewtonBrent", write(ImpliedVolSettings{}));
        out.set("monteCarlo", write(MonteCarloSettings{}));
        out.set("crankNicolson", write(PdeSettings{}));
        out.set("surfaceSampling", write(SurfaceSampling{}));
        out.set("bumpSizes", write(BumpSizes{}));
        out.set("sviFit", write(SviFitSettings{}));
        out.set("sviScan", write(ScanSettings{}));
        return out;
    });
}

// Trailing arguments may be left out, as the TypeScript's optional parameters
// may. embind chooses among functions of one name by the number of arguments,
// so a function whose last arguments are optional is registered once for each
// count, each form calling it with `undefined` in the places left out.

template <class... Args>
[[nodiscard]] consteval std::size_t arity(val (*)(Args...))
{
    return sizeof...(Args);
}

template <std::size_t>
using Argument = const val&;

/// `Fn` taking its first `sizeof...(I)` arguments, the rest `undefined`.
template <auto Fn, class Given>
struct Leading;

template <auto Fn, std::size_t... I>
struct Leading<Fn, std::index_sequence<I...>> {
    [[nodiscard]] static val call(Argument<I>... given)
    {
        return [&]<std::size_t... Rest>(std::index_sequence<Rest...>) {
            return Fn(given..., (static_cast<void>(Rest), val::undefined())...);
        }(std::make_index_sequence<arity(Fn) - sizeof...(I)>{});
    }
};

}  // namespace

/// `Fn` as `raw_<name>`, the error-returning form, which `errors.post.js`
/// replaces with `<name>`, the error-throwing one: callable with `Required`
/// arguments or any number more, up to all of them.
template <auto Fn, std::size_t Required = arity(Fn)>
void bind(const char* name)
{
    static_assert(Required <= arity(Fn));
    const std::string raw = std::string("raw_") + name;
    [&]<std::size_t... Extra>(std::index_sequence<Extra...>) {
        (emscripten::function(raw.c_str(), &Leading<Fn, std::make_index_sequence<Required + Extra>>::call), ...);
    }(std::make_index_sequence<arity(Fn) - Required + 1>{});
}

EMSCRIPTEN_BINDINGS(touchstone)
{
    emscripten::constant("version", std::string(TOUCHSTONE_VERSION));

    bind<&draws<&Xoshiro128SS::next_uniform>>("uniforms");
    bind<&draws<&Xoshiro128SS::next_normal>>("normals");
    bind<&brownian>("brownianPath");
    bind<&gbm>("gbmPath");
    bind<&closed_form>("priceAndGreeks");
    bind<&bounds>("noArbitrageBounds");
    bind<&implied, 3>("impliedVol");

    bind<&monte, 2>("monteCarlo");
    bind<&grid, 2>("crankNicolson");
    bind<&surface, 2>("crankNicolsonSurface");
    bind<&bumped, 2>("bumpGreeks");

    bind<&payoffs>("payoff");
    bind<&normal<&norm_cdf>>("normCdf");
    bind<&normal<&norm_pdf>>("normPdf");
    bind<&gbm_sample>("gbmPaths");
    bind<&closed_form_at>("priceAndGreeksAt");
    bind<&implied_newton_brent, 3>("impliedVolNewtonBrent");

    bind<&forward_at>("forward");
    bind<&log_strikes_over_forward>("logStrikeOverForward");
    bind<&svi_slice>("sviSlice");
    bind<&svi_butterfly_test, 1>("sviButterflyTest");
    bind<&svi_fit, 3>("sviFit");
    bind<&svi_surface>("sviSurface");
    bind<&svi_surface_butterfly_test, 2>("sviSurfaceButterflyTest");
    bind<&svi_calendar_test, 1>("sviCalendarTest");
    bind<&price_from_surface>("priceFromSurface");

    bind<&defaults>("defaults");
}
