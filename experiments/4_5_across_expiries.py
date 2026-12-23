"""Across expiries -- the experiment behind page 4.5.

Serves page 4.5 (docs/quant-learn-index-v1.md): the calendar test, joining
slices in total variance, and a surface with the guarantee built in (SSVI).

A surface is one slice per expiry. Sell an option at the nearer expiry and buy
one at the further, each struck the same distance from its own forward, the
same k = ln(K / F). With no dividends the further strike is the nearer one
grown at the interest rate, and at the nearer expiry the further option is
worth at least what the nearer one pays. So the pair, a calendar spread, can
never be worth less than nothing, and can never cost less than nothing. An
option's undiscounted price over the forward depends on its expiry only
through total variance w, and rises with it, so the rule on prices is a rule
on the surface: at each k, total variance must not fall as the expiry
lengthens (Gatheral and Jacquier, arXiv 1204.0646, Lemma 2.1 and Definition
2.2).

The slice, its slope and its curvature are page 4.2's, imported from
4_2_svi.py. The butterfly function g, the scan and its walk, and the
out-of-the-money price that is right far from the forward are page 4.4's,
imported from 4_4_no_free_butterflies.py. The option formula is page 2.9's,
imported from 1_4_options.py. None is written again here.

  C1  A call depends on its expiry only through total variance. 2.9's formula
      at four expiries, each with the volatility that gives the same w and the
      strike at the same k, gives one number over the share price. That number
      rises with w, at the rate n(d+) / (2 sqrt(w)).
  C2  A calendar spread. On the surface that passes it costs more than
      nothing. On the surface whose slices cross it costs less than nothing at
      the forward, and at the nearer expiry it is worth nothing or more at any
      share price and any volatility.
  C3  The test two ways. The sign of the gap in total variance between two
      neighbouring slices against the sign of a calendar spread's price, at
      every point of the scan.
  C4  Where the surfaces built to fail, fail. Each pair's least gap, each
      stretch where the later slice is lower, and the wings, against the
      library's own scan in golden/svi-known-answers.json (the library's
      answers, not an independent oracle's). A later wing that is flatter
      crosses far outside the range scanned.
  C5  The join. Between two expiries total variance at each k is the straight
      line between the two slices, so it moves at one rate, the gap over the
      time between them. Slices that do not cross give a surface that never
      falls at any expiry between them, and slices that cross give one that
      falls exactly where they cross. Volatility may fall with expiry while
      total variance rises.
  C6  The butterfly test between expiries. On the reference surface and on the
      market's fitted slices every joined smile looked at passes. One pair of
      slices is written out whose own scans find nothing and whose joined
      smiles fail on the range: the earlier slice has a negative density just
      outside the range, and the join brings it inside. Among pairs of slices
      that pass on a far wider range, a seeded search finds no joined smile
      that fails.
  C7  SSVI. Gatheral and Jacquier's surface (their equation 4.1) with a
      power-law phi (their 4.5): each expiry is a raw SVI slice, total
      variance at the forward is theta, and the four conditions of their
      Corollary 4.1 hold. Its slices pass both scans. Nothing is fitted: theta
      is read from the market's fitted slices and the other three numbers are
      chosen by eye.
  C8  On the generated market. QuantLib's four fitted slices, read from
      golden/svi_fit.json: the calendar scan between them.

Run from the repository root:

    uv run experiments/4_5_across_expiries.py [--quick]

C6's search draws random numbers from a seed recorded in the JSON; nothing
else here is random. --quick is for the learn site's build-time snippet check
(I3), where there is no golden/: it asserts the claims that are arithmetic on
the surfaces written out below, makes a shorter search, and writes NO JSON --
the committed result is the full run.
"""

from __future__ import annotations

import argparse
import importlib
import json
import sys
from math import exp, log, pi, sqrt
from pathlib import Path

import numpy as np

PAGE = "4.5"
HERE = Path(__file__).resolve().parent

# importlib, because a module whose name starts with a digit cannot be imported by a statement.
sys.path.insert(0, str(HERE))
_svi = importlib.import_module("4_2_svi")
_fly = importlib.import_module("4_4_no_free_butterflies")
_options = importlib.import_module("1_4_options")
total_variance, derivatives, five, years = _svi.total_variance, _svi.derivatives, _svi.five, _svi.years
read_golden, scaled_difference = _svi.read_golden, _svi.scaled_difference
butterfly_function, butterfly_from, density_from = _fly.butterfly_function, _fly.butterfly_from, _fly.density_from
scan, scan_of, scan_points = _fly.scan, _fly.scan_of, _fly.scan_points
crossing, negative_stretches, wing_slopes = _fly.crossing, _fly.negative_stretches, _fly.wing_slopes
d_plus_minus, call_over_forward_at = _fly.d_plus_minus, _fly.call_over_forward_at
black_scholes = _options.black_scholes

MARKET = _svi.MARKET                             # spot 100, rate 5%, no dividend: the forward at T is 100 e^(0.05 T)
SCAN = _fly.SCAN                                 # 2,001 points of k from -2.5 to 2.5, as the library scans by default
CALENDAR_VERDICTS = ("laterWingFlatter", "slicesCross", "noneFound")   # as the library's module names them, in its order

# The surfaces worked here, as golden/svi-known-answers.json has them. The full run holds each to the file.
REFERENCE = {"label": "reference", "slices": [
    {"label": "skew-91d", "a": 0.004, "b": 0.02, "rho": -0.7, "m": 0.02, "sigma": 0.06, "expiry_days": 91},
    {"label": "skew-182d", "a": 0.008, "b": 0.035, "rho": -0.75, "m": 0.04, "sigma": 0.1, "expiry_days": 182},
    _svi.BASE,
    {"label": "skew-730d", "a": 0.025, "b": 0.065, "rho": -0.67, "m": 0.39, "sigma": 0.41, "expiry_days": 730}]}
CROSSES = {"label": "crosses near the money", "slices": [
    {"a": 0.02, "b": 0.1, "rho": -0.3, "m": 0.0, "sigma": 0.1, "expiry_years": 0.5},
    {"a": 0.025, "b": 0.1, "rho": -0.3, "m": 0.0, "sigma": 0.02, "expiry_years": 1.0}]}
FLATTER = {"label": "a later wing flatter, nothing on the range", "slices": [
    {"a": 0.01, "b": 0.05, "rho": 0.0, "m": 0.1, "sigma": 0.1, "expiry_years": 0.5},
    {"a": 0.2, "b": 0.04, "rho": 0.0, "m": 0.1, "sigma": 0.1, "expiry_years": 1.0}]}
WORKED = [REFERENCE, CROSSES, FLATTER]           # the three the page works on
# C6: not in the reference file. Each slice's own scan finds nothing and the two do not cross.
BROUGHT_IN = {"label": "each slice passes on the range, the join does not", "slices": [
    {"a": 0.05, "b": 0.5, "rho": -0.8, "m": -1.8, "sigma": 0.02, "expiry_years": 0.5},
    {"a": 0.02, "b": 0.8, "rho": -0.3, "m": 0.0, "sigma": 0.7, "expiry_years": 1.0}]}

# C7: theta is total variance at the forward on each of the market's four fitted slices, to
# four figures; the full run holds it to golden/svi_fit.json. rho is the correlation of the
# model that generated the market, and eta and gamma are round numbers chosen by eye.
SSVI = {"rho": -0.7, "eta": 0.5, "gamma": 0.5, "expiry_days": [91, 182, 365, 730],
        "theta": [0.007933, 0.01673, 0.03634, 0.07927]}
THETA_FIGURES = 5e-6                             # how far a theta above may be from the file's
THETA_GRID = (1e-4, 10.0, 401)                   # the theta at which the four conditions are evaluated, evenly in the log
MARKET_QUOTES = "heston_quotes_quantlib_2026-12-10.json"

# C1: the table at which one price is formed four ways.
TABLE_K = (-0.3, 0.0, 0.25)
TABLE_W = (0.01, 0.04, 0.09)
TABLE_YEARS = (0.25, 0.5, 1.0, 2.0)
W_STEP = 1e-6                                    # of the central difference in w, as a fraction of w
# C2: the k at which a calendar spread is set out, and what the later option may be worth at the nearer expiry.
SPREAD_K = (-0.3, -0.1, -0.05, 0.0, 0.05, 0.1, 0.25)
SHARE_PRICES_OVER_STRIKE = (0.25, 4.0, 151)      # the share price at the nearer expiry, over the nearer strike
VOLS_THEN = (0.001, 0.05, 0.2, 0.8, 3.0)         # whatever volatility the market then has
# C3: a point is left out of the sign comparison where the gap is this small a fraction of the larger total variance.
GAP_ROUNDING = 1e-9
# C5 and C6: the expiries looked at between two slices, as fractions of the way from the earlier to the later.
FRACTIONS = tuple(i / 10 for i in range(1, 10))
FINE_FRACTIONS = tuple(i / 100 for i in range(1, 100))
BETWEEN_DAYS = (136, 273, 547)                   # the expiries at which the reference file records the join
READ_AT = (-0.3, 0.0, 0.25)                      # and the k
# C6: the wider range on which a slice is said to pass, and the seeded search.
WIDE = {"inner": (-5.0, 5.0, 2001), "outer": 30.0, "outer_step": 0.1}
SEARCH = {"seed": 20261219, "slices": 1500, "pairs": 20000, "pairs_quick": 1000,
          "a": (0.0, 0.1), "b": (0.01, 1.5), "rho": (-0.98, 0.98), "m": (-1.5, 1.5), "sigma": (0.005, 1.0),
          "fractions": tuple(0.05 + 0.1 * i for i in range(10)), "lift": (1.0, 1.5)}
