"""Independently check ``golden/svi_fit_touchstone.json``, the record of the library's own fit.

The record says that the library, given each expiry of the generated market's quotes at its
default settings, settled on five numbers, valued them at each quote, and joined the four
slices into a surface. It is the library's own answer and not an oracle's: this script holds
what can be held of it without the library and without QuantLib, through the checks
``verify_svi_fit.py`` makes of QuantLib's fit, and three of its own.

1. **The checks of ``verify_svi_fit.py``**, with the library's root-mean-square, which divides
   by ``n`` where QuantLib's divides by ``n - 1``: the rows of ``fits`` are the market's
   quotes and the rows of ``slices`` its expiries, in its order; every ``vol`` re-derived from
   its expiry's five numbers by the raw SVI formula; each ``max_error`` and ``rms_error``
   re-formed against the quotes, and every ``max_error`` below 0.001, so that every fitted
   volatility is within 0.001 of its quote; every slice in QuantLib's domain; the structure.
2. **Each ``k``** is ``ln(strike / forward)`` at the market file's forward, within 1e-15.
3. **QuantLib's fit.** Every fitted volatility is within ``svi_fit.json``'s own ``fitted_vol``
   of QuantLib's at the same quote.
4. **Between expiries.** Every row of ``between`` re-derived from the two recorded slices
   either side of its expiry, by the join, ``(1 - t) w1(k) + t w2(k)`` with
   ``t = (T - T1) / (T2 - T1)``, and ``sqrt(w / T)``, within the tolerance of item 1.

Exit status 0 if every check passes, 1 otherwise.

Usage::

    uv run golden/verify_svi_fit_touchstone.py
"""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path

from verifier_common import Report, check_rows, scaled_difference, svi_total_variance
from verify_svi_fit import (
    LARGEST_ERROR,
    VOL_TOLERANCE,
    check_structure,
    check_values,
    describe,
    read_market,
)

SCHEMA_ID = "touchstone/golden/svi_fit_touchstone@1"

# A k written from the same log of the same two doubles, here and in the library.
K_TOLERANCE = 1e-15


def library_rms_divisor(n: int) -> int:
    """The library's ``rms_error`` is the mean over ``n`` quotes."""
    return n


def check_k(doc: dict, market: dict, report: Report) -> None:
    quotes = {(quote["expiry_days"], quote["strike"]): quote for quote in market["quotes"]}
    for row in doc["fits"]:
        quote = quotes.get((row["expiry_days"], row["strike"]))
        if quote is None:
            continue  # check_structure has already failed the row
        report.record("k", abs(row["k"] - math.log(row["strike"] / quote["forward"])),
                      describe(row), K_TOLERANCE)


def check_against_quantlib(doc: dict, quantlib: dict, report: Report) -> None:
    tolerance = quantlib["tolerances"]["fitted_vol"]
    if len(quantlib["fits"]) != len(doc["fits"]):
        report.fail("the record and svi_fit.json have different numbers of fitted volatilities")
        return
    for ours, theirs in zip(doc["fits"], quantlib["fits"]):
        if (ours["expiry_days"], ours["strike"]) != (theirs["expiry_days"], theirs["strike"]):
            report.fail(f"the record's {describe(ours)} is not svi_fit.json's {describe(theirs)}")
            continue
        report.record("against QuantLib", abs(ours["vol"] - theirs["vol"]), describe(ours), tolerance)


def check_between(doc: dict, report: Report) -> None:
    check_rows("between", doc["between"], set(doc["fields"]["between"]), report.fail,
               lambda row: f"{row['expiry_days']}d")
    slices = sorted(doc["slices"], key=lambda row: row["expiry_years"])
    for row in doc["between"]:
        where = f"T={row['expiry_days']}d k={row['k']:g}"
        years = row["expiry_years"]
        pair = [(s1, s2) for s1, s2 in zip(slices, slices[1:])
                if s1["expiry_years"] < years < s2["expiry_years"]]
        if not pair:
            report.fail(f"{where} is not strictly between two recorded slices")
            continue
        earlier, later = pair[0]
        t = (years - earlier["expiry_years"]) / (later["expiry_years"] - earlier["expiry_years"])
        w1, w2 = (svi_total_variance(s["a"], s["b"], s["rho"], s["m"], s["sigma"], row["k"])
                  for s in (earlier, later))
        vol = math.sqrt(((1.0 - t) * w1 + t * w2) / years)
        report.record("between", scaled_difference(vol, row["vol"]), where, VOL_TOLERANCE)


def main() -> int:
    here = Path(__file__).parent
    path = here / "svi_fit_touchstone.json"
    doc = json.loads(path.read_text(encoding="utf-8"))
    quantlib = json.loads((here / "svi_fit.json").read_text(encoding="utf-8"))

    print(f"record      : {path.name}")
    print(f"schema      : {doc['schema']}")
    print(f"written by  : {doc['compiler']} on {doc['platform']}")
    print(f"market      : {doc['market']}")
    print(f"rows        : {doc['counts']['slices']} slices, {doc['counts']['fits']} fitted "
          f"volatilities, {doc['counts']['between']} between expiries")
    print(f"thresholds  : vol {VOL_TOLERANCE:g} of max(|vol|, 1); every max_error below "
          f"{LARGEST_ERROR:g}; k {K_TOLERANCE:g}; QuantLib's fit "
          f"{quantlib['tolerances']['fitted_vol']:g}")
    print()

    report = Report(VOL_TOLERANCE)
    market = read_market(doc, report)
    if market is None:
        return report.conclude("")
    print("structure, and the rows against the market's quotes ...")
    check_structure(doc, market, report, SCHEMA_ID, ("slices", "fits", "between"))
    print("every volatility re-derived from its slice, the errors, QuantLib's domain and guards ...")
    check_values(doc, market, report, library_rms_divisor)
    print("every k, every volatility against QuantLib's fit, and the surface between expiries ...")
    check_k(doc, market, report)
    check_against_quantlib(doc, quantlib, report)
    check_between(doc, report)
    print()

    for row in doc["slices"]:
        named = [name for name, on in row["on_limit"].items() if on] or ["none"]
        print(f"  {row['expiry_days']:4d} days: max_error {row['max_error']:.6e}, "
              f"rms_error {row['rms_error']:.6e}, on its limits: {', '.join(named)}")
    print()

    report.print_worst("worst deviation:",
                       ("vol", "max_error", "rms_error", "k", "against QuantLib", "between"))
    return report.conclude(
        f"PASS — {doc['counts']['fits']} fitted volatilities re-derived from their slices within "
        f"{VOL_TOLERANCE:g}, each within {LARGEST_ERROR:g} of its quote and within "
        f"{quantlib['tolerances']['fitted_vol']:g} of QuantLib's fit; {doc['counts']['between']} "
        f"volatilities between expiries re-derived from the join of the slices either side."
    )


if __name__ == "__main__":
    sys.exit(main())
