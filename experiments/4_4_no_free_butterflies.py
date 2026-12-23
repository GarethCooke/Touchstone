"""No free butterflies -- the experiment behind page 4.4.

Serves page 4.4 (docs/quant-learn-index-v1.md): the distribution a smile
implies, the test that it is never negative, and what the wings may do.

A butterfly is one call bought at K - h, two sold at K and one bought at
K + h. It pays a tent: nothing outside the two outer strikes, h at K. It can
never pay less than nothing, so it can never be worth less than nothing. As h
shrinks its price over h^2 tends to the second derivative of the call's price
in strike, and that, undiscounted, is the probability density of the share
price at K. A smile that prices a butterfly below zero has a negative density.

For a slice written as total variance w against k = ln(K / F), Gatheral and
Jacquier (arXiv 1204.0646, equation 2.1) give that density in closed form:

    g(k) = (1 - k w' / (2w))^2 - (w'^2 / 4) (1 / w + 1 / 4) + w'' / 2
    p(k) = g(k) exp(-d_minus^2 / 2) / sqrt(2 pi w),  d_minus = -k / sqrt(w) - sqrt(w) / 2

p is the density of ln(S_T / F); p(k) / K is the density of S_T at K = F e^k.
The slice and its derivatives w' and w'' are page 4.2's, imported from
4_2_svi.py; the call's formula is page 2.9's, imported from 1_4_options.py and
used with the forward in place of the share price and no discounting.

  C1  The density is the butterfly. p(k) / K from the formula against the
      second difference in strike of closed-form option prices, on every
      slice here and on every slice of golden/svi_slice.json.
  C2  Adding up to 1 is not the test. On each of the three slices worked
      here, the one that passes and the two built to fail alike, the density
      totals 1 and its mean is the forward. What fails is its sign. With a
      wing at 2 or above the total is still 1, and the mean falls short of the
      forward by what a call at an endlessly high strike is worth.
  C3  The test two ways. The sign of g against the sign of a butterfly's
      price at every point of the scan, on slices that pass and slices built
      to fail.
  C4  Where the slices built to fail, fail. Each negative stretch and the
      least g, against the library's own scan in golden/svi-known-answers.json
      (the library's answers, not an independent oracle's). On Vogt's slice a
      call is worth more at a strike of 250 than at 230.
  C5  The wings. Far out, g tends to 1/4 - beta^2 / 16, where beta is the
      wing's slope: positive below 2, zero at 2, negative above. With a wing
      at 2 a call at an ever higher strike tends to half the forward, and
      above 2 to the whole of it, where it should tend to nothing. QuantLib
      accepts b (1 + |rho|) up to 4.
  C6  Below 2 is not enough. The base slice with b raised and the rest held:
      the density first goes negative with the steeper wing's slope near 1.15.
      A sharp corner alone does not do it. And the scan is a claim about its
      own points: a slice whose negative stretch lies between two of them.
  C7  On the generated market. QuantLib's fitted 365-day slice, read from
      golden/svi_fit.json: its least g on the range. Nothing is fitted here.
  D12 Fixtures for the demo: g and the density for the base slice and for
      each of 4.2's one-parameter changes, on 4.2's grid of k.

Run from the repository root:

    uv run experiments/4_4_no_free_butterflies.py [--quick]

Nothing here is random, so there is no seed. --quick is for the learn site's
build-time snippet check (I3), where there is no QuantLib and no golden/: it
asserts the claims that are arithmetic on the slices written out below and
writes NO JSON -- the committed result is the full run.
"""

from __future__ import annotations

import argparse
import importlib
import json
import sys
from math import erfc, exp, log, pi, sqrt
from pathlib import Path

import numpy as np

PAGE = "4.4"
HERE = Path(__file__).resolve().parent

# The slice is 4.2's and the option formula 2.9's, restated in 1.4's script. Neither is
# written again here. importlib, because a module whose name starts with a digit cannot be
# imported by a statement.
sys.path.insert(0, str(HERE))
_svi = importlib.import_module("4_2_svi")
_options = importlib.import_module("1_4_options")
total_variance, derivatives, five, years = _svi.total_variance, _svi.derivatives, _svi.five, _svi.years
read_golden, scaled_difference, golden_section = _svi.read_golden, _svi.scaled_difference, _svi.golden_section
black_scholes, strategy_payoff = _options.black_scholes, _options.strategy_payoff

BASE = _svi.BASE
# The slices built to fail, as golden/svi_slice.json has them. The full run holds each to the file.
VOGT = {"label": "vogt", "a": -0.0410, "b": 0.1331, "rho": 0.3060, "m": 0.3586, "sigma": 0.4153, "expiry_days": 365}
NEAR = {"label": "fails-near-the-money", "a": 0.002, "b": 0.3, "rho": 0.0, "m": 0.0, "sigma": 0.01, "expiry_days": 365}
WING_SLICES = [
    {"label": "wing-slope-2", "a": 0.02, "b": 1.25, "rho": 0.6, "m": 0.0, "sigma": 0.2, "expiry_days": 365},
    {"label": "wing-slope-3", "a": 0.02, "b": 2.0, "rho": 0.5, "m": 0.0, "sigma": 0.2, "expiry_days": 365},
    {"label": "wing-slope-4", "a": 0.02, "b": 2.5, "rho": 0.6, "m": 0.0, "sigma": 0.2, "expiry_days": 365},
]
WORKED = [BASE, VOGT, NEAR]                      # the three the page works on
WRITTEN_OUT = WORKED + WING_SLICES
BEYOND_QUANTLIB = {"label": "b (1 + |rho|) of 4.5", "a": 0.02, "b": 3.0, "rho": 0.5, "m": 0.0, "sigma": 0.2, "expiry_days": 365}

MARKET = _svi.MARKET                             # spot 100, rate 5%, one year: the forward is 100 e^0.05
FORWARD = MARKET["spot"] * exp(MARKET["rate"] * MARKET["expiry_days"] / 365.0)

# The scan, as the library's butterfly_test runs it by default, and the library's wing bound.
SCAN = {"low": -2.5, "high": 2.5, "points": 2001}
WING_BOUND = 2.0
VERDICTS = ("wingTooSteep", "negativeDensity", "noneFound")   # as the library's module names them