CURVE_GRIDS = {"reference": (-1.5, 1.5, 121), "crosses near the money": (-0.4, 0.4, 161),
               "a later wing flatter, nothing on the range": (-2.5, 2.5, 101)}


# --- a surface ------------------------------------------------------------------------------


def expiry(slice_: dict) -> float:
    """A slice's expiry in years: as given, or its days over 365."""
    return slice_["expiry_years"] if "expiry_years" in slice_ else years(slice_)


def forward(T: float) -> float:
    return MARKET["spot"] * exp(MARKET["rate"] * T)


def pairs_of(surface: dict) -> list[tuple[dict, dict]]:
    """Each two neighbouring slices, in order of expiry."""
    return list(zip(surface["slices"], surface["slices"][1:]))


def three(slice_: dict, k):
    """Total variance, its slope and its curvature on a slice at k."""
    return (total_variance(k, **five(slice_)), *derivatives(k, **five(slice_)))


def line(surface: dict, T: float, values) -> tuple:
    """At expiry T, the straight line from `values(earlier)` to `values(later)` for the two
    slices either side of T, number by number; at a slice's own expiry, that slice's values."""
    slices = surface["slices"]
    if not expiry(slices[0]) <= T <= expiry(slices[-1]):
        raise ValueError(f"expiry {T} is outside the surface")
    for slice_ in slices:
        if expiry(slice_) == T:
            return tuple(values(slice_))
    earlier, later = next(pair for pair in pairs_of(surface) if expiry(pair[0]) < T < expiry(pair[1]))
    t = (T - expiry(earlier)) / (expiry(later) - expiry(earlier))
    return tuple((1.0 - t) * x + t * y for x, y in zip(values(earlier), values(later)))


def joined(surface: dict, k, T: float) -> tuple:
    """Total variance, its slope and its curvature at k and expiry T, by the join."""
    return line(surface, T, lambda slice_: three(slice_, k))


def joined_wing_slopes(surface: dict, T: float) -> dict:
    """The joined smile's wing slopes: the same line between the two slices' wing slopes."""
    sides = ("left", "right")
    return dict(zip(sides, line(surface, T, lambda slice_: [wing_slopes(**five(slice_))[side] for side in sides])))


def smile_scan(surface: dict, T: float) -> dict:
    """4.4's scan of the smile the surface has at expiry T."""
    return scan_of(lambda k: butterfly_from(k, *joined(surface, k, T)), joined_wing_slopes(surface, T))


def between(earlier: dict, later: dict, fraction: float) -> float:
    return expiry(earlier) + fraction * (expiry(later) - expiry(earlier))


# --- C1: a price depends on the expiry only through total variance -------------------------------


def price_today(kind: str, k: float, w: float, T: float) -> float:
    """Today's price of a call or put expiring at T, struck at F_T e^k, where total variance is
    w: 2.9's formula with the volatility sqrt(w / T)."""
    return black_scholes(MARKET["spot"], forward(T) * exp(k), MARKET["rate"], sqrt(w / T), T)[kind]


def otm_over_forward(k: float, w: float) -> float:
    """The out-of-the-money option struck at F e^k, undiscounted, over F: a call at the forward
    and above, a put below. A put at k is e^k times a call at -k, so 4.4's call serves both."""
    return call_over_forward_at(k, w) if k >= 0.0 else exp(k) * call_over_forward_at(-k, w)


def call_slope_in_w(k: float, w: float) -> float:
    """The rate at which a call over the forward rises with total variance: n(d+) / (2 sqrt(w))."""
    d_plus, _ = d_plus_minus(k, w)
    return exp(-0.5 * d_plus * d_plus) / sqrt(2.0 * pi) / (2.0 * sqrt(w))


def through_total_variance() -> dict:
    rows = []
    for k in TABLE_K:
        for w in TABLE_W:
            reduced_call = call_over_forward_at(k, w)
            reduced_put = exp(k) * call_over_forward_at(-k, w)
            calls = [price_today("call", k, w, T) / MARKET["spot"] for T in TABLE_YEARS]
            puts = [price_today("put", k, w, T) / MARKET["spot"] for T in TABLE_YEARS]
            step = W_STEP * w
            by_difference = (call_over_forward_at(k, w + step) - call_over_forward_at(k, w - step)) / (2.0 * step)
            rows.append({"k": k, "w": w, "vols": [sqrt(w / T) for T in TABLE_YEARS],
                         "strikes": [forward(T) * exp(k) for T in TABLE_YEARS],
                         "call_today_over_spot": calls, "call_over_forward": reduced_call,
                         "put_over_forward": reduced_put,
                         "largest_difference_between_expiries": max(abs(c - reduced_call) for c in calls),
                         "largest_difference_of_the_put": max(abs(p - reduced_put) for p in puts),
                         "slope_in_w": call_slope_in_w(k, w), "slope_in_w_by_difference": by_difference})
    ladder = np.exp(np.linspace(log(0.005), log(0.5), 100))
    rises = all(call_over_forward_at(k, float(later)) > call_over_forward_at(k, float(earlier))
                for k in TABLE_K for earlier, later in zip(ladder, ladder[1:]))
    return {"years": list(TABLE_YEARS), "rows": rows,
            "rises_with_w_at_each_k": rises, "w_ladder": {"from": 0.005, "to": 0.5, "steps": 100}}


# --- C2: a calendar spread ---------------------------------------------------------------------------


def calendar_spread(earlier: dict, later: dict, k: float) -> dict:
    """Sell the nearer option and buy the further, each struck at its own forward times e^k."""
    kind = "call" if k >= 0.0 else "put"
    legs = []
    for slice_ in (earlier, later):
        T, w = expiry(slice_), float(total_variance(k, **five(slice_)))
        legs.append({"expiry_years": T, "forward": forward(T), "strike": forward(T) * exp(k), "w": w,
                     "vol": sqrt(w / T), "price_today": price_today(kind, k, w, T)})
    return {"k": k, "kind": kind, "nearer": legs[0], "further": legs[1], "gap": legs[1]["w"] - legs[0]["w"],
            "cost_today": legs[1]["price_today"] - legs[0]["price_today"]}


def worth_at_the_nearer_expiry(earlier: dict, later: dict, k: float) -> dict:
    """At the nearer expiry the nearer call pays max(S - K1, 0) and the further call has a
    value. The least of the further's value less that payoff, over share prices and over
    whatever volatility the market then has."""
    K1, K2 = (forward(expiry(s)) * exp(k) for s in (earlier, later))
    left = expiry(later) - expiry(earlier)
    low, high, points = SHARE_PRICES_OVER_STRIKE
    least = []
    for vol in VOLS_THEN:
        values = [black_scholes(S, K2, MARKET["rate"], vol, left)["call"] - max(S - K1, 0.0)
                  for S in np.linspace(low * K1, high * K1, points)]
        least.append({"vol_then": vol, "least_value": float(min(values))})
    return {"k": k, "nearer_strike": K1, "further_strike": K2, "years_between": left,
            "further_strike_discounted_to_the_nearer_expiry": K2 * exp(-MARKET["rate"] * left),
            "share_prices": {"from": low * K1, "to": high * K1, "points": points}, "least_by_vol": least}


# --- C3 and C4: the scan between neighbouring slices -----------------------------------------------------


def gap_function(earlier: dict, later: dict):
    """Total variance on the later slice less total variance on the earlier, as a function of k."""
    return lambda k: total_variance(k, **five(later)) - total_variance(k, **five(earlier))


def calendar_scan(surface: dict) -> dict:
    """Each neighbouring pair's gap at the scan's points, by the walk 4.4's scan makes: the
    least and where, each stretch below zero, both wings compared, and a verdict.

    The claim is bounded as 4.4's is: 'noneFound' says no scanned point has the later slice
    lower and no later wing is flatter, and no more.
    """
    k = scan_points()
    pairs = []
    for earlier, later in pairs_of(surface):
        gap_of = gap_function(earlier, later)
        gap = gap_of(k)
        lowest = int(np.argmin(gap))
        e, l = wing_slopes(**five(earlier)), wing_slopes(**five(later))
        pairs.append({"earlier_expiry_years": expiry(earlier), "later_expiry_years": expiry(later),
                      "least_gap": float(gap[lowest]), "least_gap_at": float(k[lowest]),
                      "negative_stretches": negative_stretches(gap_of, k, gap),
                      "earlier_left_wing_slope": e["left"], "earlier_right_wing_slope": e["right"],
                      "later_left_wing_slope": l["left"], "later_right_wing_slope": l["right"],
                      "later_left_wing_flatter": l["left"] < e["left"],
                      "later_right_wing_flatter": l["right"] < e["right"]})
    flatter = any(p["later_left_wing_flatter"] or p["later_right_wing_flatter"] for p in pairs)
    crossed = any(p["negative_stretches"] for p in pairs)
    return {"pairs": pairs,
            "verdict": CALENDAR_VERDICTS[0] if flatter else CALENDAR_VERDICTS[1] if crossed else CALENDAR_VERDICTS[2]}


