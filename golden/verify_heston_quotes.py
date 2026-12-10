"""Independently check the generated market, ``golden/heston_quotes_quantlib_<date>.json``.

The generator drives QuantLib through a Heston model, two integrations and an implied-vol
inversion. If it drove any of them wrongly -- a forward from the wrong curve, an in-the-money
side quoted, a standard deviation left undivided -- the file would still be a tidy table of
plausible numbers. This script is what notices. It does not import QuantLib, and it does not
re-run Heston: what it can hold without the model, it holds.

1. **Black reprices every quote.** Each row's ``vol``, put through Black's formula written
   out here and discounted at the file's rate, gives back the row's ``price``, within the
   file's ``black_reprice`` tolerance of ``max(|price|, 1)``. That ties the volatility to the
   price and both to the forward and the year fraction.
2. **The forward** is ``spot exp((rate - dividend_yield) expiry_years)``, to 1e-14 of itself.
3. **The quoting rule**, as far as the file can show it: every price at least the least
   price, every option the out-of-the-money side, every strike on the ladder, the strikes at
   each expiry one unbroken run of the ladder in ascending order, and the counts the file's.
4. **The structure:** the schema id, the field set of every row, every number finite,
   ``expiry_years`` exactly ``expiry_days / 365``, the expiries the market's, and the engines'
   recorded agreement within their tolerance.

The file is found by its name: exactly one ``heston_quotes_quantlib_*.json`` in ``golden/``.

Exit status 0 if every check passes, 1 otherwise.

Usage::

    uv run golden/verify_heston_quotes.py
"""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path

from verifier_common import Report, black_scholes_merton, check_rows, scaled_difference

SCHEMA_ID = "touchstone/golden/heston_quotes@1"
PATTERN = "heston_quotes_quantlib_*.json"

# Two evaluations of one exponential, by QuantLib's curve and by math.exp here, agree to a
# few ulps; 1e-14 is about fifty.
FORWARD_TOLERANCE = 1e-14


def describe(row: dict) -> str:
    return f"{row['type']} K={row['strike']:g} T={row['expiry_days']}d"


def find_file() -> Path | None:
    matches = sorted(Path(__file__).parent.glob(PATTERN))
    if len(matches) != 1:
        print(f"FAIL — {len(matches)} files match golden/{PATTERN}; there must be exactly one")
        return None
    return matches[0]


def check_structure(doc: dict, report: Report) -> None:
    if doc.get("schema") != SCHEMA_ID:
        report.fail(f"schema is {doc.get('schema')!r}, expected {SCHEMA_ID!r}")
    quotes = doc["quotes"]
    check_rows("quotes", quotes, set(doc["fields"]), report.fail, describe)

    tolerances = doc["tolerances"]
    if tolerances["largest_engine_difference"] > tolerances["engine_agreement"]:
        report.fail(
            f"the file records an engine difference of "
            f"{tolerances['largest_engine_difference']:.3e}, above its own "
            f"engine_agreement {tolerances['engine_agreement']:g}"
        )


def check_quoting_rule(doc: dict, report: Report) -> None:
    rule = doc["quoting_rule"]
    ladder = rule["strikes"]
    if ladder != sorted(set(ladder)):
        report.fail("the ladder is not strictly ascending")
    position = {strike: i for i, strike in enumerate(ladder)}
    expiries = doc["market"]["expiry_days"]
    quotes = doc["quotes"]

    for row in quotes:
        where = describe(row)
        if row["price"] < rule["least_price"]:
            report.fail(f"price {row['price']:.3e} below the least price at {where}")
        expected_type = "put" if row["strike"] < row["forward"] else "call"
        if row["type"] != expected_type:
            report.fail(f"{row['type']} quoted where the {expected_type} is out of the money at {where}")
        if row["strike"] not in position:
            report.fail(f"strike not on the ladder at {where}")

    seen = [row["expiry_days"] for row in quotes]
    if not set(seen) <= set(expiries):
        report.fail(f"expiries {sorted(set(seen) - set(expiries))} are not the market's")
    elif seen != sorted(seen, key=expiries.index):
        report.fail(f"the quotes are not in the order of the market's expiries {expiries}")

    counts = doc["counts"]
    for days in expiries:
        indices = [position.get(row["strike"], -1) for row in quotes if row["expiry_days"] == days]
        if not indices:
            report.fail(f"no quotes at {days} days")
        elif indices != list(range(indices[0], indices[0] + len(indices))):
            report.fail(f"the strikes at {days} days are not one ascending unbroken run of the ladder")
        if counts["by_expiry_days"].get(str(days)) != len(indices):
            report.fail(
                f"counts say {counts['by_expiry_days'].get(str(days))} quotes at {days} days, "
                f"the file holds {len(indices)}"
            )
    if set(counts["by_expiry_days"]) != {str(days) for days in expiries}:
        report.fail("counts.by_expiry_days does not name exactly the market's expiries")
    if counts["total"] != len(quotes):
        report.fail(f"counts.total says {counts['total']}, the file holds {len(quotes)}")


def check_values(doc: dict, report: Report) -> None:
    market = doc["market"]
    spot, rate, dividend_yield = market["spot"], market["rate"], market["dividend_yield"]
    black_tolerance = doc["tolerances"]["black_reprice"]

    for row in doc["quotes"]:
        where = describe(row)
        years = row["expiry_years"]

        forward = spot * math.exp((rate - dividend_yield) * years)
        report.record(
            "forward", abs(row["forward"] - forward) / abs(forward), where, FORWARD_TOLERANCE
        )

        black = black_scholes_merton(
            row["type"] == "call", row["forward"], row["strike"], row["vol"],
            rate, rate, years,
        )["price"]
        report.record(
            "black reprice", scaled_difference(black, row["price"]), where, black_tolerance
        )


def main() -> int:
    path = find_file()
    if path is None:
        return 1
    doc = json.loads(path.read_text(encoding="utf-8"))
    quotes = doc["quotes"]

    print(f"market file : {path.name}")
    print(f"schema      : {doc['schema']}")
    print(f"oracle      : QuantLib {doc['oracle']['version']} ({doc['oracle']['engine']})")
    print(f"quotes      : {doc['counts']['total']} at {doc['market']['expiry_days']} days")
    print(f"thresholds  : Black reprice {doc['tolerances']['black_reprice']:g} of "
          f"max(|price|, 1); forward {FORWARD_TOLERANCE:g} relative")
    print()

    report = Report(doc["tolerances"]["black_reprice"])
    print("structure ...")
    check_structure(doc, report)
    print("the quoting rule ...")
    check_quoting_rule(doc, report)
    print("forwards, and every quote repriced by Black's formula ...")
    check_values(doc, report)
    print()

    for days in doc["market"]["expiry_days"]:
        rows = [row for row in quotes if row["expiry_days"] == days]
        if rows:
            print(f"  {days:4d} days: {len(rows):2d} quotes, strikes {rows[0]['strike']:g} "
                  f"to {rows[-1]['strike']:g}, forward {rows[0]['forward']!r}")
    print(f"  largest engine difference recorded: "
          f"{doc['tolerances']['largest_engine_difference']:.3e}")
    print()

    report.print_worst("worst deviation:", ("forward", "black reprice"))
    return report.conclude(
        f"PASS — {len(quotes)} quotes: every forward within {FORWARD_TOLERANCE:g}, every "
        f"price reproduced by Black's formula within {doc['tolerances']['black_reprice']:g}, "
        f"and the quoting rule holds."
    )


if __name__ == "__main__":
    sys.exit(main())