# C1 and C3: a butterfly's outer strikes, as a fraction of its middle strike, and how close
# the two densities must be, as a fraction of the slice's peak density.
STRIKE_STEP = 1e-4
DENSITY_TOLERANCE = 1e-4
# C3: a butterfly's sign is compared only where the density is this many times larger than
# what rounding can do to a second difference of three prices.
ROUNDING_MARGIN = 100.0

BY_HAND = {"skew-365d": (0.0, -0.5), "vogt": (0.0, 0.88), "fails-near-the-money": (0.0, 0.035)}   # the k at which g is set out term by term
BUTTERFLY_STRIKES = (80.0, 105.0, 130.0)         # where the base slice's butterflies are tabled
BUTTERFLY_WIDTHS = (10.0, 5.0, 1.0, 0.1, 0.01)   # h, in the share's currency
VOGT_STRIKES = (200.0, 230.0, 250.0, 300.0, 370.0)
FAR_K = (10.0, 100.0, 1000.0, 10000.0)           # how far out g is read, from m, on each side
FAR_CALL_K = (2.5, 10.0, 40.0, 160.0, 600.0)     # the k of the high strikes at which a call is valued
B_RAISED = (0.045, 0.09, 0.18, 0.36, 0.72, 1.0)
SIGMA_SHRUNK = (0.18, 0.09, 0.02, 0.005)
CURVE_GRIDS = {"skew-365d": (-1.5, 1.5, 201), "vogt": (-1.5, 1.5, 201), "fails-near-the-money": (-0.4, 0.4, 321)}


# --- the density a slice implies -----------------------------------------------------------


def butterfly_from(k, w, slope, curvature):
    """Gatheral and Jacquier's g (their equation 2.1) at k, from total variance, its slope and
    its curvature there: the density's sign is its sign. Any smile has these three numbers."""
    return (1.0 - k * slope / (2.0 * w)) ** 2 - (slope * slope / 4.0) * (1.0 / w + 0.25) + curvature / 2.0


def butterfly_function(k, a, b, rho, m, sigma):
    """g on a slice."""
    return butterfly_from(k, total_variance(k, a, b, rho, m, sigma), *derivatives(k, a, b, rho, m, sigma))


def d_plus_minus(k, w):
    """Black's d+ and d- at k, for a total variance of w."""
    root = np.sqrt(w)
    return -k / root + root / 2.0, -k / root - root / 2.0


def density_from(k, w, g):
    """The density of ln(S_T / F) at k, from total variance and g there."""
    _, d_minus = d_plus_minus(k, w)
    return g * np.exp(-0.5 * d_minus * d_minus) / np.sqrt(2.0 * pi * w)


def density(k, **p):
    """The density of ln(S_T / F) at k on a slice. Over K it is the density of S_T at K = F e^k."""
    return density_from(k, total_variance(k, **p), butterfly_function(k, **p))


def terms(k: float, p: dict) -> dict:
    """g at one k with everything that goes into it, for working it by hand."""
    w = float(total_variance(k, **p))
    slope, curvature = (float(x) for x in derivatives(k, **p))
    first, second, third = (1.0 - k * slope / (2.0 * w)) ** 2, (slope * slope / 4.0) * (1.0 / w + 0.25), curvature / 2.0
    return {"k": k, "strike": strike(k), "w": w, "slope": slope, "curvature": curvature, "first_term": first,
            "second_term": second, "third_term": third, "g": first - second + third,
            "d_minus": float(d_plus_minus(k, w)[1]), "density": float(density(k, **p)),
            "density_of_the_share": float(density(k, **p)) / strike(k)}


def stock_weighted_density(k, **p):
    """density(k) e^k, written with d+ so that nothing overflows: k - d-^2 / 2 = -d+^2 / 2."""
    w = total_variance(k, **p)
    d_plus, _ = d_plus_minus(k, w)
    return butterfly_function(k, **p) * np.exp(-0.5 * d_plus * d_plus) / np.sqrt(2.0 * pi * w)


def option(kind: str, K: float, p: dict) -> float:
    """An undiscounted call or put at K on the slice: 2.9's formula at the forward, rate zero.

    The price depends on the volatility and the expiry only through total variance, so the
    expiry handed over is 1 and the volatility is sqrt(w).
    """
    return black_scholes(FORWARD, K, 0.0, sqrt(float(total_variance(log(K / FORWARD), **p))), 1.0)[kind]


def butterfly(K: float, h: float, p: dict) -> float:
    """One option bought at K - h and one at K + h, two sold at K: what it costs, undiscounted.

    Calls above the forward and puts below. By put-call parity the two butterflies cost the
    same; the out-of-the-money option is the smaller number to take differences of.
    """
    kind = "call" if K >= FORWARD else "put"
    return option(kind, K - h, p) - 2.0 * option(kind, K, p) + option(kind, K + h, p)


def butterfly_legs(K: float, h: float, p: dict) -> list[dict]:
    """The same position in calls, as 1.4's strategy functions take it."""
    return [{"kind": "call", "strike": strike, "quantity": quantity, "premium": option("call", strike, p)}
            for strike, quantity in ((K - h, 1), (K, -2), (K + h, 1))]


def normal_tail(x: float) -> float:
    """The cumulative normal, right in its far lower tail.

    1.4's cumulative_normal is 0.5 (1 + erf): right to 1e-16 of 1, which is no use for a
    probability of 1e-40 that is then multiplied by a strike of 1e40. Only C5's calls at very
    high strikes need this; `far_strikes` holds the two to each other where both are sound.
    """
    return 0.5 * erfc(-x / sqrt(2.0))


def call_over_forward_at(k: float, w: float) -> float:
    """An undiscounted call at K = F e^k, over F, where total variance is w: N(d+) - e^k N(d-)."""
    d_plus, d_minus = d_plus_minus(k, w)
    tail = normal_tail(d_minus)
    return normal_tail(d_plus) - (exp(k + log(tail)) if tail > 0.0 else 0.0)


def call_over_forward(k: float, p: dict) -> float:
    """The same on a slice."""
    return call_over_forward_at(k, float(total_variance(k, **p)))


# --- the scan ------------------------------------------------------------------------------


def scan_points() -> np.ndarray:
    return np.linspace(SCAN["low"], SCAN["high"], SCAN["points"])


def scan_step() -> float:
    return (SCAN["high"] - SCAN["low"]) / (SCAN["points"] - 1)


