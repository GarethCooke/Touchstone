"""Generate the market every volatility-surface page fits: Heston quotes from QuantLib.

The quotes are generated, not observed. A Heston model with fixed parameters prices
out-of-the-money European options over a strike ladder at four expiries, and each price is
turned into a Black volatility. The result is skewed as an equity index's smile is,
falling from low strikes to high, with none of a snapshot's licensing terms or gaps, and
anyone can regenerate it. Nothing in the library or on a page prices with Heston: the
model's only job is to be the market.

The discipline is ``generate_bs_vanilla.py``'s. QuantLib is the oracle and never a
dependency; the inputs are literals; nothing comes from the clock; every number written is an
input or what QuantLib returned, with one exception, stated in the file's ``conventions``:
the volatility is QuantLib's implied standard deviation divided by ``sqrt(T)``. (The
forward is spot times the ratio of QuantLib's two discount factors, which is its definition.)

What is quoted, in order of expiry and then of strike:

1. the out-of-the-money option -- a put where the strike is below the forward, a call
   otherwise -- because that is the side a market quotes; the other side carries the same
   volatility, by put-call parity;
2. priced by adaptive Gauss-Lobatto integration at a relative tolerance of 1e-12, and priced
   again by QuantLib's default Gauss-Laguerre integration; a disagreement above 1e-10 of
   ``max(|price|, 1)`` stops the generator before it writes anything;
3. only where that price is at least the least price quoted, as a market shows no quote
   for an option worth less than its smallest tick.

The file's name carries its source and the date it was first generated, as a market fixture's
must; that date is a constant here, never the clock's.

Usage::

    uv run golden/generate_heston_quotes.py            # write the committed file
    uv run golden/generate_heston_quotes.py --stdout   # write to stdout instead
"""

from __future__ import annotations

import math
from pathlib import Path

import QuantLib as ql

from generator_common import (
    DAY_COUNT,
    EVALUATION_DATE,
    expiry_date,
    expiry_years,
    flat_curve,
    oracle_calendar,
    oracle_identity,
    output_arguments,
    serialise,
    use_evaluation_date,
    write_output,
)

SCHEMA_ID = "touchstone/golden/heston_quotes@1"

# The day the file was first generated. It names the file and changes only with a new file.
GENERATED_ON = "2026-12-10"
FILE_NAME = f"heston_quotes_quantlib_{GENERATED_ON}.json"

# --------------------------------------------------------------------------------------
# The market and the model
# --------------------------------------------------------------------------------------
SPOT = 100.0
RATE = 0.05
DIVIDEND_YIELD = 0.0

# 2 kappa theta = 0.20 is above sigma^2 = 0.16, so Feller's condition holds and the
# variance process stays away from zero. rho < 0 gives the equity skew.
HESTON_PARAMETERS = {
    "v0": 0.03,      # initial variance
    "kappa": 2.0,    # speed of mean reversion
    "theta": 0.05,   # long-run variance
    "sigma": 0.4,    # volatility of variance
    "rho": -0.7,     # correlation of the two Brownian motions
}

EXPIRY_DAYS = [91, 182, 365, 730]
STRIKES = [float(strike) for strike in range(50, 201, 5)]  # every 5 from 50 to 200
LEAST_PRICE = 0.01

# --------------------------------------------------------------------------------------
# The oracle's settings
# --------------------------------------------------------------------------------------
PRIMARY_RELATIVE_TOLERANCE = 1e-12
PRIMARY_MAX_EVALUATIONS = 1000000
IMPLIED_ACCURACY = 1e-15
IMPLIED_MAX_ITERATIONS = 1000
GUESS_VOL = 0.2

BLACK_REPRICE_TOLERANCE = 1e-10
ENGINE_AGREEMENT_TOLERANCE = 1e-10

FIELDS = ["expiry_days", "expiry_years", "forward", "strike", "type", "price", "vol"]

CONVENTIONS = {
    "expiry_days": "days from the evaluation date to expiry",
    "expiry_years": "year fraction under Actual/365 Fixed; exactly expiry_days / 365",
    "forward": (
        "the forward to expiry, spot times the dividend curve's discount factor over the "
        "rate curve's, both from QuantLib's flat curves at the expiry date"
    ),
    "strike": "in the same currency units as spot",
    "type": "call or put: the out-of-the-money side, a put where strike < forward",
    "price": "present value of one option, in the same currency units as spot",
    "vol": (
        "Black volatility, annualised, as a decimal: QuantLib's blackFormulaImpliedStdDev of "
        "the price, divided by sqrt(expiry_years), as experiments/2_11_where_it_breaks.py "
        "makes its oracle's volatility. Beside the forward, which is defined from QuantLib's "
        "discount factors, that division is the one piece of arithmetic applied to a "
        "QuantLib output in this file."
    ),
    "note": "Mid quotes only: no bid, no ask, no size. Generated, not market data.",
}


class EngineDisagreement(RuntimeError):
    pass


def heston_model(
    *, v0: float, kappa: float, theta: float, sigma: float, rho: float
) -> ql.HestonModel:
    """The model, its parameters handed to QuantLib by name and nowhere by position."""
    process = ql.HestonProcess(
        flat_curve(RATE),
        flat_curve(DIVIDEND_YIELD),
        ql.QuoteHandle(ql.SimpleQuote(SPOT)),
        v0, kappa, theta, sigma, rho,
    )
    return ql.HestonModel(process)


