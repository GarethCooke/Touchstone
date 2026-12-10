// European vanilla options under Black-Scholes-Merton: closed form and analytic Greeks.
//
// Scope is European vanillas, one underlying, constant rate and volatility,
// dividend yield — and the formulas are the ones written
// out in `golden/SCHEMA.md`, which is also the contract this file is tested
// against. Every output is a raw partial derivative in the units that document
// states: vega per 1.00 of vol, theta per year, rho per 1.00 of rate. Scaling
// for display happens at the point of display, once, visibly.

#pragma once

#include <touchstone/contract.hpp>

#include <array>
#include <compare>
#include <span>
#include <utility>
#include <vector>

namespace touchstone {

/// The market. What is observed, independent of any particular contract.
struct BlackScholesMarket {
    double spot{};            ///< S >= 0.
    double vol{};             ///< sigma >= 0, annualised, as a decimal: 0.30 is 30%.
    double rate{};            ///< r, continuously compounded. May be negative.
    double dividend_yield{};  ///< q, continuous. May be negative.
};

/// The market with the volatility left out, because that is the unknown.
///
/// A separate type rather than a `BlackScholesMarket` with a field to ignore:
/// an ignored field is a trap, and this one would be the trap of quoting a
/// volatility to a function whose job is to tell you what it is.
struct QuotedMarket {
    double spot{};
    double rate{};
    double dividend_yield{};

    /// The market, quoted: everything but its volatility.
    [[nodiscard]] static QuotedMarket of(const BlackScholesMarket& market) noexcept
    {
        return QuotedMarket{market.spot, market.rate, market.dividend_yield};
    }

    [[nodiscard]] BlackScholesMarket at(double vol) const noexcept
    {
        return BlackScholesMarket{spot, vol, rate, dividend_yield};
    }
};

/// All seven values from one evaluation of the closed form.
struct PriceAndGreeks {
    double price{};         ///< V.
    double delta{};         ///< dV/dS, per 1.00 of spot.
    double gamma{};         ///< d2V/dS2, per 1.00 of spot squared.
    double vega{};          ///< dV/dsigma, per 1.00 of vol.
    double theta{};         ///< dV/dt, per year. Negative for a long position that decays.
    double rho{};           ///< dV/dr, per 1.00 of rate.
    double dividend_rho{};  ///< dV/dq, per 1.00 of dividend yield.
};

/// Throws `std::invalid_argument` if the inputs are outside the domain this
/// header prices on. That domain is two things at once:
///
///   - Financial: every field finite, and K, T, S, sigma non-negative. r and q
///     may take any finite value, negative rates included — a negative rate is
///     a market state, not a corner, and the golden grid contains one.
///   - Representable: the discount factors, the discounted spot and strike, and
///     the moneyness S/K must all fit in a double. They stop fitting at |r|T
///     above 709, or at a spot or strike within a few orders of the largest
///     double — far outside anything this library is for, but reachable, and
///     silent if unchecked, because a NaN compares false against every
///     tolerance a caller might test it against.
///
/// Accepting an input is therefore a promise, and it is the promise that
/// matters rather than a tidier-sounding one: **no output will ever be NaN**,
/// and price, delta, vega, rho and dividend_rho will be finite. gamma and theta
/// may be infinite — gamma at the strike, where its limit genuinely is, and
/// either of them where the true value exceeds what a double can hold. An
/// infinity is a saturated number that compares correctly against a tolerance;
/// a NaN compares false against every test a caller could write, which is why
/// only one of the two is ruled out. `tests/test_limits.cpp` holds this to a
/// sweep of the domain including its boundary.
///
/// The representability half is a promise about *these expressions*, not about
/// the mathematics: floating-point multiplication does not associate, so a
/// product grouped one way overflows where the same product grouped another way
/// does not. Every quantity checked here is therefore formed by the function in
/// `touchstone/detail/scales.hpp` that the formulas themselves call, and adding a
/// product to the formulas without adding it there is the way this promise gets
/// broken. It has been broken once already, and `tests/test_associations.cpp`
/// records how.
///
/// Every entry point below calls this first. A caller that wants to know
/// without catching can call it directly.
void require_valid(const EuropeanVanilla& option, const BlackScholesMarket& market);

/// Price and all six Greeks from a single evaluation. Prefer this to the
/// individual accessors when more than one value is wanted: the shared work —
/// two exponentials, two normal CDFs, one density — is done once.
[[nodiscard]] PriceAndGreeks price_and_greeks(const EuropeanVanilla& option,
                                              const BlackScholesMarket& market);

[[nodiscard]] double price(const EuropeanVanilla& option, const BlackScholesMarket& market);
[[nodiscard]] double delta(const EuropeanVanilla& option, const BlackScholesMarket& market);
[[nodiscard]] double gamma(const EuropeanVanilla& option, const BlackScholesMarket& market);
[[nodiscard]] double vega(const EuropeanVanilla& option, const BlackScholesMarket& market);
[[nodiscard]] double theta(const EuropeanVanilla& option, const BlackScholesMarket& market);
[[nodiscard]] double rho(const EuropeanVanilla& option, const BlackScholesMarket& market);
[[nodiscard]] double dividend_rho(const EuropeanVanilla& option, const BlackScholesMarket& market);

// --- The evaluation behind the free functions --------------------------------
//
// Every free function above is one of these, built, read once and discarded. A
// caller that wants several outputs from one input, or one input at many
// volatilities, builds them itself and pays for the validation and the
// arithmetic once.

class ClosedForm;

/// Everything in the closed form that does not depend on the volatility: the
/// discount factors, the discounted spot and strike, the forward log-moneyness
/// and `√T`, validated and computed once.
///
/// This is the half an implied-volatility search holds fixed while it varies
/// the other: built once per solve, it makes each step of the search the
/// volatility's half of the arithmetic and nothing more.
class ClosedFormQuote {
public:
    /// Throws `std::invalid_argument` for the part of `require_valid`'s domain
    /// that does not involve the volatility.
    ClosedFormQuote(const EuropeanVanilla& option, const QuotedMarket& market);