def crossing(f, below: float, above: float) -> float:
    """Where f changes sign between two k, by bisection."""
    sign_below = f(below) < 0.0
    for _ in range(200):
        middle = 0.5 * (below + above)
        if (f(middle) < 0.0) == sign_below:
            below = middle
        else:
            above = middle
    return 0.5 * (below + above)


def negative_stretches(f, k: np.ndarray, values: np.ndarray) -> list[dict]:
    """Each run of the points k at which `values`, which is f there, is below zero, in
    ascending k, with each end found on f between two points or marked as the range's."""
    negative = values < 0.0
    stretches, i = [], 0
    while i < len(k):
        if not negative[i]:
            i += 1
            continue
        j = i
        while j + 1 < len(k) and negative[j + 1]:
            j += 1
        stretches.append({
            "lower": float(k[0]) if i == 0 else crossing(f, float(k[i - 1]), float(k[i])),
            "upper": float(k[-1]) if j == len(k) - 1 else crossing(f, float(k[j]), float(k[j + 1])),
            "lower_is_range_end": i == 0, "upper_is_range_end": j == len(k) - 1})
        i = j + 1
    return stretches


def wing_slopes(a, b, rho, m, sigma) -> dict:
    """Each wing's slope of total variance against |k|. 4.2 has the left one with its sign."""
    return {"left": b * (1.0 - rho), "right": b * (1.0 + rho)}


def scan_of(g_of, slopes: dict) -> dict:
    """A smile's g at the scan's points: the least and where, each negative stretch, the wings,
    a verdict. `g_of` is the smile's g as a function of k and `slopes` its two wings' slopes.

    The claim is bounded: 'noneFound' says no scanned point has a negative g, and no more.
    """
    k = scan_points()
    g = g_of(k)
    stretches = negative_stretches(g_of, k, g)
    too_steep = {side: slope >= WING_BOUND for side, slope in slopes.items()}
    lowest = int(np.argmin(g))
    verdict = VERDICTS[0] if any(too_steep.values()) else VERDICTS[1] if stretches else VERDICTS[2]
    return {"least_g": float(g[lowest]), "least_g_at": float(k[lowest]), "negative_stretches": stretches,
            "left_wing_slope": slopes["left"], "right_wing_slope": slopes["right"],
            "left_wing_too_steep": too_steep["left"], "right_wing_too_steep": too_steep["right"],
            "verdict": verdict}


def scan(p: dict) -> dict:
    """The scan of a slice."""
    return scan_of(lambda k: butterfly_function(k, **p), wing_slopes(**p))


def strike(k: float) -> float:
    return FORWARD * exp(k)


def in_strikes(report: dict) -> list[dict]:
    """A scan's negative stretches as strikes at the market's forward."""
    return [{"lower": strike(s["lower"]), "upper": strike(s["upper"])} for s in report["negative_stretches"]]


# --- C1 and C3: the formula against butterflies of closed-form prices --------------------------


def against_butterflies(p: dict) -> dict:
    """At every point of the scan: p(k) / K against a butterfly's price over h^2, and the sign
    of g against the sign of that price.

    Each price is right to about 1.1e-16 of the forward plus the strike, so a butterfly
    over h^2 is uncertain by four times that over h^2. Where the density is not
    ROUNDING_MARGIN times larger than that, the second difference cannot tell its sign; and
    within a scan step of a stretch's end the two may fairly differ. Both are left out of the
    sign count, and counted.
    """
    k = scan_points()
    strikes = FORWARD * np.exp(k)
    formula = density(k, **p) / strikes
    priced = np.array([butterfly(K, STRIKE_STEP * K, p) / (STRIKE_STEP * K) ** 2 for K in strikes])
    peak = float(np.max(np.abs(formula)))
    ends = [end for s in scan(p)["negative_stretches"]
            for end, at_range_end in ((s["lower"], s["lower_is_range_end"]), (s["upper"], s["upper_is_range_end"]))
            if not at_range_end]
    rounding = 4.0 * 0.5 * np.finfo(float).eps * (FORWARD + strikes) / (STRIKE_STEP * strikes) ** 2
    too_small = np.abs(formula) < ROUNDING_MARGIN * rounding
    near_an_end = np.array([any(abs(x - end) < scan_step() for end in ends) for x in k])
    compared = ~too_small & ~near_an_end
    return {"peak_density_of_the_share": peak, "at_strike": float(strikes[int(np.argmax(np.abs(formula)))]),
            "largest_difference_over_peak": float(np.max(np.abs(formula - priced)) / peak),
            "points": int(len(k)), "left_out_as_too_small": int(np.sum(too_small)),
            "left_out_beside_a_stretch_end": int(np.sum(near_an_end & ~too_small)),
            "signs_compared": int(np.sum(compared)),
            "signs_that_differ": int(np.sum((formula[compared] < 0.0) != (priced[compared] < 0.0))),
            "negative_among_those_compared": int(np.sum(formula[compared] < 0.0))}


def base_butterflies(p: dict) -> dict:
    """What a butterfly pays and costs on the base slice, and its price closing on the density."""
    def payoff_range(K: float, h: float) -> dict:
        legs = butterfly_legs(K, h, p)
        payoffs = [strategy_payoff(legs, S) for S in np.linspace(K - 2.0 * h, K + 2.0 * h, 401)]
        return {"least": float(min(payoffs)), "most": float(max(payoffs)), "at_the_middle_strike": strategy_payoff(legs, K)}

    rows = []
    for K in BUTTERFLY_STRIKES:
        exact = float(density(log(K / FORWARD), **p)) / K
        rows.append({"strike": K, "density_of_the_share": exact,
                     "widths": [{"h": h, "price": butterfly(K, h, p), "price_over_h_squared": butterfly(K, h, p) / (h * h)}
                                for h in BUTTERFLY_WIDTHS]})
    discount = exp(-MARKET["rate"] * MARKET["expiry_days"] / 365.0)
    one_wide = butterfly(105.0, 1.0, p)
    return {"forward": FORWARD, "payoff_104_105_106": payoff_range(105.0, 1.0), "rows": rows,
            "price_104_105_106_undiscounted": one_wide, "discount_factor": discount,
            "price_104_105_106_today": discount * one_wide}


# --- C2: a density that adds up -----------------------------------------------------------------


