"""Generate the SVI slice golden file from QuantLib's ``SviSmileSection``.

The library's slice is the raw SVI form of Gatheral and Jacquier (2014), equation 3.1: total
implied variance ``w`` against log-moneyness ``k = ln(K/F)``,

    w(k) = a + b ( rho (k - m) + sqrt( (k - m)^2 + sigma^2 ) ),

and its volatility at a strike is ``sqrt(w(k) / T)``. This script writes what QuantLib-Python
returns for that volatility over a fixed set of slices and strikes, so that the C++ can be
held to it without linking QuantLib.

The parameters are named ``a, b, rho, m, sigma``, in that order, everywhere in Touchstone.
QuantLib takes the same five in another order, ``[a, b, sigma, rho, m]``, and a vector that
is right in every element but two is a silent error -- the curve is still a curve. So the
parameters reach QuantLib through one function, by name, and nowhere by position.

The discipline is ``generate_bs_vanilla.py``'s: the inputs are literals, nothing comes from
the clock, nothing is rounded or rescaled on the way out. Every strike is a literal, or a
literal multiple of a literal forward, so the inputs are the same doubles on every platform;
none is made with ``exp`` or a power.

What the file is not: a statement that any slice in it is free of arbitrage. Several are in
it because they are not. See ``SVI-SCHEMA.md``.

Usage::

    uv run golden/generate_svi_slice.py            # write golden/svi_slice.json
    uv run golden/generate_svi_slice.py --stdout   # write to stdout instead
"""

from __future__ import annotations

from pathlib import Path
from typing import NamedTuple

import QuantLib as ql

from generator_common import (
    expiry_years,
    oracle_identity,
    output_arguments,
    serialise,
    write_output,
)

SCHEMA_ID = "touchstone/golden/svi_slice@1"

PARAMETERS = ("a", "b", "rho", "m", "sigma")


class Slice(NamedTuple):
    label: str
    a: float
    b: float
    rho: float
    m: float
    sigma: float
    expiry_days: int
    forward: float


# --------------------------------------------------------------------------------------
# The main block: eleven slices at one forward, over one strike ladder
# --------------------------------------------------------------------------------------
# The four skews are shaped like an index smile at the generated market's four expiries.
# flat has b = 0: a constant volatility of sqrt(0.04) = 0.2. vogt is Gatheral and Jacquier's
# Example 3.1, with a butterfly arbitrage far out on the call side; fails-near-the-money has
# one near the forward. The wing-slope slices have a right-hand slope b (1 + rho) of 2, 3 and
# 4: the first at the moment bound, the others beyond it and still accepted by QuantLib.
CASES_FORWARD = 100.0

SLICES = [
    #     label                     a        b       rho     m       sigma   days
    Slice("skew-91d",               0.0040,  0.020,  -0.70,  0.02,   0.06,    91, CASES_FORWARD),
    Slice("skew-182d",              0.0080,  0.035,  -0.75,  0.04,   0.10,   182, CASES_FORWARD),
    Slice("skew-365d",              0.0160,  0.045,  -0.80,  0.20,   0.18,   365, CASES_FORWARD),
    Slice("skew-730d",              0.0250,  0.065,  -0.67,  0.39,   0.41,   730, CASES_FORWARD),
    Slice("symmetric",              0.02,    0.08,    0.0,   0.0,    0.15,   365, CASES_FORWARD),
    Slice("flat",                   0.04,    0.0,     0.0,   0.0,    0.10,   365, CASES_FORWARD),
    Slice("vogt",                  -0.0410,  0.1331,  0.3060, 0.3586, 0.4153, 365, CASES_FORWARD),
    Slice("fails-near-the-money",   0.002,   0.3,     0.0,   0.0,    0.01,   365, CASES_FORWARD),
    Slice("wing-slope-2",           0.02,    1.25,    0.6,   0.0,    0.20,   365, CASES_FORWARD),
    Slice("wing-slope-3",           0.02,    2.0,     0.5,   0.0,    0.20,   365, CASES_FORWARD),
    Slice("wing-slope-4",           0.02,    2.5,     0.6,   0.0,    0.20,   365, CASES_FORWARD),
]

# Dense near the forward, where a smile bends most, and out to k = ln 5 and ln 0.2 in the
# wings, where the slope bound acts.
STRIKES = [
    20.0, 25.0, 30.0, 35.0, 40.0, 45.0, 50.0, 55.0, 60.0, 65.0, 70.0, 75.0, 80.0, 85.0,
    90.0, 92.5, 95.0, 97.5, 100.0, 102.5, 105.0, 107.5, 110.0, 115.0, 120.0, 125.0, 130.0,
    135.0, 140.0, 150.0, 160.0, 175.0, 200.0, 225.0, 250.0, 275.0, 300.0, 350.0, 400.0,
    450.0, 500.0,
]