    /// Throws `std::invalid_argument` for the volatility's half of the domain:
    /// a volatility that is negative, not finite, or large enough that `½σ²T`
    /// or `σ√T` overflows.
    void require_valid(double vol) const;

    /// The closed form at one volatility, which `require_valid` checks first.
    [[nodiscard]] ClosedForm at(double vol) const;

    [[nodiscard]] OptionType type() const noexcept { return type_; }

    /// `e^{-rT}`.
    [[nodiscard]] double discount_factor() const noexcept { return strike_discount_; }

    /// `S e^{-qT}`.
    [[nodiscard]] double discounted_spot() const noexcept { return discounted_spot_; }

    /// `K e^{-rT}`.
    [[nodiscard]] double discounted_strike() const noexcept { return discounted_strike_; }

    /// `ln(S/K) + (r - q)T`: positive when the forward is above the strike. Zero
    /// when the spot and the strike are both zero, where the ratio has no value
    /// and every output is zero by inspection.
    ///
    /// This is `ln(F/K)`. `log_strike_over_forward` in `svi.hpp` is `ln(K/F)`, the
    /// coordinate a volatility smile is drawn against: the same quantity with the
    /// opposite sign.
    [[nodiscard]] double forward_log_moneyness() const noexcept { return log_moneyness_; }

    /// `√T`.
    [[nodiscard]] double sqrt_expiry() const noexcept { return sqrt_expiry_; }

private:
    friend class ClosedForm;

    OptionType type_{};
    double sign_{};             ///< w: +1 for a call, -1 for a put.
    double spot_{};
    double rate_{};
    double dividend_yield_{};
    double expiry_{};
    double sqrt_expiry_{};
    double strike_discount_{};  ///< e^{-rT}.
    double spot_discount_{};    ///< e^{-qT}.
    double discounted_spot_{};
    double discounted_strike_{};
    double log_moneyness_{};
    bool nothing_against_nothing_{};  ///< S == 0 and K == 0.
};

/// The closed form at one point: validated once, computed once, and read by
/// as many of the seven outputs as the caller wants.
class ClosedForm {
public:
    /// Throws `std::invalid_argument` exactly where `require_valid` does.
    ClosedForm(const EuropeanVanilla& option, const BlackScholesMarket& market);

    [[nodiscard]] double price() const noexcept;
    [[nodiscard]] double delta() const noexcept;
    [[nodiscard]] double gamma() const noexcept;
    [[nodiscard]] double vega() const noexcept;
    [[nodiscard]] double theta() const noexcept;
    [[nodiscard]] double rho() const noexcept;
    [[nodiscard]] double dividend_rho() const noexcept;