def moments(p: dict, reach: float) -> dict:
    """The density's total and the mean of S_T / F, over k from -reach to reach."""
    k = np.concatenate([np.linspace(-reach, -3.0, int((reach - 3.0) * 1000) + 1)[:-1],
                        np.linspace(-3.0, 3.0, 600001),
                        np.linspace(3.0, reach, int((reach - 3.0) * 1000) + 1)[1:]])
    values = density(k, **p)
    return {"reach": reach, "total": float(np.trapezoid(values, k)),
            "mean_over_forward": float(np.trapezoid(stock_weighted_density(k, **p), k)),
            "negative_part": float(np.trapezoid(np.minimum(values, 0.0), k))}


def tail_probability(K: float, p: dict) -> dict:
    """The chance of finishing above K two ways: minus the call's slope in strike, and the
    density added up from K outwards."""
    h = STRIKE_STEP * K
    k = np.linspace(log(K / FORWARD), 60.0, 2000001)
    return {"strike": K, "minus_the_calls_slope": -(option("call", K + h, p) - option("call", K - h, p)) / (2.0 * h),
            "density_added_up_above": float(np.trapezoid(density(k, **p), k))}


# --- C4: Vogt's calls ------------------------------------------------------------------------------


def vogt_calls(p: dict) -> dict:
    calls = [{"strike": K, "call": option("call", K, p)} for K in VOGT_STRIKES]
    highest = golden_section(lambda K: -option("call", K, p), 230.0, 370.0)
    lowest = golden_section(lambda K: option("call", K, p), 150.0, 230.0)
    spread = [{"kind": "call", "strike": 230.0, "quantity": 1, "premium": option("call", 230.0, p)},
              {"kind": "call", "strike": 250.0, "quantity": -1, "premium": option("call", 250.0, p)}]
    payoffs = [strategy_payoff(spread, S) for S in np.linspace(0.0, 500.0, 2001)]
    return {"forward": FORWARD, "calls": calls,
            "curve": [{"strike": float(K), "call": option("call", float(K), p)} for K in range(150, 451, 5)],
            "call_is_lowest_at_strike": lowest, "call_there": option("call", lowest, p),
            "call_is_highest_at_strike": highest, "where_it_is": option("call", highest, p),
            "buy_230_sell_250": {"cost": _options.strategy_cost(spread), "least_payoff": float(min(payoffs)),
                                 "most_payoff": float(max(payoffs))},
            "chance_of_finishing_above": [tail_probability(K, p) for K in (150.0, 230.0, 240.0)]}


# --- C5: the wings ------------------------------------------------------------------------------------


def wing_limit(slope: float) -> float:
    """What g tends to in a wing whose total variance has this slope against |k|."""
    return 0.25 - slope * slope / 16.0


def far_out(slice_: dict) -> dict:
    p = five(slice_)
    slopes = wing_slopes(**p)
    sides = {}
    for side, sign in (("left", -1.0), ("right", 1.0)):
        limit = wing_limit(slopes[side])
        sides[side] = {"slope": slopes[side], "limit_of_g": limit,
                       "g": [{"k": p["m"] + sign * x, "g": float(butterfly_function(p["m"] + sign * x, **p)),
                              "gap": float(butterfly_function(p["m"] + sign * x, **p)) - limit} for x in FAR_K]}
    return {"label": slice_["label"], **sides,
            "call_over_forward": [{"k": k, "call_over_forward": call_over_forward(k, p),
                                   "d_plus": float(d_plus_minus(k, float(total_variance(k, **p)))[0])} for k in FAR_CALL_K]}


def far_strikes() -> dict:
    """The tail-safe call against 2.9's formula at ordinary strikes, on the six slices."""
    worst = max(abs(call_over_forward(float(k), five(s)) - option("call", strike(float(k)), five(s)) / FORWARD)
                for s in WRITTEN_OUT for k in _svi.GRID)
    return {"largest_difference_from_2_9s_formula_over_forward": worst, "at_k": _svi.GRID.tolist()[::10]}


def quantlib_accepts(ql, slice_generator) -> list[dict]:
    rows = []
    for s in WING_SLICES + [BEYOND_QUANTLIB]:
        p = five(s)
        row = {"label": s["label"], "b_times_1_plus_abs_rho": p["b"] * (1.0 + abs(p["rho"])),
               **{side + "_wing_slope": slope for side, slope in wing_slopes(**p).items()}}
        try:
            section = ql.SviSmileSection(years(s), FORWARD, slice_generator.quantlib_svi_parameters(**p))
            row.update(quantlib="valued", vol_at_the_forward=section.volatility(FORWARD),
                       this_scripts_vol_at_the_forward=sqrt(float(total_variance(0.0, **p)) / years(s)))
        except RuntimeError as refusal:
            row.update(quantlib="refused", message=str(refusal))
        rows.append(row)
    return rows


# --- C6: below 2 is not enough, and what the scan can miss --------------------------------------------------


def least_between_points(p: dict) -> dict:
    """The least g near the scan's own least, looked for between its points."""
    at = scan(p)["least_g_at"]
    k = golden_section(lambda x: float(butterfly_function(x, **p)), at - scan_step(), at + scan_step())
    return {"k": k, "g": float(butterfly_function(k, **p))}


def first_failing_b(base: dict, fails) -> float:
    """The least b, the rest held, at which `fails` says the slice has a negative g."""
    low, high = B_RAISED[-3], B_RAISED[-2]
    for _ in range(60):
        middle = 0.5 * (low + high)
        low, high = (low, middle) if fails({**base, "b": middle}) else (middle, high)
    return high


def below_two(base: dict) -> dict:
    p = five(base)

    def row(q: dict) -> dict:
        report = scan(q)
        return {"b": q["b"], "sigma": q["sigma"], "least_g": report["least_g"], "least_g_at": report["least_g_at"],
                "steeper_wing_slope": max(report["left_wing_slope"], report["right_wing_slope"]), "verdict": report["verdict"]}

    by_scan = first_failing_b(p, lambda q: scan(q)["least_g"] < 0.0)
    between = first_failing_b(p, lambda q: least_between_points(q)["g"] < 0.0)
    missed = {**p, "b": 0.5 * (by_scan + between)}
    return {"b_raised": [row({**p, "b": b}) for b in B_RAISED],
            "sigma_shrunk": [row({**p, "sigma": sigma}) for sigma in SIGMA_SHRUNK],
            "first_b_the_scan_fails": by_scan, "steeper_wing_slope_there": by_scan * (1.0 - p["rho"]),
            "first_b_that_fails_between_points": between,
            "a_slice_the_scan_passes": {"b": missed["b"], "scan": row(missed), "between_points": least_between_points(missed)},
            "scan_step_in_k": scan_step(), "scan_step_as_a_fraction_of_strike": exp(scan_step()) - 1.0}