def two_ways(surface: dict) -> dict:
    """At every point of the scan and for every pair: the sign of the gap in total variance
    against the sign of a calendar spread's price, the further out-of-the-money option less
    the nearer, each over its own forward.

    Where the gap is within GAP_ROUNDING of the larger total variance, rounding decides the
    sign of the gap and of the price each in its own way. Those points are left out and counted.
    """
    k = scan_points()
    totals = {"points": 0, "left_out_as_rounding": 0, "signs_compared": 0, "signs_that_differ": 0,
              "negative_among_those_compared": 0}
    for earlier, later in pairs_of(surface):
        w1, w2 = total_variance(k, **five(earlier)), total_variance(k, **five(later))
        gap = w2 - w1
        spread = np.array([otm_over_forward(float(x), float(b)) - otm_over_forward(float(x), float(a))
                           for x, a, b in zip(k, w1, w2)])
        compared = np.abs(gap) > GAP_ROUNDING * np.maximum(w1, w2)
        totals["points"] += int(len(k))
        totals["left_out_as_rounding"] += int(np.sum(~compared))
        totals["signs_compared"] += int(np.sum(compared))
        totals["signs_that_differ"] += int(np.sum((gap[compared] < 0.0) != (spread[compared] < 0.0)))
        totals["negative_among_those_compared"] += int(np.sum(gap[compared] < 0.0))
    return {"label": surface["label"], "pairs": len(pairs_of(surface)), **totals}


def far_crossings(earlier: dict, later: dict) -> list[dict]:
    """Where a later wing that is flatter takes the later slice below the earlier, outside the range."""
    gap_of = gap_function(earlier, later)
    found = []
    for side, end, step in (("left", SCAN["low"], -1.0), ("right", SCAN["high"], 1.0)):
        if not wing_slopes(**five(later))[side] < wing_slopes(**five(earlier))[side] or gap_of(end) < 0.0:
            continue
        inside, outside = end, end + step
        while gap_of(outside) >= 0.0:
            inside, outside = outside, end + 2.0 * (outside - end)
        k = crossing(gap_of, inside, outside)
        found.append({"side": side, "k": k, "strike_over_forward": exp(k), "gap_at_the_range_end": float(gap_of(end))})
    return found


# --- C5: the join ---------------------------------------------------------------------------------------


def the_join(surface: dict) -> dict:
    """Along the line between two slices: the rate, and whether total variance ever falls."""
    k = scan_points()
    pairs = []
    for earlier, later in pairs_of(surface):
        gap = gap_function(earlier, later)(k)
        rate = gap / (expiry(later) - expiry(earlier))
        expiries = [expiry(earlier)] + [between(earlier, later, f) for f in FRACTIONS] + [expiry(later)]
        levels = [joined(surface, k, T)[0] for T in expiries]
        steps = [(b - a) / (T2 - T1) for a, b, T1, T2 in zip(levels, levels[1:], expiries, expiries[1:])]
        falls = np.any(np.array(steps) < 0.0, axis=0)
        pairs.append({"earlier_expiry_years": expiry(earlier), "later_expiry_years": expiry(later),
                      "largest_difference_of_a_step_from_the_rate": float(max(np.max(np.abs(step - rate)) for step in steps)),
                      "least_rate": float(np.min(rate)), "least_rate_at": float(k[int(np.argmin(rate))]),
                      "points_where_it_falls_at_some_step": int(np.sum(falls)),
                      "points_where_the_gap_is_negative": int(np.sum(gap < 0.0)),
                      "falls_exactly_where_the_gap_is_negative": bool(np.array_equal(falls, gap < 0.0))})
    return {"label": surface["label"], "fractions": list(FRACTIONS), "pairs": pairs}


def whole_surface(surface: dict, every_days: int) -> dict:
    """Any two expiries the surface covers, not only neighbouring slices: the least rise in
    total variance from one to the next, over a ladder of expiries that crosses the slices."""
    k = scan_points()
    first, last = expiry(surface["slices"][0]), expiry(surface["slices"][-1])
    ladder = sorted({first, last, *(expiry(s) for s in surface["slices"]),
                     *(days / 365.0 for days in range(int(round(first * 365)), int(round(last * 365)), every_days))})
    levels = [joined(surface, k, T)[0] for T in ladder]
    rises = [float(np.min(b - a)) for a, b in zip(levels, levels[1:])]
    return {"expiries": len(ladder), "every_days": every_days, "least_rise_between_two_of_them": min(rises)}


def join_by_hand(surface: dict) -> list[dict]:
    """The join at a few points, with everything that goes into it, for working it by hand."""
    rows = []
    for days in BETWEEN_DAYS:
        T = days / 365.0
        earlier, later = next(pair for pair in pairs_of(surface) if expiry(pair[0]) < T < expiry(pair[1]))
        for k in READ_AT:
            w, slope, curvature = (float(x) for x in joined(surface, k, T))
            rows.append({"expiry_days": days, "expiry_years": T, "k": k, "earlier_expiry_years": expiry(earlier),
                         "later_expiry_years": expiry(later),
                         "fraction": (T - expiry(earlier)) / (expiry(later) - expiry(earlier)),
                         "w_earlier": float(total_variance(k, **five(earlier))), "w_later": float(total_variance(k, **five(later))),
                         "w": w, "vol": sqrt(w / T), "slope": slope, "curvature": curvature,
                         "g": float(butterfly_from(k, w, slope, curvature))})
    return rows


def vol_against_expiry(surface: dict) -> dict:
    """Volatility may fall as the expiry lengthens while total variance rises."""
    k = scan_points()
    falling = rising = 0
    for earlier, later in pairs_of(surface):
        w1, w2 = total_variance(k, **five(earlier)), total_variance(k, **five(later))
        vol_falls = np.sqrt(w2 / expiry(later)) < np.sqrt(w1 / expiry(earlier))
        falling += int(np.sum(vol_falls & (w2 > w1)))
        rising += int(np.sum(w2 > w1))
    table = [{"k": x, "by_slice": [{"expiry_years": expiry(s), "w": float(total_variance(x, **five(s))),
                                    "vol": sqrt(float(total_variance(x, **five(s))) / expiry(s))} for s in surface["slices"]]}
             for x in READ_AT]
    return {"read_at_k": list(READ_AT), "table": table, "points_where_total_variance_rises": rising,
            "of_which_volatility_falls": falling}


# --- C6: the butterfly test between expiries -----------------------------------------------------------------


def between_expiries(surface: dict, fractions) -> dict:
    """4.4's scan of the joined smile at each of the fractions of the way between each pair."""
    rows = []
    for earlier, later in pairs_of(surface):
        for fraction in fractions:
            report = smile_scan(surface, between(earlier, later, fraction))
            rows.append({"earlier_expiry_years": expiry(earlier), "later_expiry_years": expiry(later), "fraction": fraction,
                         "expiry_years": between(earlier, later, fraction), "least_g": report["least_g"],
                         "least_g_at": report["least_g_at"], "verdict": report["verdict"],
                         "negative_stretches": report["negative_stretches"]})
    lowest = min(rows, key=lambda row: row["least_g"])
    failing = [row for row in rows if row["verdict"] != "noneFound"]
    return {"smiles": len(rows), "least_g": lowest["least_g"], "least_g_at": lowest["least_g_at"],
            "at_expiry_years": lowest["expiry_years"], "at_fraction": lowest["fraction"],
            "that_fail": len(failing),
            "fail_from_fraction": failing[0]["fraction"] if failing else None,
            "fail_to_fraction": failing[-1]["fraction"] if failing else None,
            "worst": lowest}


def wide_points() -> np.ndarray:
    low, high, points = WIDE["inner"]
    outer = int(round((WIDE["outer"] - high) / WIDE["outer_step"])) + 1
    return np.concatenate([np.linspace(-WIDE["outer"], low, outer)[:-1], np.linspace(low, high, points),
                           np.linspace(high, WIDE["outer"], outer)[1:]])


def brought_in(surface: dict) -> dict:
    """Two slices that each pass their own scan and do not cross, and the smiles between them."""
    earlier, later = surface["slices"]
    report = between_expiries(surface, FINE_FRACTIONS)
    k = wide_points()
    g_of = lambda x: butterfly_function(x, **five(earlier))
    on_the_wide_range = g_of(k)
    thin = scan_points()[::10]
    worst_T = report["at_expiry_years"]
    return {**surface, "scans": [scan(five(s)) for s in surface["slices"]], "calendar_scan": calendar_scan(surface),
            "between": {key: value for key, value in report.items() if key != "worst"},
            "worst_smile": report["worst"],
            "worst_smile_in_strikes_over_forward": [{"lower": exp(s["lower"]), "upper": exp(s["upper"])}
                                                    for s in report["worst"]["negative_stretches"]],
            "earlier_slice_on_the_wide_range": {"negative_stretches": negative_stretches(g_of, k, on_the_wide_range),
                                                "least_g": float(np.min(on_the_wide_range)),
                                                "least_g_at": float(k[int(np.argmin(on_the_wide_range))])},
            "curve": {"k": thin.tolist(), "earlier_g": g_of(thin).tolist(),
                      "later_g": butterfly_function(thin, **five(later)).tolist(),
                      "joined_g": butterfly_from(thin, *joined(surface, thin, worst_T)).tolist(),
                      "earlier_w": total_variance(thin, **five(earlier)).tolist(),
                      "later_w": total_variance(thin, **five(later)).tolist(),
                      "joined_w": joined(surface, thin, worst_T)[0].tolist()}}


