"""Generate QuantLib's own SVI fit of the generated market: ``golden/svi_fit.json``.

For each expiry of the committed market, in the market file's order, QuantLib's
``SviInterpolatedSmileSection`` fits a raw SVI slice to that expiry's quotes, and this script
writes the five numbers it found, its two errors and why it stopped, and its fitted volatility
at each quote. The library's own fit is held to these volatilities, not to these parameters:
two fits that agree in volatility at every quote are the same answer to the question asked,
however differently they spend the parameters.

QuantLib is called with its vega weighting off, so that every quote counts equally in its
squared error in volatility, which is what the library's fit minimises. Everything else is
QuantLib's default: Levenberg-Marquardt, and a single fit from the starting point below
unless its error exceeds QuantLib's acceptance level of 0.002.

The fit's five parameters reach QuantLib through ``quantlib_svi_parameters``, by name, as the
slice file's do, since the class takes them in QuantLib's order, which is not the library's.

The discipline is ``generate_svi_slice.py``'s: the inputs are the committed market's and the
literals below, nothing comes from the clock, nothing is rounded on the way out. This file is
an optimiser's stopping point, so another platform can move its numbers by more than a last
bit; see ``SVI-SCHEMA.md``.

Usage::

    uv run golden/generate_svi_fit.py            # write golden/svi_fit.json
    uv run golden/generate_svi_fit.py --stdout   # write to stdout instead
"""

from __future__ import annotations

import json
from itertools import groupby
from pathlib import Path

import QuantLib as ql

from generate_heston_quotes import FILE_NAME as MARKET_FILE_NAME
from generate_svi_slice import PARAMETERS, quantlib_svi_parameters
from generator_common import (
    expiry_date,
    oracle_calendar,
    oracle_identity,
    output_arguments,
    serialise,
    use_evaluation_date,
    write_output,
)

SCHEMA_ID = "touchstone/golden/svi_fit@1"

# Where QuantLib's search starts, at every expiry.
STARTING_POINT = {"a": 0.01, "b": 0.05, "rho": -0.7, "m": 0.1, "sigma": 0.2}

# The strikes are absolute, so the at-the-money volatility, which QuantLib reads only when
# they float, is not read; the fitted volatilities do not depend on it.
HAS_FLOATING_STRIKES = False
ATM_VOLATILITY = 0.0
PARAMETER_IS_FIXED = False  # every one of the five is free
VEGA_WEIGHTED = False

# The tolerance the library's fitted volatility is held to against this file's, in volatility.
FITTED_VOL_TOLERANCE = 1e-4

SLICE_FIELDS = ["expiry_days", *PARAMETERS, "rms_error", "max_error", "end_criteria"]
FIT_FIELDS = ["expiry_days", "strike", "vol"]

CONVENTIONS = {
    "expiry_days": "days from the evaluation date to expiry; the year fraction is exactly expiry_days / 365",
    "a": "QuantLib's fitted a(): level of total variance, in years times volatility squared",
    "b": "QuantLib's fitted b(): slope scale of total variance against k",
    "rho": "QuantLib's fitted rho(): rotation, dimensionless",
    "m": "QuantLib's fitted m(): translation along k, dimensionless",
    "sigma": "QuantLib's fitted sigma(): smoothness of the vertex along k, dimensionless; not a volatility",
    "rms_error": "QuantLib's rmsError(): sqrt(sum of squared volatility errors / (n - 1)) over the expiry's n quotes, as a decimal",
    "max_error": "QuantLib's maxError(): the largest |fitted vol - quoted vol| over the expiry's quotes, as a decimal",
    "end_criteria": "QuantLib's endCriteria() as an integer: EndCriteria::Type, 3 being StationaryFunctionValue",
    "strike": "the quote's strike, in the market's currency units, as the market file has it",
    "vol": "QuantLib's fitted volatility(strike): Black volatility, annualised, as a decimal",
}


def read_market() -> dict:
    return json.loads(Path(__file__).with_name(MARKET_FILE_NAME).read_text(encoding="utf-8"))