# --- curves and fixtures ----------------------------------------------------------------------------------


def curve(slice_: dict, k: np.ndarray) -> dict:
    p = five(slice_)
    return {"k": k.tolist(), "vol": np.sqrt(total_variance(k, **p) / years(slice_)).tolist(),
            "g": butterfly_function(k, **p).tolist(), "density": density(k, **p).tolist()}


def d12_fixtures(base: dict) -> dict:
    """g, the density of ln(S_T / F) and the density of S_T, for the base slice and each of
    4.2's one-parameter changes, on 4.2's grid."""
    p, k = five(base), _svi.GRID
    strikes = FORWARD * np.exp(k)

    def row(q: dict) -> dict:
        return {**q, "g": butterfly_function(k, **q).tolist(), "density": density(k, **q).tolist(),
                "density_of_the_share": (density(k, **q) / strikes).tolist(), "verdict": scan(q)["verdict"]}

    return {"forward": FORWARD, "k": k.tolist(), "strike": strikes.tolist(), "base": row(p),
            "variations": [{"label": v["label"], **row({**p, v["parameter"]: v["value"]})} for v in _svi.VARIATIONS]}


# --- the reference files ------------------------------------------------------------------------------------


def reference_slices() -> dict:
    """C1 and C3 on every slice of golden/svi_slice.json, and the slices written out here held
    to it. Each slice's strikes are taken at the market's forward, since g and the density in
    k do not depend on the forward; so `tiny-forward` and `large-forward`, which have the
    base slice's five numbers, repeat its row."""
    doc = read_golden("svi_slice.json")
    in_file = {s["label"]: s for s in doc["slices"] + doc["edge_slices"]}
    rows = []
    for label, s in in_file.items():
        report = against_butterflies(five(s))
        rows.append({"label": label, "verdict": scan(five(s))["verdict"],
                     **{key: report[key] for key in ("largest_difference_over_peak", "signs_compared", "signs_that_differ",
                                                     "left_out_as_too_small", "left_out_beside_a_stretch_end")}})
    return {"file": "golden/svi_slice.json", "slices": len(in_file), "rows": rows,
            "written_out_slices_are_the_files": all(
                all(in_file[s["label"]][key] == s[key] for key in s) for s in WRITTEN_OUT)}


def known_answers() -> dict:
    """C4: this script's scan against the library's own, entry by entry."""
    doc, slices = read_golden("svi-known-answers.json"), read_golden("svi_slice.json")
    in_file = {s["label"]: s for s in slices["slices"] + slices["edge_slices"]}
    numbers = locations = 0.0
    exact, stretches = True, 0
    for entry in doc["butterfly_scans"]:
        for label in entry["labels"]:
            mine = scan(five(in_file[label]))
            exact = exact and mine["verdict"] == entry["verdict"] and all(
                mine[key] == entry[key] for key in ("left_wing_too_steep", "right_wing_too_steep"))
            exact = exact and len(mine["negative_stretches"]) == len(entry["negative_stretches"])
            for key in ("least_g", "left_wing_slope", "right_wing_slope"):
                numbers = max(numbers, scaled_difference(mine[key], entry[key]))
            locations = max(locations, abs(mine["least_g_at"] - entry["least_g_at"]))
            for own, theirs in zip(mine["negative_stretches"], entry["negative_stretches"]):
                stretches += 1
                exact = exact and all(own[key] == theirs[key] for key in ("lower_is_range_end", "upper_is_range_end"))
                numbers = max(numbers, *(scaled_difference(own[key], theirs[key]) for key in ("lower", "upper")))
    return {"file": "golden/svi-known-answers.json", "what_it_is": "the library's own scan results, not an independent oracle's",
            "entries": len(doc["butterfly_scans"]), "slices": sum(len(e["labels"]) for e in doc["butterfly_scans"]),
            "stretches": stretches, "largest_difference_in_a_number": numbers, "tolerance": doc["known_answer_tolerance"],
            "largest_difference_in_where_g_is_least": locations, "location_tolerance": doc["location_tolerance"],
            "verdicts_and_flags_the_same": exact}


def on_the_market() -> dict:
    """C7: QuantLib's fitted slice at the market's one-year expiry. Read, not fitted."""
    fit = read_golden("svi_fit.json")
    fitted = next(s for s in fit["slices"] if s["expiry_days"] == MARKET["expiry_days"])
    return {"file": "golden/svi_fit.json", "expiry_days": fitted["expiry_days"], **five(fitted), **scan(five(fitted)),
            "least_g_at_strike": strike(scan(five(fitted))["least_g_at"])}


# --- run -----------------------------------------------------------------------------------------------


def worked(slice_: dict) -> dict:
    p, report = five(slice_), scan(five(slice_))
    low, high, points = CURVE_GRIDS[slice_["label"]]
    return {**slice_, "g_at_the_forward": float(butterfly_function(0.0, **p)), "scan": report,
            "by_hand": [terms(k, p) for k in BY_HAND[slice_["label"]]],
            "negative_stretches_in_strikes": in_strikes(report), "against_butterflies": against_butterflies(p),
            "moments": moments(p, 60.0), "curve": curve(slice_, np.linspace(low, high, points))}


def run(params: dict) -> tuple[dict, dict]:
    res = {
        "forward": FORWARD,
        "worked": [worked(s) for s in WORKED],
        "butterflies_on_the_base_slice": base_butterflies(five(BASE)),
        "chance_of_finishing_above_on_the_base_slice": [tail_probability(K, five(BASE)) for K in BUTTERFLY_STRIKES],
        "vogt": vogt_calls(five(VOGT)),
        "wings": {"slices": [far_out(s) for s in WRITTEN_OUT], "far_strikes": far_strikes(),
                  "wing_slices": [{"label": s["label"], "scan": scan(five(s)), "against_butterflies": against_butterflies(five(s)),
                                   "moments": [moments(five(s), reach) for reach in (60.0, 600.0)]} for s in WING_SLICES]},
        "below_two": below_two(BASE),
        "d12": d12_fixtures(BASE),
    }
    environment = {"numpy": np.__version__}
    if not params["quick"]:
        import QuantLib as ql

        sys.path.insert(0, str(_svi.GOLDEN))     # the generators import their shared module by name
        slice_generator = importlib.import_module("generate_svi_slice")
        environment["quantlib"] = ql.__version__
        res["reference_slices"] = reference_slices()
        res["known_answers"] = known_answers()
        res["wings"]["quantlib"] = quantlib_accepts(ql, slice_generator)
        res["market"] = on_the_market()
    return res, environment