# --------------------------------------------------------------------------------------
# The edge block: eight slices at their own forwards, at seven multiples of the forward
# --------------------------------------------------------------------------------------
# Where a correct implementation and a correct oracle can part company: a vertex almost a
# corner, |rho| almost 1, a least total variance of about 1e-8, one day and ten years, and a
# forward four orders of magnitude either side of the main block's. The multiples put k at about -5, -1,
# -0.1, 0, 0.1, 1 and 5.
EDGE_SLICES = [
    #     label                    a                     b      rho    m    sigma  days   forward
    Slice("sharp-vertex",          0.02,                 0.10, -0.5,   0.0, 0.005,  365,     100.0),
    Slice("rho-near-plus-one",     0.02,                 0.10,  0.99,  0.0, 0.10,   365,     100.0),
    Slice("rho-near-minus-one",    0.02,                 0.10, -0.99,  0.0, 0.10,   365,     100.0),
    Slice("least-variance-1e-8",  -0.01732049807568877,  0.10, -0.5,   0.0, 0.20,   365,     100.0),
    Slice("one-day",               0.00005,              0.001, -0.5,  0.0, 0.01,     1,     100.0),
    Slice("ten-years",             0.30,                 0.20, -0.5,   0.5, 0.80,  3652,     100.0),
    Slice("tiny-forward",          0.0160,               0.045, -0.80, 0.20, 0.18,  365,       0.01),
    Slice("large-forward",         0.0160,               0.045, -0.80, 0.20, 0.18,  365, 1000000.0),
]

EDGE_STRIKE_MULTIPLES = [0.0067, 0.37, 0.9, 1.0, 1.1, 2.7, 148.0]

FIELDS = [
    "label", *PARAMETERS, "expiry_days", "expiry_years", "forward", "strike", "vol",
]

TOLERANCE = 1e-12

CONVENTIONS = {
    "label": "the slice's name, the same on each of its rows",
    "a": "level of total variance, in years times volatility squared",
    "b": "slope scale of total variance against k; b >= 0",
    "rho": "rotation, dimensionless, in (-1, 1)",
    "m": "translation along k, dimensionless",
    "sigma": "smoothness of the vertex along k, dimensionless; a parameter of the curve, not a volatility",
    "expiry_days": "days to expiry",
    "expiry_years": "year fraction T; exactly expiry_days / 365",
    "forward": "the forward F, in currency units",
    "strike": "the strike K, in the forward's units",
    "vol": "Black volatility, annualised, as a decimal: sqrt(w(k) / T) at k = ln(K/F)",
}


def quantlib_svi_parameters(
    *, a: float, b: float, rho: float, m: float, sigma: float
) -> list[float]:
    """The five parameters in the order SviSmileSection takes them: [a, b, sigma, rho, m]."""
    return [a, b, sigma, rho, m]


def make_row(slice_: Slice, strike: float) -> dict:
    parameters = {name: getattr(slice_, name) for name in PARAMETERS}
    years = expiry_years(slice_.expiry_days)
    section = ql.SviSmileSection(
        years, slice_.forward, quantlib_svi_parameters(**parameters)
    )
    return {
        "label": slice_.label,
        **parameters,
        "expiry_days": slice_.expiry_days,
        "expiry_years": years,
        "forward": slice_.forward,
        "strike": strike,
        "vol": section.volatility(strike),
    }


def declared(slices: list[Slice]) -> list[dict]:
    return [slice_._asdict() for slice_ in slices]


def build_document() -> dict:
    cases = [make_row(slice_, strike) for slice_ in SLICES for strike in STRIKES]
    edge_cases = [
        make_row(slice_, slice_.forward * multiple)
        for slice_ in EDGE_SLICES
        for multiple in EDGE_STRIKE_MULTIPLES
    ]
    return {
        "schema": SCHEMA_ID,
        "generator": "golden/generate_svi_slice.py",
        "documentation": "golden/SVI-SCHEMA.md",
        "model": {
            "name": "raw SVI",
            "formula": "w(k) = a + b ( rho (k - m) + sqrt( (k - m)^2 + sigma^2 ) )",
            "k": "ln(K / F): log-moneyness, positive above the forward",
            "vol": "sqrt(w(k) / T)",
            "source": (
                "Gatheral and Jacquier, Arbitrage-free SVI volatility surfaces, "
                "Quantitative Finance 14(1), 2014, equation 3.1; arXiv 1204.0646"
            ),
        },
        "oracle": {
            **oracle_identity(),
            "class": "SviSmileSection(timeToExpiry, forward, sviParameters), .volatility(strike)",
            "parameter_order": ["a", "b", "sigma", "rho", "m"],
            "note": (
                "QuantLib's order is not the file's. The generator hands the parameters over "
                "by name, through one function, never by position."
            ),
        },
        "conventions": CONVENTIONS,
        "tolerances": {
            "cases": TOLERANCE,
            "edge_cases": TOLERANCE,
            "note": "Compare |actual - reference| / max(|reference|, 1) against the block's tolerance.",
        },
        "strikes": STRIKES,
        "edge_strike_multiples": EDGE_STRIKE_MULTIPLES,
        "slices": declared(SLICES),
        "edge_slices": declared(EDGE_SLICES),
        "fields": FIELDS,
        "counts": {
            "cases": len(cases),
            "edge_cases": len(edge_cases),
            "total": len(cases) + len(edge_cases),
        },
        "cases": cases,
        "edge_cases": edge_cases,
    }


def main() -> int:
    args = output_arguments(__doc__)
    doc = build_document()
    text = serialise(doc, ("cases", "edge_cases"))

    destination = write_output(text, args, Path(__file__).with_name("svi_slice.json"))
    if destination is None:
        return 0
    print(
        f"wrote {destination} — QuantLib {doc['oracle']['version']}, "
        f"{doc['counts']['cases']} cases + {doc['counts']['edge_cases']} edge cases"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