def quote_expiry(
    expiry_days: int,
    primary: ql.PricingEngine,
    cross_check: ql.PricingEngine,
) -> tuple[list[dict], float]:
    """The quotes at one expiry, in ascending strike, and the engines' largest difference."""
    rate_curve, dividend_curve = flat_curve(RATE), flat_curve(DIVIDEND_YIELD)
    expiry = expiry_date(expiry_days)
    years = expiry_years(expiry_days)
    if DAY_COUNT.yearFraction(EVALUATION_DATE, expiry) != years:
        raise RuntimeError(f"QuantLib's year fraction at {expiry_days} days is not days/365")

    discount = rate_curve.discount(expiry)
    forward = SPOT * dividend_curve.discount(expiry) / discount

    rows: list[dict] = []
    largest = 0.0
    for strike in STRIKES:
        type_name, option_type = (
            ("put", ql.Option.Put) if strike < forward else ("call", ql.Option.Call)
        )
        option = ql.VanillaOption(
            ql.PlainVanillaPayoff(option_type, strike), ql.EuropeanExercise(expiry)
        )
        option.setPricingEngine(primary)
        price = option.NPV()
        if price < LEAST_PRICE:
            continue

        option.setPricingEngine(cross_check)
        difference = abs(option.NPV() - price) / max(abs(price), 1.0)
        if difference > ENGINE_AGREEMENT_TOLERANCE:
            raise EngineDisagreement(
                f"{type_name} K={strike:g} at {expiry_days} days: the two integrations "
                f"differ by {difference:.3e} of max(|price|, 1)"
            )
        largest = max(largest, difference)

        std_dev = ql.blackFormulaImpliedStdDev(
            option_type, strike, forward, price, discount, 0.0,
            GUESS_VOL * math.sqrt(years), IMPLIED_ACCURACY, IMPLIED_MAX_ITERATIONS,
        )
        rows.append({
            "expiry_days": expiry_days,
            "expiry_years": years,
            "forward": forward,
            "strike": strike,
            "type": type_name,
            "price": price,
            "vol": std_dev / math.sqrt(years),
        })
    return rows, largest


def build_document() -> dict:
    use_evaluation_date()
    model = heston_model(**HESTON_PARAMETERS)
    primary = ql.AnalyticHestonEngine(model, PRIMARY_RELATIVE_TOLERANCE, PRIMARY_MAX_EVALUATIONS)
    cross_check = ql.AnalyticHestonEngine(model)

    quotes: list[dict] = []
    largest = 0.0
    for expiry_days in EXPIRY_DAYS:
        rows, difference = quote_expiry(expiry_days, primary, cross_check)
        quotes.extend(rows)
        largest = max(largest, difference)

    by_expiry = {
        str(days): sum(1 for row in quotes if row["expiry_days"] == days) for days in EXPIRY_DAYS
    }
    return {
        "schema": SCHEMA_ID,
        "generator": "golden/generate_heston_quotes.py",
        "documentation": "golden/SVI-SCHEMA.md",
        "model": {
            "name": "Heston",
            "description": (
                "dS = (r - q) S dt + sqrt(v) S dW1, dv = kappa (theta - v) dt + "
                "sigma sqrt(v) dW2, d<W1, W2> = rho dt, under the risk-neutral measure"
            ),
            "parameters": HESTON_PARAMETERS,
        },
        "market": {
            "spot": SPOT,
            "rate": RATE,
            "dividend_yield": DIVIDEND_YIELD,
            "expiry_days": EXPIRY_DAYS,
        },
        "oracle": {
            **oracle_identity(),
            "engine": (
                f"AnalyticHestonEngine(model, {PRIMARY_RELATIVE_TOLERANCE:g}, "
                f"{PRIMARY_MAX_EVALUATIONS}): adaptive Gauss-Lobatto integration at a "
                f"relative tolerance of {PRIMARY_RELATIVE_TOLERANCE:g}"
            ),
            "cross_check": (
                "AnalyticHestonEngine(model): QuantLib's default Gauss-Laguerre integration"
            ),
            "volatility": (
                f"blackFormulaImpliedStdDev(type, strike, forward, price, discount, 0.0, "
                f"{GUESS_VOL:g} * sqrt(T), {IMPLIED_ACCURACY:g}, {IMPLIED_MAX_ITERATIONS}) "
                f"/ sqrt(T), with discount the rate curve's discount factor to expiry and T "
                f"the year fraction"
            ),
            **oracle_calendar(),
        },
        "conventions": CONVENTIONS,
        "quoting_rule": {
            "strikes": STRIKES,
            "least_price": LEAST_PRICE,
            "side": "out of the money: a put where the strike is below the forward, a call otherwise",
            "rule": (
                "At each expiry, each strike of the ladder is quoted if its out-of-the-money "
                "option is worth at least the least price."
            ),
        },
        "tolerances": {
            "black_reprice": BLACK_REPRICE_TOLERANCE,
            "engine_agreement": ENGINE_AGREEMENT_TOLERANCE,
            "largest_engine_difference": largest,
            "note": (
                "Each compared as |a - b| / max(|b|, 1). black_reprice: the Black formula at a "
                "row's vol reprices its price. engine_agreement: the two integrations' prices; "
                "the generator refuses to write above it, and largest_engine_difference is the "
                "largest it found."
            ),
        },
        "fields": FIELDS,
        "counts": {"by_expiry_days": by_expiry, "total": len(quotes)},
        "quotes": quotes,
    }


def main() -> int:
    args = output_arguments(__doc__)
    doc = build_document()
    text = serialise(doc, ("quotes",))

    destination = write_output(text, args, Path(__file__).with_name(FILE_NAME))
    if destination is None:
        return 0
    print(
        f"wrote {destination} — QuantLib {doc['oracle']['version']}, "
        f"{doc['counts']['total']} quotes, largest engine difference "
        f"{doc['tolerances']['largest_engine_difference']:.3e}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
