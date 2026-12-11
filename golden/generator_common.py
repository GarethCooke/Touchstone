"""What every QuantLib generator in ``golden/`` shares: the conventions and the writer.

A row of one golden file and a row of another with the same inputs describe the same
contract under the same calendar, because every generator takes its dates, its day count
and its curves from here. And every file is written the same way: a header of metadata, then
its blocks of rows, one row a line.

The generators import this module by name. A script run as ``uv run golden/<script>.py``
has ``golden/`` at the head of its import path, so nothing needs installing.
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

import QuantLib as ql

# --------------------------------------------------------------------------------------
# Fixed conventions
# --------------------------------------------------------------------------------------
# The evaluation date is fixed in source so that a file does not change when the clock
# does. Its absolute value is arbitrary and carries no meaning: every quantity is a function
# of the year fraction to expiry, not of the calendar.
EVALUATION_DATE = ql.Date(1, ql.January, 2026)

# Actual/365 Fixed with a null calendar. Expiries are whole numbers of days, so the year
# fraction QuantLib computes is exactly days / 365 -- no rounding sits between a grid's
# definition and the number the C++ will be handed.
DAY_COUNT = ql.Actual365Fixed()
CALENDAR = ql.NullCalendar()

OPTION_TYPES = [("call", ql.Option.Call), ("put", ql.Option.Put)]


def expiry_years(expiry_days: int) -> float:
    """The year fraction every file records: exactly ``expiry_days / 365``."""
    return expiry_days / 365.0


def require_days_over_365(expiry_days: int, time: float, what: str) -> None:
    """Stop unless QuantLib's ``what`` at ``expiry_days`` is exactly ``expiry_years``: the
    time every file records is then the time QuantLib priced or fitted at."""
    if time != expiry_years(expiry_days):
        raise SystemExit(
            f"QuantLib's {what} at {expiry_days} days is {time!r}, "
            f"not {expiry_years(expiry_days)!r}"
        )


def expiry_date(expiry_days: int) -> ql.Date:
    return EVALUATION_DATE + ql.Period(expiry_days, ql.Days)


def flat_curve(rate: float) -> ql.YieldTermStructureHandle:
    """A flat continuously compounded curve from the evaluation date."""
    return ql.YieldTermStructureHandle(ql.FlatForward(EVALUATION_DATE, rate, DAY_COUNT))


def black_scholes_merton_process(
    spot: float, vol: float, rate: float, dividend_yield: float
) -> ql.BlackScholesMertonProcess:
    vol_ts = ql.BlackVolTermStructureHandle(
        ql.BlackConstantVol(EVALUATION_DATE, CALENDAR, vol, DAY_COUNT)
    )
    return ql.BlackScholesMertonProcess(
        ql.QuoteHandle(ql.SimpleQuote(spot)), flat_curve(dividend_yield), flat_curve(rate), vol_ts
    )


def use_evaluation_date() -> None:
    ql.Settings.instance().evaluationDate = EVALUATION_DATE


def oracle_identity() -> dict:
    """The first keys of every file's ``oracle`` block: what produced the numbers."""
    return {"library": "QuantLib", "version": ql.__version__, "binding": "QuantLib-Python"}


def oracle_calendar() -> dict:
    """The last keys of the ``oracle`` block of every file that QuantLib priced on dates."""
    return {
        "day_count": "Actual/365 Fixed",
        "calendar": "NullCalendar",
        "evaluation_date": EVALUATION_DATE.ISO(),
    }


# --------------------------------------------------------------------------------------
# The writer
# --------------------------------------------------------------------------------------
def serialise(doc: dict, blocks: tuple[str, ...]) -> str:
    """Serialise with one row per line.

    ``json.dump`` with an indent would quadruple a file for no gain; without one it would
    put thousands of rows on a single line, and every regeneration would show as one changed
    line. One row per line means git diffs name the rows that moved. ``blocks`` names the
    keys that hold rows, in the order they are written, after everything else.
    """
    head = {k: v for k, v in doc.items() if k not in blocks}
    out = [json.dumps(head, indent=2)[:-2].rstrip()]  # drop the closing brace, keep the rest
    for key in blocks:
        out.append(',\n  "%s": [' % key)
        rows = ["    " + json.dumps(row, separators=(",", ":")) for row in doc[key]]
        out.append("\n" + ",\n".join(rows) + "\n  ]")
    out.append("\n}\n")
    return "".join(out)


def output_arguments(description: str | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument(
        "--stdout", action="store_true", help="write to stdout instead of the JSON file"
    )
    parser.add_argument(
        "--out", type=Path, default=None, help="write somewhere other than the committed file"
    )
    return parser.parse_args()


def write_output(text: str, args: argparse.Namespace, default: Path) -> Path | None:
    """Write ``text`` where the arguments say; return the path, or None for stdout.

    Always LF line endings, so the bytes are the same on every platform that computes the
    same numbers.
    """
    if args.stdout:
        sys.stdout.write(text)
        return None
    destination = args.out or default
    destination.write_text(text, encoding="utf-8", newline="\n")
    return destination
