"""What the golden verifiers share: the normal distribution, the closed form, the comparison
rule, the structural checks every file's rows must pass, and the report.

The verifiers are the check on the generators, so nothing here imports QuantLib, and nothing
here imports ``generator_common``, which does. A verifier run as
``uv run golden/<script>.py`` has ``golden/`` at the head of its import path.
"""

from __future__ import annotations

import math
from typing import Callable, Iterable

SQRT_2 = math.sqrt(2.0)
SQRT_2PI = math.sqrt(2.0 * math.pi)


def norm_cdf(x: float) -> float:
    """N(x) via erfc, as std::erfc gives the C++. Keeps the left tail, which N(-x) computed as
    1 - N(x) loses."""
    return 0.5 * math.erfc(-x / SQRT_2)


def norm_pdf(x: float) -> float:
    return math.exp(-0.5 * x * x) / SQRT_2PI


def black_scholes_merton(
    is_call: bool, s: float, k: float, sigma: float, r: float, q: float, t: float
) -> dict[str, float]:
    """Price and raw partial-derivative Greeks, in the units SCHEMA.md states.

    Black's formula on a forward is this one with the forward as ``s`` and ``q = r``:
    ``s e^{-qT}`` becomes ``F e^{-rT}``, and ``r - q`` leaves ``d1``.
    """
    sqrt_t = math.sqrt(t)
    std = sigma * sqrt_t
    d1 = (math.log(s / k) + (r - q + 0.5 * sigma * sigma) * t) / std
    d2 = d1 - std

    df_r = math.exp(-r * t)
    df_q = math.exp(-q * t)
    pdf_d1 = norm_pdf(d1)

    # w = +1 for a call, -1 for a put: every formula below is sign-symmetric in it.
    w = 1.0 if is_call else -1.0
    n_w_d1 = norm_cdf(w * d1)
    n_w_d2 = norm_cdf(w * d2)

    return {
        "price": w * (s * df_q * n_w_d1 - k * df_r * n_w_d2),
        "delta": w * df_q * n_w_d1,
        "gamma": df_q * pdf_d1 / (s * std),
        "vega": s * df_q * pdf_d1 * sqrt_t,
        "theta": (
            -s * df_q * pdf_d1 * sigma / (2.0 * sqrt_t)
            - w * r * k * df_r * n_w_d2
            + w * q * s * df_q * n_w_d1
        ),
        "rho": w * k * t * df_r * n_w_d2,
        "dividend_rho": -w * t * s * df_q * n_w_d1,
    }


def scaled_difference(actual: float, reference: float) -> float:
    """``|actual - reference| / max(|reference|, 1)``: relative above 1, absolute below.

    The comparison every golden file's tolerances are stated in.
    """
    return abs(actual - reference) / max(abs(reference), 1.0)


def check_rows(
    block: str,
    rows: Iterable[dict],
    fields: set[str],
    fail: Callable[[str], None],
    describe: Callable[[dict], str],
) -> None:
    """Every row carries exactly ``fields``, every number is finite, and
    ``expiry_years`` is exactly ``expiry_days / 365``."""
    for row in rows:
        if set(row) != fields:
            fail(f"{block}: field set mismatch at {describe(row)}")
            break
        for key, value in row.items():
            if isinstance(value, float) and not math.isfinite(value):
                fail(f"{block}: non-finite {key} at {describe(row)}")
        if row["expiry_years"] != row["expiry_days"] / 365.0:
            fail(f"{block}: expiry_years is not days/365 at {describe(row)}")


class Report:
    """Failures, and the worst deviation of each compared quantity and where it was."""

    def __init__(self, tolerance: float) -> None:
        self.tolerance = tolerance
        self.failures: list[str] = []
        self.worst: dict[str, tuple[float, str]] = {}

    def record(self, field: str, dev: float, where: str, tolerance: float | None = None) -> None:
        if field not in self.worst or dev > self.worst[field][0]:
            self.worst[field] = (dev, where)
        if dev > (self.tolerance if tolerance is None else tolerance):
            self.failures.append(f"{field} deviates by {dev:.3e} at {where}")

    def fail(self, message: str) -> None:
        self.failures.append(message)

    def print_worst(self, heading: str, fields: Iterable[str]) -> None:
        print(heading)
        for field in fields:
            if field in self.worst:
                dev, where = self.worst[field]
                print(f"  {field:16s} {dev:.3e}   {where}")
        print()

    def conclude(self, success: str) -> int:
        """Print the outcome; return the exit status, 0 on pass and 1 on failure."""
        if self.failures:
            print(f"FAIL — {len(self.failures)} problem(s):")
            for failure in self.failures[:40]:
                print(f"  {failure}")
            if len(self.failures) > 40:
                print(f"  ... and {len(self.failures) - 40} more")
            return 1
        print(success)
        return 0