def search(pairs_wanted: int) -> dict:
    """Pairs of slices that pass on the wide range and do not cross on it: does any smile
    between them fail there?

    Slices are drawn from the seed until SEARCH['slices'] of them have both wings below 2 and
    a positive g at every point of the wide range. Two different ones are then drawn at a time. The one whose
    two wings are no flatter is the later; if neither's are, the two are passed over. Where
    the later is lower anywhere, its a is raised by enough to clear the earlier, and it is
    kept only if it still passes. The smiles between the two are then looked at.
    """
    rng = np.random.default_rng(SEARCH["seed"])
    k = wide_points()

    def log_uniform(low, high):
        return float(np.exp(rng.uniform(log(low), log(high))))

    pool, drawn = [], 0
    while len(pool) < SEARCH["slices"]:
        drawn += 1
        p = {"a": float(rng.uniform(*SEARCH["a"])), "b": log_uniform(*SEARCH["b"]), "rho": float(rng.uniform(*SEARCH["rho"])),
             "m": float(rng.uniform(*SEARCH["m"])), "sigma": log_uniform(*SEARCH["sigma"])}
        slopes = wing_slopes(**p)
        if max(slopes.values()) >= _fly.WING_BOUND:
            continue
        numbers = three(p, k)
        g = butterfly_from(k, *numbers)
        if np.min(g) > 0.0:
            pool.append((p, slopes, numbers, float(np.min(g))))

    fractions = np.array(SEARCH["fractions"])[:, None]
    tested = passed_over = lifted = failures = 0
    least_margin, lowest = float("inf"), None
    while tested < pairs_wanted:
        first, second = (pool[int(i)] for i in rng.choice(len(pool), 2, replace=False))
        if all(second[1][side] >= first[1][side] for side in ("left", "right")):
            earlier, later = first, second
        elif all(first[1][side] >= second[1][side] for side in ("left", "right")):
            earlier, later = second, first
        else:
            passed_over += 1
            continue
        (w1, s1, c1), (w2, s2, c2) = earlier[2], later[2]
        later_least = later[3]
        lift = float(np.max(w1 - w2))
        if lift > 0.0:
            w2 = w2 + lift * float(rng.uniform(*SEARCH["lift"]))
            later_least = float(np.min(butterfly_from(k, w2, s2, c2)))
            if later_least <= 0.0:
                passed_over += 1
                continue
            lifted += 1
        tested += 1
        g = butterfly_from(k, (1.0 - fractions) * w1 + fractions * w2, (1.0 - fractions) * s1 + fractions * s2,
                           (1.0 - fractions) * c1 + fractions * c2)
        least = float(np.min(g))
        failures += least < 0.0
        margin = least - min(earlier[3], later_least)
        if margin < least_margin:
            least_margin = margin
        if lowest is None or least < lowest["least_g_of_a_joined_smile"]:
            row, column = np.unravel_index(int(np.argmin(g)), g.shape)
            lowest = {"least_g_of_a_joined_smile": least, "at_fraction": float(fractions[row, 0]), "at_k": float(k[column]),
                      "earlier_slices_least_g": earlier[3], "later_slices_least_g": later_least}
    return {"seed": SEARCH["seed"], "slices_drawn": drawn, "slices_that_pass_on_the_wide_range": len(pool),
            "pairs_tested": tested, "pairs_passed_over": passed_over, "of_those_tested_the_later_was_raised": lifted,
            "smiles_per_pair": len(SEARCH["fractions"]), "points_per_smile": int(len(k)),
            "pairs_with_a_joined_smile_that_fails": int(failures), "lowest": lowest,
            "least_of_joined_least_g_less_the_lesser_of_the_two_slices": least_margin}


# --- C7: SSVI ---------------------------------------------------------------------------------------------


def phi(theta, eta: float, gamma: float):
    """Gatheral and Jacquier's power-law phi, their equation 4.5."""
    return eta / (theta ** gamma * (1.0 + theta) ** (1.0 - gamma))


def ssvi_total_variance(k, theta: float, rho: float, phi_: float):
    """Gatheral and Jacquier's equation 4.1: total variance at k on the SSVI slice whose total
    variance at the forward is theta."""
    return 0.5 * theta * (1.0 + rho * phi_ * k + np.sqrt((phi_ * k + rho) ** 2 + 1.0 - rho * rho))


def ssvi_slice(theta: float, rho: float, phi_: float) -> dict:
    """The same slice as a raw SVI slice (their Lemma 3.1, with Delta = 0, mu = 0, omega = theta, zeta = phi)."""
    return {"a": 0.5 * theta * (1.0 - rho * rho), "b": 0.5 * theta * phi_, "rho": rho, "m": -rho / phi_,
            "sigma": sqrt(1.0 - rho * rho) / phi_}


def theta_phi_slope(theta, eta: float, gamma: float):
    """d(theta phi) / d(theta) for the power-law phi: phi (1 - gamma) / (1 + theta)."""
    return phi(theta, eta, gamma) * (1.0 - gamma) / (1.0 + theta)


def conditions(theta, rho: float, eta: float, gamma: float) -> dict:
    """What conditions 2, 3 and 4 of Corollary 4.1 compare, at theta."""
    phi_ = phi(theta, eta, gamma)
    return {"theta": theta, "phi": phi_, "theta_phi": theta * phi_,
            "slope_of_theta_phi": theta_phi_slope(theta, eta, gamma),
            "its_upper_bound": (1.0 + sqrt(1.0 - rho * rho)) / (rho * rho) * phi_,
            "theta_phi_times_1_plus_abs_rho": theta * phi_ * (1.0 + abs(rho)),
            "theta_phi_squared_times_1_plus_abs_rho": theta * phi_ * phi_ * (1.0 + abs(rho))}


def ssvi_surface(spec: dict) -> dict:
    return {"label": "ssvi", "slices": [
        {**ssvi_slice(theta, spec["rho"], float(phi(theta, spec["eta"], spec["gamma"]))), "expiry_days": days}
        for days, theta in zip(spec["expiry_days"], spec["theta"])]}


def ssvi(spec: dict) -> dict:
    rho, eta, gamma = spec["rho"], spec["eta"], spec["gamma"]
    surface = ssvi_surface(spec)
    k = scan_points()
    rows = []
    for theta, slice_ in zip(spec["theta"], surface["slices"]):
        p, phi_ = five(slice_), float(phi(theta, eta, gamma))
        slope_at_the_forward = float(derivatives(0.0, **p)[0])
        rows.append({"expiry_days": slice_["expiry_days"], **conditions(theta, rho, eta, gamma), **p,
                     "w_at_the_forward": float(total_variance(0.0, **p)),
                     "vol_at_the_forward": sqrt(float(total_variance(0.0, **p)) / years(slice_)),
                     "slope_at_the_forward": slope_at_the_forward, "rho_theta_phi": rho * theta * phi_,
                     "largest_difference_of_the_raw_slice_from_equation_4_1":
                         float(np.max(np.abs(total_variance(k, **p) - ssvi_total_variance(k, theta, rho, phi_)))),
                     "wing_slopes": wing_slopes(**p),
                     "wing_slopes_from_theta_phi": {"left": 0.5 * theta * phi_ * (1.0 - rho), "right": 0.5 * theta * phi_ * (1.0 + rho)},
                     "scan": scan(p)})

    low, high, points = THETA_GRID
    grid = np.exp(np.linspace(log(low), log(high), points))
    on_grid = conditions(grid, rho, eta, gamma)
    step = 1e-6 * grid
    by_difference = ((grid + step) * phi(grid + step, eta, gamma) - (grid - step) * phi(grid - step, eta, gamma)) / (2.0 * step)

    # Between the four expiries theta is taken on a straight line in time, and SSVI gives a slice at each.
    between_rows, thetas = [], []
    for (d1, t1), (d2, t2) in zip(zip(spec["expiry_days"], spec["theta"]), zip(spec["expiry_days"][1:], spec["theta"][1:])):
        for fraction in FRACTIONS:
            theta = (1.0 - fraction) * t1 + fraction * t2
            report = scan(ssvi_slice(theta, rho, float(phi(theta, eta, gamma))))
            between_rows.append({"expiry_days": (1.0 - fraction) * d1 + fraction * d2, "theta": theta,
                                 "least_g": report["least_g"], "verdict": report["verdict"]})
    ladder = np.linspace(spec["theta"][0], spec["theta"][-1], 201)
    levels = [total_variance(k, **ssvi_slice(float(theta), rho, float(phi(float(theta), eta, gamma)))) for theta in ladder]
    return {"rho": rho, "eta": eta, "gamma": gamma, "eta_times_1_plus_abs_rho": eta * (1.0 + abs(rho)),
            "numbers_in_the_surface": len(spec["theta"]) + 3, "numbers_in_as_many_raw_slices": 5 * len(spec["theta"]),
            "slices": rows, "calendar_scan": calendar_scan(surface), "two_ways": two_ways(surface),
            "conditions_on_a_grid_of_theta": {
                "from": low, "to": high, "points": points,
                "least_slope_of_theta_phi": float(np.min(on_grid["slope_of_theta_phi"])),
                "largest_slope_of_theta_phi_over_its_upper_bound": float(np.max(on_grid["slope_of_theta_phi"] / on_grid["its_upper_bound"])),
                "largest_theta_phi_times_1_plus_abs_rho": float(np.max(on_grid["theta_phi_times_1_plus_abs_rho"])),
                "largest_theta_phi_squared_times_1_plus_abs_rho": float(np.max(on_grid["theta_phi_squared_times_1_plus_abs_rho"])),
                "closed_form_slope_largest_relative_difference_from_a_central_difference":
                    float(np.max(np.abs(by_difference / on_grid["slope_of_theta_phi"] - 1.0)))},
            "between_expiries": {"smiles": len(between_rows), "least_g": min(row["least_g"] for row in between_rows),
                                 "that_fail": sum(row["verdict"] != "noneFound" for row in between_rows)},
            "as_theta_rises": {"thetas": len(ladder),
                               "least_rise_in_total_variance_between_two_of_them":
                                   float(min(np.min(b - a) for a, b in zip(levels, levels[1:])))},
            "curve": curves(surface, (-1.0, 1.0, 81))}