# --- checks ----------------------------------------------------------------------------------------------


def build_checks(res: dict, params: dict) -> list[dict]:
    checks = []

    def add(claim, measured, expected, tol, mode="abs"):
        error = abs(measured - expected) / (abs(expected) if mode == "rel" else 1.0)
        checks.append({"claim": claim, "measured": float(measured), "expected": float(expected),
                       "tolerance": float(tol), "mode": mode, "pass": bool(error <= tol)})

    def truth(claim, ok):
        checks.append({"claim": claim, "measured": float(bool(ok)), "expected": 1.0, "tolerance": 0.0,
                       "mode": "abs", "pass": bool(ok)})

    base, vogt, near = res["worked"]
    wing_slices = res["wings"]["wing_slices"]

    # The butterfly itself, on the base slice.
    flies = res["butterflies_on_the_base_slice"]
    add("the forward is 100 e^0.05 = 105.127", flies["forward"], 105.127, 5e-4)
    add("a butterfly at 104, 105 and 106 never pays less than nothing", flies["payoff_104_105_106"]["least"], 0.0, 0.0)
    add("and never more than 1, which it pays at 105", flies["payoff_104_105_106"]["most"], 1.0, 1e-12)
    add("its price, undiscounted, is 0.02012", flies["price_104_105_106_undiscounted"], 0.02012, 5e-6)
    add("and today 0.01914", flies["price_104_105_106_today"], 0.01914, 5e-6)
    middle = next(row for row in flies["rows"] if row["strike"] == 105.0)
    add("C1 the density of the share price at 105 is 0.020123", middle["density_of_the_share"], 0.020123, 5e-7)
    for row, quoted in zip(flies["rows"], (0.007789, 0.020123, 0.009863)):
        gaps = [abs(width["price_over_h_squared"] - row["density_of_the_share"]) for width in row["widths"]]
        add(f"C1 at {row['strike']:g} the density is {quoted}", row["density_of_the_share"], quoted, 5e-7)
        truth(f"C1 at {row['strike']:g} a butterfly's price over h squared closes on it as h goes from 10 to 0.1",
              gaps[0] > gaps[1] > gaps[2] > gaps[3])
        add(f"C1 at {row['strike']:g} and is it to six figures at h = 0.01", row["widths"][-1]["price_over_h_squared"],
            row["density_of_the_share"], 1e-6, "rel")
    for row in res["chance_of_finishing_above_on_the_base_slice"]:
        add(f"the chance of finishing above {row['strike']:g}, as minus the call's slope, is the density added up above it",
            row["minus_the_calls_slope"], row["density_added_up_above"], 1e-7)

    # C1 and C3 on the six slices written out here.
    for entry in res["worked"] + wing_slices:
        label, report = entry.get("label"), entry["against_butterflies"]
        add(f"C1 {label}: the formula's density is the butterfly's, as a fraction of the peak",
            report["largest_difference_over_peak"], 0.0, DENSITY_TOLERANCE)
        add(f"C3 {label}: the sign of g is the sign of a butterfly's price at every point compared",
            report["signs_that_differ"], 0, 0)
        truth(f"C3 {label}: and more than a thousand of the scan's 2,001 points are compared", report["signs_compared"] > 1000)
    truth("C3 the base slice has no negative point among those compared", base["against_butterflies"]["negative_among_those_compared"] == 0)
    truth("C3 Vogt's slice and the one that fails near the forward each have more than a hundred",
          min(vogt["against_butterflies"]["negative_among_those_compared"],
              near["against_butterflies"]["negative_among_those_compared"]) > 100)

    # C2 adding up.
    for entry in res["worked"]:
        add(f"C2 {entry['label']}: the density totals 1", entry["moments"]["total"], 1.0, 1e-9)
        add(f"C2 {entry['label']}: and its mean is the forward", entry["moments"]["mean_over_forward"], 1.0, 1e-9)
    add("C2 the base slice's density has no negative part", base["moments"]["negative_part"], 0.0, 0.0)
    add("C2 Vogt's has -0.0000428 of probability", vogt["moments"]["negative_part"], -0.0000428, 5e-8)
    add("C2 and the one that fails near the forward -0.3778", near["moments"]["negative_part"], -0.3778, 5e-5)
    for entry, mean in zip(wing_slices, (0.511, 0.0, 0.0)):
        short, far = entry["moments"]
        add(f"C2 {entry['label']}: the density still totals 1, added up to k = 600", far["total"], 1.0, 1e-8)
        add(f"C2 {entry['label']}: and its mean over the forward is {mean:g}", far["mean_over_forward"], mean, 5e-4)
        call = next(row["call_over_forward"] for row in next(s for s in res["wings"]["slices"] if s["label"] == entry["label"])["call_over_forward"] if row["k"] == far["reach"])
        add(f"C2 {entry['label']}: which is 1 less a call at the far strike, over the forward", far["mean_over_forward"] + call, 1.0, 1e-4)

    # C4 where they fail.
    add("C4 the base slice's g at the forward is 1.00297", base["g_at_the_forward"], 1.00297, 5e-6)
    add("C4 its least g on the range is 0.31714", base["scan"]["least_g"], 0.31714, 5e-6)
    add("C4 at the range's lower end, k = -2.5", base["scan"]["least_g_at"], -2.5, 1e-12)
    truth("C4 so the scan finds nothing on the base slice", base["scan"]["verdict"] == "noneFound")
    add("C4 Vogt's least g is -0.03286", vogt["scan"]["least_g"], -0.03286, 5e-6)
    add("C4 at k = 0.88", vogt["scan"]["least_g_at"], 0.88, 1e-12)
    stretch = vogt["scan"]["negative_stretches"]
    truth("C4 Vogt's slice has one negative stretch", len(stretch) == 1)
    add("C4 from k = 0.6424", stretch[0]["lower"], 0.6424, 5e-5)
    add("C4 to k = 1.2569", stretch[0]["upper"], 1.2569, 5e-5)
    add("C4 which is strikes from 199.85", vogt["negative_stretches_in_strikes"][0]["lower"], 199.85, 5e-3)
    add("C4 to 369.48", vogt["negative_stretches_in_strikes"][0]["upper"], 369.48, 5e-3)
    truth("C4 with both of Vogt's wings far below 2", max(vogt["scan"]["left_wing_slope"], vogt["scan"]["right_wing_slope"]) < 0.2)
    add("C4 Vogt's g at the forward is 1.03865", vogt["g_at_the_forward"], 1.03865, 5e-6)
    calls = {row["strike"]: row["call"] for row in res["vogt"]["calls"]}
    for K, quoted in zip(VOGT_STRIKES, (0.00334, 0.00414, 0.00442, 0.00441, 0.00370)):
        add(f"C4 Vogt's call at {K:g} is {quoted}", calls[K], quoted, 5e-6)
    truth("C4 so the call at 250 is worth more than the call at 230", calls[250.0] > calls[230.0])
    spread = res["vogt"]["buy_230_sell_250"]
    add("C4 buying the 230 and selling the 250 brings in 0.00028", spread["cost"], -0.00028, 5e-6)
    add("C4 and never pays less than nothing", spread["least_payoff"], 0.0, 0.0)
    add("C4 nor more than 20", spread["most_payoff"], 20.0, 0.0)
    add("C4 Vogt's call is highest at a strike of 272.3", res["vogt"]["call_is_highest_at_strike"], 272.3, 0.05)
    add("C4 having risen from its lowest at a strike of 173.8", res["vogt"]["call_is_lowest_at_strike"], 173.8, 0.05)
    truth("C4 so it rises with its strike for nearly a hundred points of strike",
          res["vogt"]["where_it_is"] > res["vogt"]["call_there"] and res["vogt"]["call_is_highest_at_strike"] - res["vogt"]["call_is_lowest_at_strike"] > 95.0)
    above = {row["strike"]: row for row in res["vogt"]["chance_of_finishing_above"]}
    truth("C4 so the chance of finishing above 240 comes out negative", above[240.0]["minus_the_calls_slope"] < 0.0)
    add("C4 at -0.000014", above[240.0]["minus_the_calls_slope"], -0.000014, 5e-7)
    add("C4 which is the density added up above 240", above[240.0]["minus_the_calls_slope"], above[240.0]["density_added_up_above"], 1e-9)
    add("C4 the slice that fails near the forward has g = 16 at the forward", near["g_at_the_forward"], 16.0, 1e-9)
    add("C4 and a least g of -0.93299", near["scan"]["least_g"], -0.93299, 5e-6)
    near_stretches = near["scan"]["negative_stretches"]
    truth("C4 in two stretches, one each side of the forward", len(near_stretches) == 2 and near_stretches[0]["upper"] < 0.0 < near_stretches[1]["lower"])
    add("C4 the upper one from k = 0.0186", near_stretches[1]["lower"], 0.0186, 5e-5)
    add("C4 to k = 0.2844", near_stretches[1]["upper"], 0.2844, 5e-5)
    add("C4 strikes from 107.10", near["negative_stretches_in_strikes"][1]["lower"], 107.10, 5e-3)
    add("C4 to 139.71", near["negative_stretches_in_strikes"][1]["upper"], 139.71, 5e-3)

    # C5 the wings.
    for entry in res["wings"]["slices"]:
        for side in ("left", "right"):
            gaps = [abs(row["gap"]) for row in entry[side]["g"]]
            truth(f"C5 {entry['label']}: far out on the {side}, g closes on 1/4 - slope^2 / 16 = {entry[side]['limit_of_g']:.6g}",
                  gaps[0] > gaps[1] > gaps[2] > gaps[3] and gaps[3] < 1e-3)
    for slope, limit in ((2.0, 0.0), (3.0, -0.3125), (4.0, -0.75)):
        add(f"C5 a wing of slope {slope:g} has a limit of {limit}", wing_limit(slope), limit, 0.0)
    for entry in res["worked"]:
        for row in entry["by_hand"]:
            add(f"{entry['label']}: at k = {row['k']:g} the three terms make g", row["first_term"] - row["second_term"] + row["third_term"],
                float(butterfly_function(row["k"], **five(entry))), 1e-12)
    add("C5 the tail-safe call is 2.9's formula at ordinary strikes",
        res["wings"]["far_strikes"]["largest_difference_from_2_9s_formula_over_forward"], 0.0, 1e-13)
    far = {entry["label"]: [row["call_over_forward"] for row in entry["call_over_forward"]] for entry in res["wings"]["slices"]}
    for label in ("skew-365d", "vogt", "fails-near-the-money"):
        truth(f"C5 {label}: a call at an ever higher strike falls away to nothing", far[label][0] > far[label][1] and far[label][-1] < 1e-12)
    truth("C5 wing-slope-2: it rises instead, towards half the forward",
          all(later > earlier for earlier, later in zip(far["wing-slope-2"], far["wing-slope-2"][1:])) and 0.45 < far["wing-slope-2"][-1] < 0.5)
    for label in ("wing-slope-3", "wing-slope-4"):
        truth(f"C5 {label}: it rises towards the whole forward",
              all(later > earlier for earlier, later in zip(far[label], far[label][1:])) and far[label][-1] > 0.999)
    for entry in wing_slices:
        truth(f"C5 {entry['label']}: the verdict is that a wing is too steep", entry["scan"]["verdict"] == "wingTooSteep")
        truth(f"C5 {entry['label']}: and g is negative from near k = 0.2 to the range's end",
              len(entry["scan"]["negative_stretches"]) == 1 and entry["scan"]["negative_stretches"][0]["upper_is_range_end"]
              and 0.15 < entry["scan"]["negative_stretches"][0]["lower"] < 0.25)

    # C6 below 2 is not enough.
    below = res["below_two"]
    rows = {row["b"]: row for row in below["b_raised"]}
    for b, quoted in ((0.09, 0.2914), (0.36, 0.2033), (0.72, -0.0717), (1.0, -0.3565)):
        add(f"C6 with b at {b:g} the least g is {quoted}", rows[b]["least_g"], quoted, 5e-5)
    add("C6 at b = 0.72 the steeper wing's slope is 1.296", rows[0.72]["steeper_wing_slope"], 1.296, 1e-12)
    add("C6 the scan first finds a negative g at b = 0.6409", below["first_b_the_scan_fails"], 0.6409, 5e-5)
    add("C6 where the steeper wing's slope is 1.154", below["steeper_wing_slope_there"], 1.154, 5e-4)
    truth("C6 no wing there is at 2", all(row["verdict"] != "wingTooSteep" for row in below["b_raised"]))
    truth("C6 shrinking sigma from 0.18 to 0.005 leaves the least g between 0.3159 and 0.3172",
          all(0.3159 <= row["least_g"] <= 0.3172 for row in below["sigma_shrunk"]))
    add("C6 the scan's points are 0.0025 apart in k", below["scan_step_in_k"], 0.0025, 1e-15)
    truth("C6 a slice fails between the scan's points at a smaller b than the scan first fails",
          below["first_b_that_fails_between_points"] < below["first_b_the_scan_fails"])
    missed = below["a_slice_the_scan_passes"]
    truth("C6 and between those two b the scan says none found while g is negative between two of its points",
          missed["scan"]["verdict"] == "noneFound" and missed["scan"]["least_g"] > 0.0 > missed["between_points"]["g"])

    # D12.
    d12 = res["d12"]
    truth("D12 the base slice and all six of 4.2's changes pass the scan",
          d12["base"]["verdict"] == "noneFound" and all(v["verdict"] == "noneFound" for v in d12["variations"]))
    truth("D12 and none has a negative density on 4.2's grid",
          min(min(v["density"]) for v in [d12["base"]] + d12["variations"]) > 0.0)

    if params["quick"]:
        return checks

    # The reference files and QuantLib.
    reference = res["reference_slices"]
    truth("the six slices written out here are the reference file's", reference["written_out_slices_are_the_files"])
    add("C1 the reference file has 19 slices", reference["slices"], 19, 0)
    add("C1 on all of them the formula's density is the butterfly's, as a fraction of the peak",
        max(row["largest_difference_over_peak"] for row in reference["rows"]), 0.0, DENSITY_TOLERANCE)
    add("C3 and no sign differs at any point compared", sum(row["signs_that_differ"] for row in reference["rows"]), 0, 0)
    truth("C3 over more than 20,000 points", sum(row["signs_compared"] for row in reference["rows"]) > 20000)
    known = res["known_answers"]
    add("C4 the library's scans cover the same 19 slices", known["slices"], 19, 0)
    add("C4 this script's scan gives the library's numbers", known["largest_difference_in_a_number"], 0.0, known["tolerance"])
    add("C4 and finds the least g where the library does", known["largest_difference_in_where_g_is_least"], 0.0, known["location_tolerance"])
    truth("C4 with the same verdict and the same flags on every slice", known["verdicts_and_flags_the_same"])
    quantlib = {row["label"]: row for row in res["wings"]["quantlib"]}
    truth("C5 QuantLib values the slices with wings of 2, 3 and 4",
          all(quantlib[s["label"]]["quantlib"] == "valued" for s in WING_SLICES))
    for s in WING_SLICES:
        add(f"C5 {s['label']}: and its volatility at the forward is this script's",
            quantlib[s["label"]]["vol_at_the_forward"], quantlib[s["label"]]["this_scripts_vol_at_the_forward"], 1e-12)
    add("C5 the largest b (1 + |rho|) among the three is 4", max(quantlib[s["label"]]["b_times_1_plus_abs_rho"] for s in WING_SLICES), 4.0, 1e-12)
    truth("C5 QuantLib refuses b (1 + |rho|) of 4.5", quantlib[BEYOND_QUANTLIB["label"]]["quantlib"] == "refused")
    market = res["market"]
    truth("C7 the scan finds nothing on QuantLib's fitted 365-day slice", market["verdict"] == "noneFound")
    add("C7 its least g on the range is 0.3225", market["least_g"], 0.3225, 5e-5)
    add("C7 at the range's lower end", market["least_g_at"], -2.5, 1e-12)
    return checks


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--quick", action="store_true",
                        help="snippet check: the arithmetic on the slices written out, without QuantLib or golden/, no JSON written")
    args = parser.parse_args()

    params = {
        "quick": args.quick,
        "formula": "g(k) = (1 - k w' / (2w))^2 - (w'^2 / 4)(1 / w + 1 / 4) + w'' / 2; "
                   "p(k) = g(k) exp(-d_minus^2 / 2) / sqrt(2 pi w); the density of S_T at K = F e^k is p(k) / K",
        "slices": WRITTEN_OUT, "beyond_quantlib": BEYOND_QUANTLIB, "market": MARKET,
        "scan": SCAN, "wing_bound": WING_BOUND,
        "strike_step": STRIKE_STEP, "density_tolerance": DENSITY_TOLERANCE, "rounding_margin": ROUNDING_MARGIN,
        "butterfly_strikes": list(BUTTERFLY_STRIKES), "butterfly_widths": list(BUTTERFLY_WIDTHS),
        "vogt_strikes": list(VOGT_STRIKES), "far_k": list(FAR_K), "far_call_k": list(FAR_CALL_K),
        "b_raised": list(B_RAISED), "sigma_shrunk": list(SIGMA_SHRUNK),
    }
    res, environment = run(params)
    checks = build_checks(res, {**params, **environment})

    out = {"page": PAGE, "script": Path(__file__).name, "params": params,
           "environment": environment, "results": res, "checks": checks}
    out_path = Path(__file__).with_suffix(".json")
    if args.quick:
        print(f"[{PAGE}] --quick: {out_path.name} NOT written (the committed result is the full run)")
    else:
        with open(out_path, "w", encoding="utf-8", newline="\n") as f:
            json.dump(out, f, indent=2)
            f.write("\n")

    failed = [c for c in checks if not c["pass"]]
    for c in checks:
        print(f"  {'PASS' if c['pass'] else 'FAIL'}  {c['claim']}  ({c['measured']:.6g} vs {c['expected']:.6g})")
    print(f"[{PAGE}] {'checked (--quick)' if args.quick else 'wrote ' + out_path.name} ({len(checks) - len(failed)}/{len(checks)} checks pass)")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