def fit_expiry(expiry_days: int, quotes: list[dict]) -> ql.SviInterpolatedSmileSection:
    section = ql.SviInterpolatedSmileSection(
        expiry_date(expiry_days),
        quotes[0]["forward"],
        [quote["strike"] for quote in quotes],
        HAS_FLOATING_STRIKES,
        ATM_VOLATILITY,
        [quote["vol"] for quote in quotes],
        *quantlib_svi_parameters(**STARTING_POINT),
        *[PARAMETER_IS_FIXED] * len(PARAMETERS),
        VEGA_WEIGHTED,
    )
    expected_years = expiry_days / 365.0
    if section.exerciseTime() != expected_years:
        raise SystemExit(
            f"QuantLib's time to expiry at {expiry_days} days is {section.exerciseTime()!r}, "
            f"not {expected_years!r}"
        )
    return section


def build_document() -> dict:
    use_evaluation_date()
    market = read_market()

    slices: list[dict] = []
    fits: list[dict] = []
    for expiry_days, group in groupby(market["quotes"], key=lambda quote: quote["expiry_days"]):
        quotes = list(group)
        section = fit_expiry(expiry_days, quotes)
        slices.append({
            "expiry_days": expiry_days,
            **{name: getattr(section, name)() for name in PARAMETERS},
            "rms_error": section.rmsError(),
            "max_error": section.maxError(),
            "end_criteria": int(section.endCriteria()),
        })
        fits.extend(
            {"expiry_days": expiry_days, "strike": quote["strike"],
             "vol": section.volatility(quote["strike"])}
            for quote in quotes
        )

    return {
        "schema": SCHEMA_ID,
        "generator": "golden/generate_svi_fit.py",
        "documentation": "golden/SVI-SCHEMA.md",
        "market": MARKET_FILE_NAME,
        "oracle": {
            **oracle_identity(),
            "class": (
                "SviInterpolatedSmileSection(optionDate, forward, strikes, hasFloatingStrikes, "
                "atmVolatility, vols, a, b, sigma, rho, m, isAFixed, isBFixed, isSigmaFixed, "
                "isRhoFixed, isMFixed, vegaWeighted)"
            ),
            "arguments": {
                "optionDate": "the evaluation date plus expiry_days days",
                "forward": "the expiry's forward, from the market file",
                "strikes": "the expiry's strikes, from the market file, in its order",
                "hasFloatingStrikes": HAS_FLOATING_STRIKES,
                "atmVolatility": ATM_VOLATILITY,
                "vols": "the expiry's quoted volatilities, from the market file",
                "starting_point": STARTING_POINT,
                "parameter_order": quantlib_svi_parameters(
                    **{name: name for name in PARAMETERS}
                ),
                "is_fixed": [PARAMETER_IS_FIXED] * len(PARAMETERS),
                "vegaWeighted": VEGA_WEIGHTED,
            },
            "defaults_relied_on": {
                "day_count": "Actual/365 Fixed, so the time to expiry is exactly expiry_days / 365",
                "method": "LevenbergMarquardt(1e-8, 1e-8, 1e-8)",
                "end_criteria": "EndCriteria(60000, 100, 1e-8, 1e-8, 1e-8)",
                "error_accept": 0.002,
                "use_max_error": False,
                "max_guesses": 50,
                "note": (
                    "One fit from the starting point; a further start, from a Halton sequence, "
                    "only if that fit's rmsError exceeds error_accept. QuantLib's mapping holds "
                    "|rho| below 0.999999."
                ),
            },
            **oracle_calendar(),
        },
        "conventions": CONVENTIONS,
        "tolerances": {
            "fitted_vol": FITTED_VOL_TOLERANCE,
            "note": (
                "The library's fitted volatility at each quote is held to this file's vol "
                "within fitted_vol, as an absolute difference in volatility."
            ),
        },
        "fields": {"slices": SLICE_FIELDS, "fits": FIT_FIELDS},
        "counts": {"slices": len(slices), "fits": len(fits)},
        "slices": slices,
        "fits": fits,
    }


def main() -> int:
    args = output_arguments(__doc__)
    doc = build_document()
    text = serialise(doc, ("slices", "fits"))

    destination = write_output(text, args, Path(__file__).with_name("svi_fit.json"))
    if destination is None:
        return 0
    print(
        f"wrote {destination} — QuantLib {doc['oracle']['version']}, "
        f"{doc['counts']['slices']} slices, {doc['counts']['fits']} fitted volatilities"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