    /// All seven.
    [[nodiscard]] PriceAndGreeks price_and_greeks() const noexcept;

    /// The volatility-free half it was built on.
    [[nodiscard]] const ClosedFormQuote& quote() const noexcept { return quote_; }

private:
    friend class ClosedFormQuote;

    ClosedForm(const ClosedFormQuote& quote, double vol);

    ClosedFormQuote quote_;

    // The volatility's half. Two of the seven outputs are unbounded somewhere on
    // the closed domain, and both singularities live here rather than in the
    // formulas that read them: `gamma_` divides by S and by the total
    // volatility, and `decay_` — theta's diffusion term — divides by sqrt(T).
    // Keeping the limits in the constructor means the seven accessors are the
    // formulas of `golden/SCHEMA.md` verbatim, with no branch in sight.
    double n1_{};     ///< N(w d1).
    double n2_{};     ///< N(w d2).
    double gamma_{};  ///< d2V/dS2. Type-independent.
    double vega_{};   ///< dV/dsigma. Type-independent.
    double decay_{};  ///< -S e^{-qT} phi(d1) sigma / (2 sqrt(T)). Type-independent.
};

// --- The closed form at many points ------------------------------------------
//
// A chart's curve, or a delta at every rebalance date of every path of a hedge,
// is the closed form at many (spot, time to expiry) points with the contract's
// strike and direction and the market's volatility, rate and dividend yield held
// fixed. Each point is the `ClosedForm` above, built and read once.

/// What a sweep of the closed form holds fixed. The spot and the time to expiry
/// are the sweep's coordinates and so are not fields here, for the reason
/// `QuotedMarket` has no volatility: a field the function overrode would be a
/// trap.
struct ClosedFormSweep {
    double strike{};
    OptionType type{OptionType::Call};
    double vol{};
    double rate{};
    double dividend_yield{};

    /// Field by field, in the order above: two sweeps are the same sweep when
    /// they hold the same things fixed.
    auto operator<=>(const ClosedFormSweep&) const = default;
};

/// The seven outputs of `PriceAndGreeks`, one array each, in the points' order.
struct PriceAndGreeksColumns {
    std::vector<double> price;
    std::vector<double> delta;
    std::vector<double> gamma;
    std::vector<double> vega;
    std::vector<double> theta;
    std::vector<double> rho;
    std::vector<double> dividend_rho;
};

/// Each column beside the output of one point it holds: the one place the two
/// structs are paired, read by the sweep that fills the columns and by anything
/// that reads them out by the name of the output.
inline constexpr std::array price_and_greeks_columns{
    std::pair{&PriceAndGreeksColumns::price, &PriceAndGreeks::price},
    std::pair{&PriceAndGreeksColumns::delta, &PriceAndGreeks::delta},
    std::pair{&PriceAndGreeksColumns::gamma, &PriceAndGreeks::gamma},
    std::pair{&PriceAndGreeksColumns::vega, &PriceAndGreeks::vega},
    std::pair{&PriceAndGreeksColumns::theta, &PriceAndGreeks::theta},
    std::pair{&PriceAndGreeksColumns::rho, &PriceAndGreeks::rho},
    std::pair{&PriceAndGreeksColumns::dividend_rho, &PriceAndGreeks::dividend_rho},
};

/// Throws `std::invalid_argument` unless the two spans have the same length and
/// each point — `EuropeanVanilla{strike, times_to_expiry[i], type}` in
/// `BlackScholesMarket{spots[i], vol, rate, dividend_yield}` — is one
/// `require_valid` above accepts. The message is that function's for the first
/// point refused, with the point's index.
void require_valid(const ClosedFormSweep& sweep,
                   std::span<const double> spots,
                   std::span<const double> times_to_expiry);

/// `price_and_greeks` at each point, in order. Every point is validated, as
/// `require_valid` validates them, before any is computed, so a refused point
/// refuses the whole call. No points is an empty result.
[[nodiscard]] PriceAndGreeksColumns price_and_greeks(const ClosedFormSweep& sweep,
                                                     std::span<const double> spots,
                                                     std::span<const double> times_to_expiry);

}  // namespace touchstone
