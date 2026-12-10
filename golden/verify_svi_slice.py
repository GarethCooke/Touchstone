"""Independently check ``golden/svi_slice.json`` against the raw SVI formula.

The generator hands five parameters to QuantLib in QuantLib's order, which is not the
file's. If it handed them over wrongly -- ``rho`` where ``sigma`` belongs -- every row would
still be a volatility, just of another curve. This script is what notices. It does not
import QuantLib.

1. **The formula.** Every row's volatility is re-derived here as ``sqrt(w(k) / T)`` with
   ``k = ln(strike / forward)`` and

       w(k) = a + b ( rho (k - m) + sqrt( (k - m)^2 + sigma^2 ) ),

   and must agree with the file's within 1e-13 of ``max(|vol|, 1)``.
2. **QuantLib's guards acted on no row.** ``SviSmileSection`` treats a strike below 1e-6 as
   1e-6, and a negative total variance as zero. A row where either happened would be a value
   of QuantLib's guard, not of the formula, so every strike must be above 1e-6 and every
   ``w`` above zero.
3. **The structure:** the schema id, the counts, the field set of every row, every number
   finite, ``expiry_years`` exactly ``expiry_days / 365``, and each block exactly the
   product of the slices and strikes the file declares, in order.

Exit status 0 if every check passes, 1 otherwise.

Usage::

    uv run golden/verify_svi_slice.py
"""

from __future__ import annotations

import json
import math
import sys
from itertools import product
from pathlib import Path

from verifier_common import Report, check_rows, scaled_difference

SCHEMA_ID = "touchstone/golden/svi_slice@1"

# Two double-precision evaluations of the same closed form, with one log and two square
# roots between them, agree to a few ulps; 1e-13 is about five hundred.
TOLERANCE = 1e-13

# SviSmileSection's least strike: below it, QuantLib evaluates at this strike instead.
QUANTLIB_LEAST_STRIKE = 1e-6

PARAMETERS = ("label", "a", "b", "rho", "m", "sigma", "expiry_days", "forward")


def total_variance(a: float, b: float, rho: float, m: float, sigma: float, k: float) -> float:
    """Raw SVI, Gatheral and Jacquier (2014) equation 3.1."""
    return a + b * (rho * (k - m) + math.sqrt((k - m) * (k - m) + sigma * sigma))


def describe(row: dict) -> str:
    return f"{row['label']} K={row['strike']:g} F={row['forward']:g}"


def check_structure(doc: dict, report: Report) -> None:
    if doc.get("schema") != SCHEMA_ID:
        report.fail(f"schema is {doc.get('schema')!r}, expected {SCHEMA_ID!r}")

    counts = {
        "cases": len(doc["cases"]),
        "edge_cases": len(doc["edge_cases"]),
        "total": len(doc["cases"]) + len(doc["edge_cases"]),
    }
    if doc["counts"] != counts:
        report.fail(f"counts {doc['counts']} do not match {counts}")

    fields = set(doc["fields"])
    expected_blocks = {
        "cases": [
            (slice_, strike) for slice_, strike in product(doc["slices"], doc["strikes"])
        ],
        "edge_cases": [
            (slice_, slice_["forward"] * multiple)
            for slice_, multiple in product(doc["edge_slices"], doc["edge_strike_multiples"])
        ],
    }
    for block, expected in expected_blocks.items():
        rows = doc[block]
        check_rows(block, rows, fields, report.fail, describe)
        if len(rows) != len(expected):
            report.fail(
                f"{block} holds {len(rows)} rows, the declared tables make {len(expected)}"
            )
            continue
        for row, (slice_, strike) in zip(rows, expected):
            if any(row[name] != slice_[name] for name in PARAMETERS) or row["strike"] != strike:
                report.fail(f"{block}: row {describe(row)} is not the declared slice and strike")
                break


def check_values(doc: dict, report: Report) -> tuple[float, float, float]:
    """Re-derive every volatility; return the least w, the least vol and the greatest."""
    least_w = least_vol = math.inf
    greatest_vol = -math.inf
    for block in ("cases", "edge_cases"):
        for row in doc[block]:
            where = f"{block}/{describe(row)}"
            if not row["strike"] > QUANTLIB_LEAST_STRIKE:
                report.fail(f"strike at or below QuantLib's least strike at {where}")
            k = math.log(row["strike"] / row["forward"])
            w = total_variance(row["a"], row["b"], row["rho"], row["m"], row["sigma"], k)
            if not w > 0.0:
                report.fail(f"total variance {w:.3e} is not positive at {where}")
                continue
            vol = math.sqrt(w / row["expiry_years"])
            report.record("vol", scaled_difference(vol, row["vol"]), where)
            least_w = min(least_w, w)
            least_vol = min(least_vol, row["vol"])
            greatest_vol = max(greatest_vol, row["vol"])
    return least_w, least_vol, greatest_vol


def main() -> int:
    path = Path(__file__).with_name("svi_slice.json")
    doc = json.loads(path.read_text(encoding="utf-8"))

    print(f"golden file : {path.name}")
    print(f"schema      : {doc['schema']}")
    print(f"oracle      : QuantLib {doc['oracle']['version']} ({doc['oracle']['class']})")
    print(f"rows        : {doc['counts']['cases']} main + {doc['counts']['edge_cases']} edge")
    print(f"threshold   : {TOLERANCE:g} of max(|vol|, 1)")
    print()

    report = Report(TOLERANCE)
    print("structure ...")
    check_structure(doc, report)
    print("every volatility re-derived from the formula, and QuantLib's guards ...")
    least_w, least_vol, greatest_vol = check_values(doc, report)
    print(f"  least total variance {least_w:.3e}; volatilities from {least_vol:.4g} "
          f"to {greatest_vol:.4g}")
    print()

    report.print_worst("worst deviation:", ("vol",))
    return report.conclude(
        f"PASS — {doc['counts']['total']} volatilities re-derived from the formula within "
        f"{TOLERANCE:g}; no strike at QuantLib's floor and no total variance at or below zero."
    )


if __name__ == "__main__":
    sys.exit(main())