def ssvi_against_the_market(spec: dict) -> dict:
    """The SSVI surface against the market's quotes and against the fitted slices it took theta from."""
    quotes, fit = read_golden(MARKET_QUOTES)["quotes"], read_golden("svi_fit.json")["slices"]
    surface = ssvi_surface(spec)
    rows = []
    for theta, slice_ in zip(spec["theta"], surface["slices"]):
        days = slice_["expiry_days"]
        at_expiry = [q for q in quotes if q["expiry_days"] == days]
        fitted = next(s for s in fit if s["expiry_days"] == days)
        k = np.array([log(q["strike"] / q["forward"]) for q in at_expiry])
        quoted = np.array([q["vol"] for q in at_expiry])
        gap = np.sqrt(total_variance(k, **five(slice_)) / at_expiry[0]["expiry_years"]) - quoted
        worst = int(np.argmax(np.abs(gap)))
        rows.append({"expiry_days": days, "quotes": len(at_expiry), "theta": theta,
                     "fitted_slices_w_at_the_forward": float(total_variance(0.0, **five(fitted))),
                     "largest_vol_gap": float(abs(gap[worst])), "at_strike": at_expiry[worst]["strike"],
                     "root_mean_square_vol_gap": float(sqrt(np.mean(gap * gap))),
                     "k": k.tolist(), "quoted_vol": quoted.tolist(), "ssvi_vol": (quoted + gap).tolist()})
    return {"files": [f"golden/{MARKET_QUOTES}", "golden/svi_fit.json"], "quotes": sum(row["quotes"] for row in rows), "rows": rows,
            "largest_vol_gap": max(row["largest_vol_gap"] for row in rows)}


# --- curves, and the reference files -----------------------------------------------------------------------------


def curves(surface: dict, grid: tuple) -> dict:
    k = np.linspace(*grid)
    return {"k": k.tolist(),
            "slices": [{"expiry_years": expiry(s), "w": total_variance(k, **five(s)).tolist(),
                        "vol": np.sqrt(total_variance(k, **five(s)) / expiry(s)).tolist()} for s in surface["slices"]],
            "gaps": [gap_function(earlier, later)(k).tolist() for earlier, later in pairs_of(surface)]}


def file_surfaces() -> list[dict]:
    """Every surface of golden/svi-known-answers.json that is written out there, resolved to its slices."""
    doc, slices = read_golden("svi-known-answers.json"), read_golden("svi_slice.json")
    in_file = {s["label"]: s for s in slices["slices"] + slices["edge_slices"]}

    def resolve(entry: dict) -> dict:
        if "slice" not in entry:
            return entry
        named = in_file[entry["slice"]]
        return {**five(named), "expiry_years": entry.get("expiry_years", years(named))}

    return [{"label": s["label"], "slices": [resolve(entry) for entry in s["slices"]]} for s in doc["surfaces"] if "slices" in s]


def known_answers(surfaces: list[dict]) -> dict:
    """C4, C5 and C6: this script's calendar scan, join and scan between expiries against the library's own."""
    doc = read_golden("svi-known-answers.json")
    by_label = {s["label"]: s for s in surfaces}
    numbers = locations = 0.0
    exact, pairs, stretches = True, 0, 0
    for entry in doc["calendar_scans"]:
        if entry["surface"] not in by_label:
            continue
        mine = calendar_scan(by_label[entry["surface"]])
        exact = exact and mine["verdict"] == entry["verdict"] and len(mine["pairs"]) == len(entry["pairs"])
        for own, theirs in zip(mine["pairs"], entry["pairs"]):
            pairs += 1
            exact = exact and all(own[key] == theirs[key] for key in ("later_left_wing_flatter", "later_right_wing_flatter"))
            exact = exact and len(own["negative_stretches"]) == len(theirs["negative_stretches"])
            numbers = max(numbers, scaled_difference(own["least_gap"], theirs["least_gap"]) / theirs["tolerance"])
            locations = max(locations, abs(own["least_gap_at"] - theirs["least_gap_at"]))
            for a, b in zip(own["negative_stretches"], theirs["negative_stretches"]):
                stretches += 1
                exact = exact and all(a[key] == b[key] for key in ("lower_is_range_end", "upper_is_range_end"))
                numbers = max(numbers, *(scaled_difference(a[key], b[key]) / theirs["tolerance"] for key in ("lower", "upper")))

    reference = by_label[doc["join"]["surface"]]
    join = 0.0
    for point in doc["join"]["points"]:
        k, T = point["k"], point["expiry_years"]
        w, slope, curvature = (float(x) for x in joined(reference, k, T))
        g = float(butterfly_from(k, w, slope, curvature))
        mine = {"total_variance": w, "vol": sqrt(w / T), "slope": slope, "curvature": curvature, "g": g,
                "density": float(density_from(k, w, g))}
        join = max(join, *(scaled_difference(mine[key], point[key]) for key in mine))

    between_numbers = between_locations = 0.0
    between_exact = True
    for point in doc["butterfly_between_expiries"]["points"]:
        mine = smile_scan(by_label[doc["butterfly_between_expiries"]["surface"]], point["expiry_years"])
        between_exact = between_exact and mine["verdict"] == point["verdict"] and mine["negative_stretches"] == point["negative_stretches"]
        between_numbers = max(between_numbers, scaled_difference(mine["least_g"], point["least_g"]))
        between_locations = max(between_locations, abs(mine["least_g_at"] - point["least_g_at"]))
    return {"file": "golden/svi-known-answers.json", "what_it_is": "the library's own results, not an independent oracle's",
            "calendar_scans": {"surfaces": len(by_label), "pairs": pairs, "stretches": stretches,
                               "largest_difference_in_a_number_over_its_tolerance": numbers,
                               "largest_difference_in_where_the_gap_is_least": locations,
                               "location_tolerance": doc["location_tolerance"], "verdicts_and_flags_the_same": exact},
            "join": {"points": len(doc["join"]["points"]), "numbers_at_each": 6, "largest_difference": join,
                     "tolerance": doc["join"]["tolerance"]},
            "butterfly_between_expiries": {"points": len(doc["butterfly_between_expiries"]["points"]),
                                           "largest_difference_in_least_g": between_numbers,
                                           "tolerance": doc["known_answer_tolerance"],
                                           "largest_difference_in_where": between_locations,
                                           "verdicts_and_stretches_the_same": between_exact},
            "written_out_surfaces_are_the_files": all(
                [{**five(s), "expiry_years": expiry(s)} for s in surface["slices"]]
                == [{**five(s), "expiry_years": expiry(s)} for s in by_label[surface["label"]]["slices"]] for surface in WORKED)}


def on_the_market() -> dict:
    """C8: QuantLib's four fitted slices of the generated market. Read, not fitted."""
    doc = read_golden("svi-known-answers.json")
    surface = {"label": "the market's fitted slices", "slices": read_golden("svi_fit.json")["slices"]}
    report = calendar_scan(surface)
    librarys = next(entry for entry in doc["calendar_scans"] if entry["surface"] == "fitted")
    return {"file": "golden/svi_fit.json", "slices": [{"expiry_days": s["expiry_days"], **five(s)} for s in surface["slices"]],
            "calendar_scan": report, "two_ways": two_ways(surface), "between_expiries": between_expiries(surface, FRACTIONS),
            "whole_surface": whole_surface(surface, 7),
            "the_librarys_own_fit": {
                "least_gaps": [pair["least_gap"] for pair in librarys["pairs"]], "verdict": librarys["verdict"],
                "largest_difference_in_a_least_gap_over_its_tolerance":
                    max(abs(own["least_gap"] - theirs["least_gap"]) / theirs["tolerance"]
                        for own, theirs in zip(report["pairs"], librarys["pairs"]))}}


# --- run -----------------------------------------------------------------------------------------------


