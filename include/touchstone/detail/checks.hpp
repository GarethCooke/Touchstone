// The two shapes of domain check every entry point in the library makes on a
// scalar input, written once; and the checks on a market's fields that more than
// one family makes, each with the words its refusal uses.
//
// Both shapes are true only for a finite number, so a NaN fails them as it
// should: every comparison with a NaN is false, and `std::isfinite` rules out
// the infinities that would otherwise pass `x >= 0`.

#pragma once

#include <touchstone/detail/scales.hpp>

#include <cmath>
#include <stdexcept>

namespace touchstone::detail {

/// Finite and `>= 0`: a spot, a strike, a volatility, an expiry.
[[nodiscard]] inline bool is_finite_non_negative(double x) noexcept
{
    return std::isfinite(x) && x >= 0.0;
}

/// Finite and `> 0`: a bump size, a tolerance, the top of a search range.
[[nodiscard]] inline bool is_finite_positive(double x) noexcept
{
    return std::isfinite(x) && x > 0.0;
}

// --- A market's fields, and an option's expiry --------------------------------
//
// The closed form and the forward both read a spot, a rate, a dividend yield and
// an expiry, and each field means the same to both. So each field's rule, and
// the words a refusal of it uses, are written here once.

inline void require_valid_spot(double spot)
{
    if (!is_finite_non_negative(spot)) {
        throw std::invalid_argument("touchstone: spot must be finite and non-negative");
    }
}

inline void require_valid_expiry(double expiry_years)
{
    if (!is_finite_non_negative(expiry_years)) {
        throw std::invalid_argument("touchstone: expiry_years must be finite and non-negative");
    }
}

/// r is unconstrained in sign. A negative rate is a market state, not a corner:
/// the golden grid has one.
inline void require_valid_rate(double rate)
{
    if (!std::isfinite(rate)) {
        throw std::invalid_argument("touchstone: rate must be finite");
    }
}

/// q is unconstrained in sign, for the reason r is.
inline void require_valid_dividend_yield(double dividend_yield)
{
    if (!std::isfinite(dividend_yield)) {
        throw std::invalid_argument("touchstone: dividend_yield must be finite");
    }
}

/// `(r − q) T`, as `scales.hpp` forms it, must be finite. Each of the three may
/// be, and their product still overflow.
inline void require_representable_carry(double rate, double dividend_yield, double years)
{
    if (!std::isfinite(carry_time(rate, dividend_yield, years))) {
        throw std::invalid_argument(
            "touchstone: the carry (rate - dividend_yield) times expiry_years overflows a double");
    }
}

}  // namespace touchstone::detail
