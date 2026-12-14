"""Independently check ``golden/svi_fit.json``, QuantLib's SVI fit of the generated market.

The file says that QuantLib, given each expiry's quotes, settled on five numbers and valued
them at each quote. This script holds every row it can without QuantLib: that the rows are
the market's quotes, that each volatility is the formula's value at the file's own five
numbers, and that the errors the file records are the errors those volatilities make
against the quotes. It does not import QuantLib, and it does not re-run the fit: whether
QuantLib's optimiser stopped in the best place is not something the file can show.

1. **The quotes.** The 81 rows of ``fits`` are the market file's quotes, expiry and strike,
   in its order, and the expiries of ``slices`` are the market's, in its order.
2. **The formula.** Every ``vol`` is ``sqrt(w(ln(strike / forward)) / expiry_years)`` from
   its expiry's row of ``slices``, with the forward and the year fraction from the market
   file, within 1e-13 of ``max(|vol|, 1)``.
3. **The errors.** Each expiry's ``max_error`` is the largest ``|vol - quote|`` over its
   rows, and its ``rms_error`` is ``sqrt(sum of squared differences / (n - 1))``, QuantLib's
   definition, each within 1e-12; and every ``max_error`` is below 0.001.
4. **QuantLib's domain and guards.** Every slice is one QuantLib's ``SviSmileSection``
   accepts, and neither of its guards acted on a row: every strike is above 1e-6 and every
   ``w`` above zero.
5. **The structure:** the schema id, the counts, the field set of every row, every number
   finite.

Exit status 0 if every check passes, 1 otherwise.

Usage::

    uv run golden/verify_svi_fit.py
"""

from __future__ import annotations

import json
import math
import sys
from itertools import groupby
from pathlib import Path
from typing import Callable

from verifier_common import (
    Report,
    check_counts,
    check_quantlib_svi_domain,
    check_rows,
    check_schema,
    scaled_difference,
    svi_guards_acted,
    svi_total_variance,
)

SCHEMA_ID = "touchstone/golden/svi_fit@1"

# The formula as verify_svi_slice.py re-derives it: one log and two square roots apart.
VOL_TOLERANCE = 1e-13

# A largest difference and a root-mean-square formed from the same 81 differences, here and
# in QuantLib, agree to a few ulps of numbers below 0.001.
ERROR_TOLERANCE = 1e-12

# The market is fitted to within this at every quote, or the file is not the fit it says.
LARGEST_ERROR = 0.001


def describe(row: dict) -> str:
    return f"K={row['strike']:g} T={row['expiry_days']}d"


def read_market(doc: dict, report: Report) -> dict | None:
    path = Path(__file__).with_name(doc["market"])
    if not path.is_file():
        report.fail(f"the market file {doc['market']!r} the document names is not in golden/")
        return None
    return json.loads(path.read_text(encoding="utf-8"))


def check_structure(doc: dict, market: dict, report: Report, schema_id: str = SCHEMA_ID,
                    blocks: tuple[str, ...] = ("slices", "fits")) -> None:
    """The schema id, the counts and every row of ``blocks``; the rows of ``fits`` the market's
    quotes and the rows of ``slices`` its expiries, each in its order."""
    check_schema(doc, schema_id, report.fail)
    check_counts(doc, blocks, report.fail)
    for block in blocks:
        check_rows(block, doc[block], set(doc["fields"][block]), report.fail,
                   lambda row: f"{row['expiry_days']}d")

    quoted = [(quote["expiry_days"], quote["strike"]) for quote in market["quotes"]]
    fitted = [(row["expiry_days"], row["strike"]) for row in doc["fits"]]
    if fitted != quoted:
        report.fail("the rows of fits are not the market's quotes, expiry and strike, in its order")
    expiries = [row["expiry_days"] for row in doc["slices"]]
    if expiries != market["market"]["expiry_days"]:
        report.fail(f"the slices' expiries {expiries} are not the market's, in its order")


def quantlib_rms_divisor(n: int) -> int:
    """QuantLib's ``rmsError()`` divides the sum of squares by ``n - 1``."""
    return n - 1