def worked(surface: dict) -> dict:
    report = calendar_scan(surface)
    return {**surface, "calendar_scan": report, "two_ways": two_ways(surface), "the_join": the_join(surface),
            "slice_scans": [{key: value for key, value in scan(five(s)).items() if key in ("least_g", "least_g_at", "verdict")}
                            for s in surface["slices"]],
            "negative_stretches_in_strikes_over_forward": [[{"lower": exp(s["lower"]), "upper": exp(s["upper"])}
                                                            for s in pair["negative_stretches"]] for pair in report["pairs"]],
            "far_crossings": [far_crossings(earlier, later) for earlier, later in pairs_of(surface)],
            "curve": curves(surface, CURVE_GRIDS[surface["label"]])}


def run(params: dict) -> tuple[dict, dict]:
    reference_pair = (REFERENCE["slices"][1], REFERENCE["slices"][2])     # 182 days to 365
    res = {
        "through_total_variance": through_total_variance(),
        "calendar_spreads": {"reference_182_to_365_days": [calendar_spread(*reference_pair, k) for k in SPREAD_K],
                             "crosses_near_the_money": [calendar_spread(*CROSSES["slices"], k) for k in SPREAD_K],
                             "worth_at_the_nearer_expiry": [worth_at_the_nearer_expiry(*CROSSES["slices"], 0.0),
                                                            worth_at_the_nearer_expiry(*reference_pair, 0.0)]},
        "worked": [worked(s) for s in WORKED],
        "reference": {"whole_surface": whole_surface(REFERENCE, 7), "vol_against_expiry": vol_against_expiry(REFERENCE),
                      "between_expiries": between_expiries(REFERENCE, FRACTIONS),
                      "join_by_hand": join_by_hand(REFERENCE),
                      "at_the_files_expiries": [{"expiry_days": days, **{key: value for key, value in smile_scan(REFERENCE, days / 365.0).items()
                                                                         if key in ("least_g", "least_g_at", "verdict")}} for days in BETWEEN_DAYS]},
        "brought_in": brought_in(BROUGHT_IN),
        "brought_in_two_ways": two_ways(BROUGHT_IN),
        "search": search(params["search"]["pairs_quick"] if params["quick"] else params["search"]["pairs"]),
        "ssvi": ssvi(params["ssvi"]),
    }
    environment = {"numpy": np.__version__}
    if not params["quick"]:
        surfaces = file_surfaces()
        res["known_answers"] = known_answers(surfaces)
        res["file_surfaces_two_ways"] = [two_ways(s) for s in surfaces]
        res["market"] = on_the_market()
        res["ssvi"]["market"] = ssvi_against_the_market(params["ssvi"])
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

    reference, crosses, flatter = res["worked"]

    # C1 a price depends on its expiry only through total variance.
    table = res["through_total_variance"]["rows"]
    add("C1 2.9's formula at four expiries gives one call over the share price, at each of nine (k, w)",
        max(row["largest_difference_between_expiries"] for row in table), 0.0, 1e-14)
    add("C1 and a put at k is e^k times a call at -k", max(row["largest_difference_of_the_put"] for row in table), 0.0, 1e-14)
    at_the_forward = next(row for row in table if row["k"] == 0.0 and row["w"] == 0.04)
    add("C1 at the forward with w = 0.04 the call is 0.07966 of the forward", at_the_forward["call_over_forward"], 0.07966, 5e-6)
    truth("C1 at volatilities of 0.4, 0.2828, 0.2 and 0.1414 for expiries of 0.25, 0.5, 1 and 2 years",
          all(abs(vol * vol * T - 0.04) < 1e-15 for vol, T in zip(at_the_forward["vols"], TABLE_YEARS)))
    add("C1 the call rises with w at the rate n(d+) / (2 sqrt(w)): the closed form is a central difference, at each of the nine",
        max(abs(row["slope_in_w_by_difference"] / row["slope_in_w"] - 1.0) for row in table), 0.0, 1e-6)
    add("C1 which at the forward with w = 0.04 is 0.9924", at_the_forward["slope_in_w"], 0.9924, 5e-5)
    truth("C1 and is above zero at every one", all(row["slope_in_w"] > 0.0 for row in table))
    truth("C1 at each k the call rises at every step of a ladder of w from 0.005 to 0.5", res["through_total_variance"]["rises_with_w_at_each_k"])

    # C2 a calendar spread.
    spreads = res["calendar_spreads"]
    passing = {row["k"]: row for row in spreads["reference_182_to_365_days"]}
    crossing_ = {row["k"]: row for row in spreads["crosses_near_the_money"]}
    add("C2 reference, 182 to 365 days, at the forward: the nearer strike is 102.52", passing[0.0]["nearer"]["strike"], 102.52, 5e-3)
    add("C2 and the further 105.13", passing[0.0]["further"]["strike"], 105.13, 5e-3)
    add("C2 the nearer call costs 4.5146 today", passing[0.0]["nearer"]["price_today"], 4.5146, 5e-5)
    add("C2 the further 7.4853", passing[0.0]["further"]["price_today"], 7.4853, 5e-5)
    add("C2 so the spread costs 2.9707", passing[0.0]["cost_today"], 2.9707, 5e-5)
    add("C2 at k = -0.3, in puts, it costs 0.8133", passing[-0.3]["cost_today"], 0.8133, 5e-5)
    add("C2 at k = 0.25 it costs 0.3109", passing[0.25]["cost_today"], 0.3109, 5e-5)
    add("C2 where the slices cross, at the forward, total variance is 0.030 at half a year", crossing_[0.0]["nearer"]["w"], 0.030, 1e-15)
    add("C2 and 0.027 at a year", crossing_[0.0]["further"]["w"], 0.027, 1e-15)
    add("C2 the nearer call costs 6.9013", crossing_[0.0]["nearer"]["price_today"], 6.9013, 5e-5)
    add("C2 the further 6.5479", crossing_[0.0]["further"]["price_today"], 6.5479, 5e-5)
    add("C2 so the spread costs -0.3533: less than nothing", crossing_[0.0]["cost_today"], -0.3533, 5e-5)
    add("C2 at k = -0.3 the same two slices give a spread that costs 0.1141", crossing_[-0.3]["cost_today"], 0.1141, 5e-5)
    add("C2 and at k = 0.25, 0.1634", crossing_[0.25]["cost_today"], 0.1634, 5e-5)
    for row in list(passing.values()) + list(crossing_.values()):
        truth(f"C2 the spread's cost has the sign of the gap in total variance (k = {row['k']:g}, gap {row['gap']:.4f})",
              (row["cost_today"] < 0.0) == (row["gap"] < 0.0))
    for worth in spreads["worth_at_the_nearer_expiry"]:
        name = f"C2 strikes {worth['nearer_strike']:.2f} and {worth['further_strike']:.2f}"
        add(f"{name}: the further strike discounted to the nearer expiry is the nearer strike",
            worth["further_strike_discounted_to_the_nearer_expiry"], worth["nearer_strike"], 1e-10)
        add(f"{name}: at the nearer expiry the further call is never worth less than the nearer pays, at five volatilities",
            min(min(row["least_value"] for row in worth["least_by_vol"]), 0.0), 0.0, 1e-10)
        truth(f"{name}: and with a volatility of 3 it is worth more at every share price", worth["least_by_vol"][-1]["least_value"] > 1.0)

    # C3 the test two ways.
    ways = [entry["two_ways"] for entry in res["worked"]] + [res["brought_in_two_ways"], res["ssvi"]["two_ways"]]
    for entry in ways:
        add(f"C3 {entry['label']}: the sign of the gap is the sign of a calendar spread's price at every point compared",
            entry["signs_that_differ"], 0, 0)
        truth(f"C3 {entry['label']}: and every point of the scan is compared", entry["signs_compared"] == entry["points"])
    add("C3 the reference surface has no negative point", reference["two_ways"]["negative_among_those_compared"], 0, 0)
    add("C3 the surface that crosses has 55", crosses["two_ways"]["negative_among_those_compared"], 55, 0)
    truth("C2 so where the slices cross the spread costs less than nothing at k of -0.05, 0 and 0.05 and more than nothing at the other four",
          [k for k, row in crossing_.items() if row["cost_today"] < 0.0] == [-0.05, 0.0, 0.05])

    # C4 where they fail.
    pairs = reference["calendar_scan"]["pairs"]
    for pair, (gap, at) in zip(pairs, ((0.005094, 0.25), (0.007354, 1.72), (0.021996, 0.915))):
        add(f"C4 reference, from {pair['earlier_expiry_years']:.4g} years: the least gap is {gap}", pair["least_gap"], gap, 5e-7)
        add(f"C4 at k = {at}", pair["least_gap_at"], at, 1e-12)
    truth("C4 so the scan finds nothing on the reference surface", reference["calendar_scan"]["verdict"] == "noneFound")
    pair = crosses["calendar_scan"]["pairs"][0]
    add("C4 where the slices cross the least gap is -0.003", pair["least_gap"], -0.003, 1e-15)
    add("C4 at the forward", pair["least_gap_at"], 0.0, 1e-12)
    truth("C4 in one stretch", len(pair["negative_stretches"]) == 1)
    add("C4 from k = -0.0681", pair["negative_stretches"][0]["lower"], -0.0681, 5e-5)
    add("C4 to k = 0.0681", pair["negative_stretches"][0]["upper"], 0.0681, 5e-5)
    in_strikes = crosses["negative_stretches_in_strikes_over_forward"][0][0]
    add("C4 which is strikes from 0.9341 of the forward", in_strikes["lower"], 0.9341, 5e-5)
    add("C4 to 1.0705 of it", in_strikes["upper"], 1.0705, 5e-5)
    truth("C4 with neither later wing flatter: the two slices have the same wings",
          not pair["later_left_wing_flatter"] and not pair["later_right_wing_flatter"]
          and pair["later_left_wing_slope"] == pair["earlier_left_wing_slope"])
    truth("C4 so the verdict is that the slices cross", crosses["calendar_scan"]["verdict"] == "slicesCross")
    pair = flatter["calendar_scan"]["pairs"][0]
    add("C4 with the later wings flatter the least gap on the range is 0.1640", pair["least_gap"], 0.1640, 5e-5)
    add("C4 at the range's lower end", pair["least_gap_at"], -2.5, 1e-12)
    truth("C4 and no scanned point has the later slice lower", not pair["negative_stretches"])
    truth("C4 but both later wings are flatter, 0.04 against 0.05",
          pair["later_left_wing_flatter"] and pair["later_right_wing_flatter"]
          and pair["later_left_wing_slope"] == 0.04 and pair["earlier_left_wing_slope"] == 0.05)
    truth("C4 which is the verdict, and comes first", flatter["calendar_scan"]["verdict"] == "laterWingFlatter")
    far = {row["side"]: row for row in flatter["far_crossings"][0]}
    add("C4 the later slice goes below the earlier at k = -18.90", far["left"]["k"], -18.90, 5e-3)
    add("C4 and at k = 19.10", far["right"]["k"], 19.10, 5e-3)
    truth("C4 which is a strike more than a hundred million times the forward", far["right"]["strike_over_forward"] > 1e8)

    truth("C4 on all three surfaces every slice passes 4.4's butterfly scan on its own",
          all(report["verdict"] == "noneFound" for entry in res["worked"] for report in entry["slice_scans"]))
    for report, quoted in zip(crosses["slice_scans"], (0.2672, 0.2739)):
        add(f"C4 where the slices cross, a slice's least g is {quoted}", report["least_g"], quoted, 5e-5)

    # C5 the join.
    for entry in res["worked"]:
        add(f"C5 {entry['label']}: between two slices total variance moves at one rate, the gap over the time between them",
            max(pair["largest_difference_of_a_step_from_the_rate"] for pair in entry["the_join"]["pairs"]), 0.0, 1e-13)
        truth(f"C5 {entry['label']}: and falls exactly at the points where the later slice is lower",
              all(pair["falls_exactly_where_the_gap_is_negative"] for pair in entry["the_join"]["pairs"]))
    add("C5 on the reference surface that is nowhere", sum(pair["points_where_it_falls_at_some_step"] for pair in reference["the_join"]["pairs"]), 0, 0)
    add("C5 where the slices cross it is 55 points", crosses["the_join"]["pairs"][0]["points_where_it_falls_at_some_step"], 55, 0)
    add("C5 and at the forward total variance there falls by 0.006 a year", crosses["the_join"]["pairs"][0]["least_rate"], -0.006, 1e-15)
    whole = res["reference"]["whole_surface"]
    add("C5 across the reference surface a week at a time, 94 expiries", whole["expiries"], 94, 0)
    truth("C5 total variance rises from each to the next at every k of the scan", whole["least_rise_between_two_of_them"] > 0.0)
    against = res["reference"]["vol_against_expiry"]
    low = next(row for row in against["table"] if row["k"] == -0.3)["by_slice"]
    for row, (w, vol) in zip(low, ((0.01499, 0.2452), (0.02933, 0.2425), (0.05791, 0.2407), (0.10722, 0.2315))):
        add(f"C5 at k = -0.3 and {row['expiry_years']:.4g} years total variance is {w}", row["w"], w, 5e-6)
        add(f"C5 and the volatility {vol}", row["vol"], vol, 5e-5)
    by_hand = next(row for row in res["reference"]["join_by_hand"] if row["expiry_days"] == 273 and row["k"] == 0.0)
    add("C5 at 273 days, 0.4973 of the way from 182 to 365", by_hand["fraction"], 0.4973, 5e-5)
    add("C5 total variance at the forward is 0.02400, between 0.01282 and 0.03531", by_hand["w"], 0.02400, 5e-6)
    add("C5 which is the line", by_hand["w"], (1.0 - by_hand["fraction"]) * by_hand["w_earlier"] + by_hand["fraction"] * by_hand["w_later"], 1e-17)
    add("C5 and a volatility of 0.1791", by_hand["vol"], 0.1791, 5e-5)
    truth("C5 so there the volatility falls at each longer expiry while total variance rises",
          all(b["vol"] < a["vol"] and b["w"] > a["w"] for a, b in zip(low, low[1:])))
    add("C5 total variance rises at all 6,003 points of the three pairs", against["points_where_total_variance_rises"], 6003, 0)
    add("C5 and at 5,250 of them the volatility falls", against["of_which_volatility_falls"], 5250, 0)

    # C6 the butterfly test between expiries.
    smiles = res["reference"]["between_expiries"]
    add("C6 reference: 27 joined smiles, nine between each pair", smiles["smiles"], 27, 0)
    add("C6 none fails", smiles["that_fail"], 0, 0)
    add("C6 the least g among them is 0.2745", smiles["least_g"], 0.2745, 5e-5)
    for row, quoted in zip(res["reference"]["at_the_files_expiries"], (0.2765, 0.3005, 0.3398)):
        add(f"C6 reference at {row['expiry_days']} days: the least g is {quoted}", row["least_g"], quoted, 5e-5)
    brought = res["brought_in"]
    for report, quoted in zip(brought["scans"], (0.0794, 0.1355)):
        truth("C6 a pair written out here: the slice's own scan finds nothing", report["verdict"] == "noneFound")
        add(f"C6 with a least g of {quoted}", report["least_g"], quoted, 5e-5)
    truth("C6 no wing is at 2: the steepest is 1.04",
          max(max(report["left_wing_slope"], report["right_wing_slope"]) for report in brought["scans"]) == 1.04)
    truth("C6 the calendar scan finds nothing either", brought["calendar_scan"]["verdict"] == "noneFound")
    add("C6 with a least gap of 0.2969", brought["calendar_scan"]["pairs"][0]["least_gap"], 0.2969, 5e-5)
    add("C6 of 99 smiles between the two", brought["between"]["smiles"], 99, 0)
    add("C6 72 fail the scan", brought["between"]["that_fail"], 72, 0)
    add("C6 from 2% of the way", brought["between"]["fail_from_fraction"], 0.02, 1e-12)
    add("C6 to 73% of the way", brought["between"]["fail_to_fraction"], 0.73, 1e-12)
    add("C6 the lowest g among them is -0.2842", brought["between"]["least_g"], -0.2842, 5e-5)
    add("C6 at k = -2.0025", brought["between"]["least_g_at"], -2.0025, 1e-12)
    add("C6 31% of the way", brought["between"]["at_fraction"], 0.31, 1e-12)
    stretch = brought["worst_smile"]["negative_stretches"]
    truth("C6 that smile has a negative density from the range's lower end", len(stretch) == 1 and stretch[0]["lower_is_range_end"])
    add("C6 to k = -1.858", stretch[0]["upper"], -1.858, 5e-4)
    outside = brought["earlier_slice_on_the_wide_range"]["negative_stretches"]
    truth("C6 on a wider range the earlier slice has one negative stretch itself", len(outside) == 1)
    add("C6 from k = -6.434", outside[0]["lower"], -6.434, 5e-4)
    add("C6 to k = -2.558, just outside the range scanned", outside[0]["upper"], -2.558, 5e-4)
    found = res["search"]
    add("C6 a seeded search: pairs of slices that pass on the wider range and do not cross",
        found["pairs_tested"], params["search"]["pairs_quick" if params["quick"] else "pairs"], 0)
    add("C6 of those, the pairs with a joined smile that fails", found["pairs_with_a_joined_smile_that_fails"], 0, 0)
    truth("C6 and no joined smile's least g is below the lesser of its two slices', beyond rounding",
          found["least_of_joined_least_g_less_the_lesser_of_the_two_slices"] > -1e-12)

    # C7 SSVI.
    surface = res["ssvi"]
    add("C7 seven numbers in the surface", surface["numbers_in_the_surface"], 7, 0)
    add("C7 against twenty in four raw slices", surface["numbers_in_as_many_raw_slices"], 20, 0)
    add("C7 eta (1 + |rho|) is 0.85, below 2", surface["eta_times_1_plus_abs_rho"], 0.85, 1e-15)
    for row, (wing, squared, g) in zip(surface["slices"], ((0.0754, 0.4217, 0.2816), (0.1090, 0.4180, 0.2958),
                                                           (0.1592, 0.4101, 0.3174), (0.2304, 0.3938, 0.3497))):
        name = f"C7 {row['expiry_days']} days"
        add(f"{name}: the raw slice is equation 4.1 at every point of the scan", row["largest_difference_of_the_raw_slice_from_equation_4_1"], 0.0, 1e-15)
        add(f"{name}: total variance at the forward is theta", row["w_at_the_forward"], row["theta"], 1e-15)
        add(f"{name}: the slope at the forward is rho theta phi", row["slope_at_the_forward"], row["rho_theta_phi"], 1e-15)
        truth(f"{name}: the wings' slopes are theta phi (1 -+ rho) / 2",
              all(abs(row["wing_slopes"][side] - row["wing_slopes_from_theta_phi"][side]) < 1e-15 for side in ("left", "right")))
        truth(f"{name}: condition 2, the slope of theta phi is between zero and its bound", 0.0 <= row["slope_of_theta_phi"] <= row["its_upper_bound"])
        add(f"{name}: condition 3, theta phi (1 + |rho|) is {wing}, below 4", row["theta_phi_times_1_plus_abs_rho"], wing, 5e-5)
        add(f"{name}: condition 4, theta phi^2 (1 + |rho|) is {squared}, no more than 4", row["theta_phi_squared_times_1_plus_abs_rho"], squared, 5e-5)
        truth(f"{name}: the butterfly scan finds nothing", row["scan"]["verdict"] == "noneFound")
        add(f"{name}: with a least g of {g}", row["scan"]["least_g"], g, 5e-5)
    truth("C7 condition 1: theta rises with the expiry", all(b["theta"] > a["theta"] for a, b in zip(surface["slices"], surface["slices"][1:])))
    grid = surface["conditions_on_a_grid_of_theta"]
    truth("C7 on 401 theta from 0.0001 to 10 the slope of theta phi is above zero", grid["least_slope_of_theta_phi"] > 0.0)
    add("C7 and at most 0.1429 of its bound", grid["largest_slope_of_theta_phi_over_its_upper_bound"], 0.1429, 5e-5)
    add("C7 theta phi (1 + |rho|) is at most 0.8104", grid["largest_theta_phi_times_1_plus_abs_rho"], 0.8104, 5e-5)
    add("C7 theta phi^2 (1 + |rho|) is at most 0.4250", grid["largest_theta_phi_squared_times_1_plus_abs_rho"], 0.4250, 5e-5)
    add("C7 the closed-form slope of theta phi is a central difference",
        grid["closed_form_slope_largest_relative_difference_from_a_central_difference"], 0.0, 1e-6)
    truth("C7 the calendar scan finds nothing between the four slices", surface["calendar_scan"]["verdict"] == "noneFound")
    for pair, quoted in zip(surface["calendar_scan"]["pairs"], (0.003955, 0.008789, 0.019095)):
        add(f"C7 from {pair['earlier_expiry_years']:.4g} years the least gap is {quoted}", pair["least_gap"], quoted, 5e-7)
    add("C7 27 SSVI slices at theta between the four", surface["between_expiries"]["smiles"], 27, 0)
    add("C7 none fails the butterfly scan", surface["between_expiries"]["that_fail"], 0, 0)
    truth("C7 and over 201 theta from the first to the last total variance rises at every k of the scan",
          surface["as_theta_rises"]["least_rise_in_total_variance_between_two_of_them"] > 0.0)

    if params["quick"]:
        return checks

    # The reference files.
    known = res["known_answers"]
    truth("the three surfaces written out here are the reference file's", known["written_out_surfaces_are_the_files"])
    scans = known["calendar_scans"]
    add("C4 the library's calendar scans of the six surfaces the file writes out, eight pairs", scans["pairs"], 8, 0)
    add("C4 this script's scan gives the library's numbers, each within its tolerance", scans["largest_difference_in_a_number_over_its_tolerance"], 0.0, 1.0)
    add("C4 and finds each least gap where the library does", scans["largest_difference_in_where_the_gap_is_least"], 0.0, scans["location_tolerance"])
    truth("C4 with the same verdict and the same flags on every surface", scans["verdicts_and_flags_the_same"])
    add("C5 the library's join at nine points between expiries: six numbers at each", known["join"]["largest_difference"], 0.0, known["join"]["tolerance"])
    between_ = known["butterfly_between_expiries"]
    add("C6 the library's scan of the joined smile at three expiries: the least g", between_["largest_difference_in_least_g"], 0.0, between_["tolerance"])
    truth("C6 with the same verdict", between_["verdicts_and_stretches_the_same"])
    file_ways = res["file_surfaces_two_ways"]
    add("C3 over the file's six surfaces no sign differs", sum(entry["signs_that_differ"] for entry in file_ways), 0, 0)
    add("C3 at 14,007 points compared", sum(entry["signs_compared"] for entry in file_ways), 14007, 0)
    add("C3 of which 3,011 are negative", sum(entry["negative_among_those_compared"] for entry in file_ways), 3011, 0)
    same = next(entry for entry in file_ways if entry["label"] == "the same five numbers twice")
    truth("C3 the surface with the same five numbers twice has a gap of zero at every point, and all 2,001 are left out",
          same["left_out_as_rounding"] == same["points"] == 2001)

    # C8 on the generated market, and SSVI against it.
    market = res["market"]
    truth("C8 the calendar scan finds nothing between QuantLib's four fitted slices", market["calendar_scan"]["verdict"] == "noneFound")
    for pair, (gap, at) in zip(market["calendar_scan"]["pairs"], ((0.005092, 0.49), (0.011299, 0.4625), (0.021723, 0.895))):
        add(f"C8 from {pair['earlier_expiry_years']:.4g} years the least gap is {gap}", pair["least_gap"], gap, 5e-7)
        add(f"C8 at k = {at}", pair["least_gap_at"], at, 1e-12)
        truth("C8 and neither later wing is flatter", not pair["later_left_wing_flatter"] and not pair["later_right_wing_flatter"])
    truth("C8 the 91-day slice's right wing is all but flat, a slope under 1e-7",
          market["calendar_scan"]["pairs"][0]["earlier_right_wing_slope"] < 1e-7)
    add("C8 no sign differs between the gap and a calendar spread's price", market["two_ways"]["signs_that_differ"], 0, 0)
    add("C8 at 6,003 points", market["two_ways"]["signs_compared"], 6003, 0)
    add("C8 the library's own fit of the same market has least gaps within its file's tolerance of these",
        market["the_librarys_own_fit"]["largest_difference_in_a_least_gap_over_its_tolerance"], 0.0, 1.0)
    truth("C8 a week at a time across the market's surface total variance rises at every k of the scan",
          market["whole_surface"]["least_rise_between_two_of_them"] > 0.0)
    add("C6 the market: 27 joined smiles", market["between_expiries"]["smiles"], 27, 0)
    add("C6 none fails", market["between_expiries"]["that_fail"], 0, 0)
    add("C6 the least g among them is 0.3000", market["between_expiries"]["least_g"], 0.3000, 5e-5)
    quotes = surface["market"]
    add("C7 the market has 81 quotes", quotes["quotes"], 81, 0)
    for row in quotes["rows"]:
        add(f"C7 {row['expiry_days']} days: theta is the fitted slice's total variance at the forward, to four figures",
            row["theta"], row["fitted_slices_w_at_the_forward"], THETA_FIGURES)
    add("C7 the SSVI surface, not fitted, is 0.0189 of volatility from a quote at worst", quotes["largest_vol_gap"], 0.0189, 5e-5)
    worst = max(quotes["rows"], key=lambda row: row["largest_vol_gap"])
    truth("C7 at the strike of 70 at 91 days", worst["expiry_days"] == 91 and worst["at_strike"] == 70.0)
    for row, quoted in zip(quotes["rows"][1:], (0.0083, 0.0072, 0.0053)):
        add(f"C7 {row['expiry_days']} days: within {quoted} at worst", row["largest_vol_gap"], quoted, 5e-5)
    return checks


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--quick", action="store_true",
                        help="snippet check: the arithmetic on the surfaces written out, a shorter search, without golden/, no JSON written")
    args = parser.parse_args()

    params = {
        "quick": args.quick,
        "formula": "calendar: w(k, T2) >= w(k, T1) for T2 > T1 at every k; "
                   "join: w(k, T) = (1 - t) w1(k) + t w2(k), t = (T - T1) / (T2 - T1); "
                   "SSVI: w(k, theta) = (theta / 2) (1 + rho phi k + sqrt((phi k + rho)^2 + 1 - rho^2)), "
                   "phi(theta) = eta / (theta^gamma (1 + theta)^(1 - gamma))",
        "surfaces": WORKED + [BROUGHT_IN], "ssvi": SSVI, "market": MARKET, "scan": SCAN,
        "table_k": list(TABLE_K), "table_w": list(TABLE_W), "table_years": list(TABLE_YEARS),
        "spread_k": list(SPREAD_K), "share_prices_over_strike": list(SHARE_PRICES_OVER_STRIKE), "vols_then": list(VOLS_THEN),
        "gap_rounding": GAP_ROUNDING, "fractions": list(FRACTIONS), "between_days": list(BETWEEN_DAYS),
        "wide": {key: list(value) if isinstance(value, tuple) else value for key, value in WIDE.items()},
        "search": {key: list(value) if isinstance(value, tuple) else value for key, value in SEARCH.items()},
        "theta_grid": list(THETA_GRID),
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
