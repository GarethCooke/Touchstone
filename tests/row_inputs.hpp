// A row's inputs, as both golden files write them: the contract, the market,
// and the expiry in days the expiry in years was computed from, with the day count
// that turns one into the other.

#pragma once

#include <touchstone/black_scholes.hpp>
#include <touchstone/contract.hpp>

namespace touchstone::testing {

/// The golden files' day count, Actual/365 Fixed: a row's `expiry_years` is
/// exactly its `expiry_days` over this.
inline constexpr double days_per_year = 365.0;

template <Exercise E>
struct RowInputs {
    Vanilla<E> option{};
    BlackScholesMarket market{};
    int expiry_days{};
};

}  // namespace touchstone::testing