def check_values(doc: dict, market: dict, report: Report,
                 rms_divisor: Callable[[int], int] = quantlib_rms_divisor) -> None:
    """Every fitted volatility re-derived from its expiry's slice; each expiry's ``max_error``
    and ``rms_error`` re-formed, the second as ``sqrt(sum of squares / rms_divisor(n))``;
    every ``max_error`` below ``LARGEST_ERROR``; every slice in QuantLib's domain, and neither
    of its guards acting."""
    slices = {row["expiry_days"]: row for row in doc["slices"]}
    quotes = {(quote["expiry_days"], quote["strike"]): quote for quote in market["quotes"]}

    for expiry_days, group in groupby(doc["fits"], key=lambda row: row["expiry_days"]):
        rows = list(group)
        where_slice = f"{expiry_days}d"
        if expiry_days not in slices:
            report.fail(f"no row of slices has the expiry {where_slice} the fits rows use, "
                        f"so its volatilities cannot be re-derived")
            continue
        slice_ = slices[expiry_days]
        check_quantlib_svi_domain(
            slice_["a"], slice_["b"], slice_["rho"], slice_["sigma"], where_slice, report.fail
        )

        differences = []
        for row in rows:
            where = describe(row)
            quote = quotes[(expiry_days, row["strike"])]
            k = math.log(row["strike"] / quote["forward"])
            w = svi_total_variance(
                slice_["a"], slice_["b"], slice_["rho"], slice_["m"], slice_["sigma"], k
            )
            if svi_guards_acted(row["strike"], w, where, report.fail):
                continue
            vol = math.sqrt(w / quote["expiry_years"])
            report.record("vol", scaled_difference(vol, row["vol"]), where, VOL_TOLERANCE)
            differences.append(row["vol"] - quote["vol"])

        largest = max(abs(d) for d in differences)
        rms = math.sqrt(sum(d * d for d in differences) / rms_divisor(len(differences)))
        report.record("max_error", scaled_difference(largest, slice_["max_error"]),
                      where_slice, ERROR_TOLERANCE)
        report.record("rms_error", scaled_difference(rms, slice_["rms_error"]),
                      where_slice, ERROR_TOLERANCE)
        if not slice_["max_error"] < LARGEST_ERROR:
            report.fail(f"max_error {slice_['max_error']:.3e} is not below {LARGEST_ERROR:g} "
                        f"at {where_slice}")


def main() -> int:
    path = Path(__file__).with_name("svi_fit.json")
    doc = json.loads(path.read_text(encoding="utf-8"))

    print(f"golden file : {path.name}")
    print(f"schema      : {doc['schema']}")
    print(f"oracle      : QuantLib {doc['oracle']['version']} "
          f"(SviInterpolatedSmileSection, vegaWeighted {doc['oracle']['arguments']['vegaWeighted']})")
    print(f"market      : {doc['market']}")
    print(f"rows        : {doc['counts']['slices']} slices, {doc['counts']['fits']} fitted volatilities")
    print(f"thresholds  : vol {VOL_TOLERANCE:g} of max(|vol|, 1); errors {ERROR_TOLERANCE:g}; "
          f"every max_error below {LARGEST_ERROR:g}")
    print()

    report = Report(VOL_TOLERANCE)
    market = read_market(doc, report)
    if market is None:
        return report.conclude("")
    print("structure, and the rows against the market's quotes ...")
    check_structure(doc, market, report)
    print("every volatility re-derived from its slice, the errors, QuantLib's domain and guards ...")
    check_values(doc, market, report)
    print()

    for row in doc["slices"]:
        print(f"  {row['expiry_days']:4d} days: max_error {row['max_error']:.6e}, "
              f"rms_error {row['rms_error']:.6e}, rho {row['rho']!r}, "
              f"end_criteria {row['end_criteria']}")
    print()

    report.print_worst("worst deviation:", ("vol", "max_error", "rms_error"))
    return report.conclude(
        f"PASS — {doc['counts']['fits']} fitted volatilities re-derived from their slices within "
        f"{VOL_TOLERANCE:g}; every slice's errors reproduced within {ERROR_TOLERANCE:g} and "
        f"below {LARGEST_ERROR:g}; every slice in QuantLib's domain, and no guard acted."
    )


if __name__ == "__main__":
    sys.exit(main())
