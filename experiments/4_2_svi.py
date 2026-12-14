"""SVI -- the experiment behind page 4.2.

Serves page 4.2 (docs/quant-learn-index-v1.md): the five parameters of an SVI
slice and what each does to the smile. A slice is one expiry's smile, written
as total variance w (volatility squared times the expiry in years) against
k = ln(K / F), the log of the strike over the forward:

    w(k) = a + b (rho (k - m) + sqrt((k - m)^2 + sigma^2))

The base slice is `skew-365d` of golden/svi_slice.json: (a, b, rho, m, sigma) =
(0.016, 0.045, -0.8, 0.2, 0.18) at one year.

  C1  The formula is QuantLib's. `total_variance` below reproduces all 507
      volatilities of golden/svi_slice.json, which QuantLib's SviSmileSection
      wrote, and a live SviSmileSection at the same points. QuantLib takes the
      five in the order a, b, sigma, rho, m, so they are handed over by name,
      through the function the file's generator uses.
  C2  The shape in closed form. Far out, each side is a straight line: slope
      -b (1 - rho) on the left and b (1 + rho) on the right. The smile is
      lowest at k = m - rho sigma / sqrt(1 - rho^2), where it is
      a + b sigma sqrt(1 - rho^2). At k = m the level is a + b sigma, the slope
      b rho and the curvature b / sigma. Each is held to a measurement that
      does not use it: a difference quotient far out, a minimiser, finite
      differences. On the base slice and on the eleven slices of the file.
  C3  One parameter at a time. Six changes to the base slice, each with what
      moves and what does not. a lifts total variance by the same amount at
      every strike, which is not the same amount of volatility. m slides the
      smile along k. Changing the sign of rho reflects it about k = m. b and
      sigma each do more than one thing.
  C4  The limits. As sigma goes to 0 the smile tends to its two straight
      lines, a V with its corner at (m, a). As rho goes to -1 the right wing
      goes flat and the lowest point runs off to the right. As b goes to 0 the
      smile goes flat at a.
  C5  The five numbers overlap. At the twelve strikes of the market's ladder
      that lie below the one-year forward, the base slice's volatilities
      respond to the five parameters in nearly dependent ways: one combination
      of moves changes them by under 0.0001 while it changes rho by 0.05 and
      the volatilities above the forward by more than ten times as much.
      Nothing is fitted here.
  C6  On the generated market. QuantLib's fitted slice at 365 days, read from
      golden/svi_fit.json, against that expiry's 23 quotes: the largest gap
      and where. The base slice is that fit in round numbers.
  C7  Where the shape comes from. Gatheral and Jacquier (2011) show that the
      Heston model's implied variance at the strike F exp(x T) tends, as the
      expiry T grows, to a curve in x that is SVI. `heston_limit_variance` is
      that curve; QuantLib's Heston prices at 2, 10, 20 and 50 years close on
      it. At the market's one-year expiry the limit's own slice is nowhere
      near the quotes: the limit explains the shape, and the five numbers still
      have to be found.
  D12 Fixtures for the demo: the base slice and each change of C3 on one grid
      of k.

Run from the repository root:

    uv run experiments/4_2_svi.py [--quick]

Nothing here is random, so there is no seed. --quick is for the learn site's
build-time snippet check (I3), where there is no QuantLib and no golden/: it
asserts the claims that are arithmetic on the base slice and writes NO JSON --
the committed result is the full run.
"""

from __future__ import annotations

import argparse
import importlib
import json
import sys
from math import exp, log, sqrt
from pathlib import Path

import numpy as np

PAGE = "4.2"
HERE = Path(__file__).resolve().parent
GOLDEN = HERE.parent / "golden"

PARAMETERS = ("a", "b", "rho", "m", "sigma")
BASE = {"label": "skew-365d", "a": 0.016, "b": 0.045, "rho": -0.8, "m": 0.2, "sigma": 0.18, "expiry_days": 365}

# C3: one parameter moved, the others held. `moves` names what changes among the closed
# forms of `shape`; everything else must not.
VARIATIONS = [
    {"label": "a + 0.01", "parameter": "a", "value": 0.026,
     "moves": {"lowest_w", "vertex_w"}},
    {"label": "b doubled", "parameter": "b", "value": 0.09,
     "moves": {"left_slope", "right_slope", "lowest_w", "vertex_w", "vertex_slope", "vertex_curvature"}},
    {"label": "rho to +0.8", "parameter": "rho", "value": 0.8,
     "moves": {"left_slope", "right_slope", "lowest_k", "vertex_slope"}},
    {"label": "rho to -0.4", "parameter": "rho", "value": -0.4,
     "moves": {"left_slope", "right_slope", "lowest_k", "lowest_w", "vertex_slope"}},
    {"label": "m + 0.1", "parameter": "m", "value": 0.3,
     "moves": {"lowest_k", "vertex_k"}},
    {"label": "sigma doubled", "parameter": "sigma", "value": 0.36,
     "moves": {"lowest_k", "lowest_w", "vertex_w", "vertex_curvature"}},
]
READ_AT = (-0.5, 0.0, 0.5)                      # the k at which each smile's volatility is tabled
GRID = np.arange(-20, 21) / 20.0                # k from -1 to 1 in steps of 0.05; k = m is on it

# The step of every finite difference here, as a fraction of the slice's sigma.
DIFFERENCE_STEP = 1e-4

# C5 and C6: the generated market's one-year ladder. The full run holds these to the file.
MARKET = {"spot": 100.0, "rate": 0.05, "expiry_days": 365, "strikes": [float(K) for K in range(50, 161, 5)]}
OVERLAP_RHO_STEP = 0.05
BASIS_POINT = 1e-4                              # of volatility

# C7: the expiries at which QuantLib's Heston prices are compared with the limit, and the x.
LIMIT_EXPIRY_DAYS = (730, 3650, 7300, 18250)    # 2, 10, 20 and 50 years
LIMIT_X = (-0.1, -0.05, -0.02, 0.0, 0.02, 0.05, 0.1)


# --- the slice ---------------------------------------------------------------------------


def total_variance(k, a, b, rho, m, sigma):
    """Raw SVI: total variance at k = ln(K / F). sigma is a width in k, not a volatility."""
    x = k - m
    return a + b * (rho * x + np.sqrt(x * x + sigma * sigma))


def volatility(k, years, **five):
    return np.sqrt(total_variance(k, **five) / years)


def derivatives(k, a, b, rho, m, sigma):
    """The slope and the curvature of total variance in k."""
    x = k - m
    h = np.sqrt(x * x + sigma * sigma)
    return b * (rho + x / h), b * sigma * sigma / h ** 3


def shape(a, b, rho, m, sigma) -> dict:
    """What the five numbers say about the smile, without evaluating it."""
    root = sqrt(1.0 - rho * rho)
    return {
        "left_slope": -b * (1.0 - rho),          # of total variance against k, far below the forward
        "right_slope": b * (1.0 + rho),          # and far above it
        "lowest_k": m - rho * sigma / root,
        "lowest_w": a + b * sigma * root,
        "vertex_k": m,
        "vertex_w": a + b * sigma,
        "vertex_slope": b * rho,
        "vertex_curvature": b / sigma,
    }


def is_valid(a, b, rho, m, sigma) -> bool:
    """A slice the formula can be asked for a volatility: nothing here is about arbitrage."""
    return b >= 0.0 and abs(rho) < 1.0 and sigma > 0.0 and a + b * sigma * sqrt(1.0 - rho * rho) > 0.0


def five(slice_: dict) -> dict:
    return {name: slice_[name] for name in PARAMETERS}


def years(slice_: dict) -> float:
    return slice_["expiry_days"] / 365.0


# --- measuring a shape without its closed forms ----------------------------------------------


def central(f, k: float, h: float) -> tuple[float, float]:
    """First and second central differences of f at k."""
    below, here, above = f(k - h), f(k), f(k + h)
    return (above - below) / (2.0 * h), (above - 2.0 * here + below) / (h * h)


def golden_section(f, low: float, high: float, iterations: int = 200) -> float:
    """Where a function with one valley on [low, high] is lowest."""
    ratio = (sqrt(5.0) - 1.0) / 2.0
    c, d = high - ratio * (high - low), low + ratio * (high - low)
    for _ in range(iterations):
        if f(c) < f(d):
            high, d = d, c
            c = high - ratio * (high - low)
        else:
            low, c = c, d
            d = low + ratio * (high - low)
    return 0.5 * (low + high)


def measured_shape(a, b, rho, m, sigma) -> dict:
    """The quantities of `shape`, each from evaluations of the smile alone."""
    def f(k):
        return float(total_variance(k, a, b, rho, m, sigma))

    far, half = 1000.0, 100.0                    # in k: far beyond any strike, where only the lines are left
    lowest_k = golden_section(f, m - 50.0, m + 50.0)
    slope, curvature = central(f, m, DIFFERENCE_STEP * sigma)
    return {
        "left_slope": (f(m - far + half) - f(m - far - half)) / (2.0 * half),
        "right_slope": (f(m + far + half) - f(m + far - half)) / (2.0 * half),
        "lowest_k": lowest_k,
        "lowest_w": f(lowest_k),
        "vertex_k": m,
        "vertex_w": f(m),
        "vertex_slope": slope,
        "vertex_curvature": curvature,
    }


# How closely each closed form must match its measurement, as |difference| / max(|closed form|, 1).
SHAPE_TOLERANCE = {"left_slope": 1e-6, "right_slope": 1e-6, "lowest_k": 1e-6, "lowest_w": 1e-12,
                   "vertex_k": 0.0, "vertex_w": 1e-15, "vertex_slope": 1e-7, "vertex_curvature": 1e-4}


def scaled_difference(actual: float, reference: float) -> float:
    return abs(actual - reference) / max(abs(reference), 1.0)


def closed_forms_held(slice_: dict) -> dict:
    """C2 on one slice: the closed forms, the measurements, and the largest difference of each."""
    p, T = five(slice_), years(slice_)
    closed, measured = shape(**p), measured_shape(**p)
    # With b = 0 the smile is flat and every k is a lowest point: there is no place to compare.
    has_a_lowest_point = p["b"] > 0.0
    differences = {key: scaled_difference(measured[key], closed[key]) for key in closed
                   if has_a_lowest_point or key != "lowest_k"}
    slope, curvature = derivatives(GRID, **p)
    by_difference = [central(lambda k: float(total_variance(k, **p)), float(k), DIFFERENCE_STEP * p["sigma"]) for k in GRID]
    return {
        "label": slice_["label"], **p, "valid": is_valid(**p), "has_a_lowest_point": has_a_lowest_point,
        "expiry_years": T, "w_at_the_forward": float(total_variance(0.0, **p)),
        "vol": {"at_the_forward": float(volatility(0.0, T, **p)), "at_the_vertex": sqrt(closed["vertex_w"] / T),
                "lowest": sqrt(closed["lowest_w"] / T)},
        "closed_form": closed, "measured": measured, "difference": differences,
        "within_tolerance": all(differences[key] <= SHAPE_TOLERANCE[key] for key in differences),
        "slope_on_the_grid_largest_difference":
            max(scaled_difference(d[0], float(s)) for d, s in zip(by_difference, slope)),
        "curvature_on_the_grid_largest_difference":
            max(scaled_difference(d[1], float(c)) for d, c in zip(by_difference, curvature)),
    }


def wings(slice_: dict) -> dict:
    """How the base slice approaches its two lines, and what its volatility does out there."""
    p, T = five(slice_), years(slice_)
    closed = shape(**p)

    def row(k: float) -> dict:
        x = k - p["m"]
        line = p["a"] + (closed["left_slope"] if x < 0 else closed["right_slope"]) * x
        w = float(total_variance(k, **p))
        return {"k": k, "w": w, "line": line, "gap": w - line, "gap_times_distance": (w - line) * abs(x),
                "curvature": float(derivatives(k, **p)[1]), "vol": sqrt(w / T),
                "vol_over_root_distance": sqrt(w / T) / sqrt(abs(k)) if k else None}

    return {
        "near": [row(k) for k in (-5.0, -2.0, -1.0, -0.5, 0.5, 1.0, 2.0, 5.0)],
        "far": [row(p["m"] + sign * distance) for sign in (-1.0, 1.0) for distance in (10.0, 100.0, 1000.0)],
        "gap_times_distance_limit": 0.5 * p["b"] * p["sigma"] ** 2,
        "vol_over_root_distance_limit": {"left": sqrt(-closed["left_slope"] / T), "right": sqrt(closed["right_slope"] / T)},
    }


# --- C3: one parameter at a time ----------------------------------------------------------------


def one_at_a_time(base: dict) -> dict:
    p, T = five(base), years(base)
    base_shape = shape(**p)
    read_at = np.array(READ_AT)

    def tabled(q: dict) -> dict:
        return {"shape": shape(**q), "w": total_variance(read_at, **q).tolist(), "vol": volatility(read_at, T, **q).tolist()}

    rows = []
    for variation in VARIATIONS:
        q = {**p, variation["parameter"]: variation["value"]}
        row = {"label": variation["label"], **q, **tabled(q)}
        row["moved"] = sorted(key for key in base_shape if row["shape"][key] != base_shape[key])
        row["expected_to_move"] = sorted(variation["moves"])
        row["vol_change"] = (volatility(read_at, T, **q) - volatility(read_at, T, **p)).tolist()
        rows.append(row)

    x = np.arange(-40, 41) / 20.0                # distances from m, out to 2 on each side
    reflected = {**p, "rho": -p["rho"]}
    slid, lifted = {**p, "m": p["m"] + 0.1}, {**p, "a": p["a"] + 0.01}
    sign_changed = shape(**reflected)
    return {
        "read_at_k": list(READ_AT),
        "base": {"label": base["label"], **p, **tabled(p)},
        "variations": rows,
        "identities": {
            "reflection_largest_difference":
                float(np.max(np.abs(total_variance(p["m"] + x, **p) - total_variance(p["m"] - x, **reflected)))),
            "slide_largest_difference":
                float(np.max(np.abs(total_variance(GRID, **slid) - total_variance(GRID - 0.1, **p)))),
            "lift_largest_difference_from_0.01":
                float(np.max(np.abs(total_variance(GRID, **lifted) - total_variance(GRID, **p) - 0.01))),
            "sign_change_exchanges_the_slopes":
                sign_changed["left_slope"] == -base_shape["right_slope"]
                and sign_changed["right_slope"] == -base_shape["left_slope"],
        },
    }


# --- C4: the limits ---------------------------------------------------------------------------------


def limits(base: dict) -> dict:
    p = five(base)
    x = GRID - p["m"]
    corner = p["a"] + p["b"] * (p["rho"] * x + np.abs(x))            # the two lines, joined at (m, a)
    no_right_wing = total_variance(GRID, **{**p, "rho": -1.0})       # the formula at the limit it may not reach

    sharpen, flatten_wing, flatten = [], [], []
    for power in range(5):
        scale = 10.0 ** -power
        sigma = p["sigma"] * scale
        gap = np.abs(total_variance(GRID, **{**p, "sigma": sigma}) - corner)
        sharpen.append({"sigma": sigma, "largest_gap": float(gap.max()), "at_k": float(GRID[gap.argmax()]),
                        "b_sigma": p["b"] * sigma})

        b = p["b"] * scale
        flatten.append({"b": b, "largest_distance_from_a": float(np.max(np.abs(total_variance(GRID, **{**p, "b": b}) - p["a"])))})

    for nines in range(1, 5):
        rho = -(1.0 - 10.0 ** -nines)                                # -0.9, -0.99, -0.999, -0.9999
        q = {**p, "rho": rho}
        closed = shape(**q)
        flatten_wing.append({"rho": rho, "right_slope": closed["right_slope"], "lowest_k": closed["lowest_k"],
                             "lowest_w_less_a": closed["lowest_w"] - p["a"],
                             "largest_distance_from_the_limit": float(np.max(np.abs(total_variance(GRID, **q) - no_right_wing)))})
    return {"sigma_to_zero": sharpen, "rho_to_minus_one": flatten_wing, "b_to_zero": flatten,
            "grid": {"from": float(GRID[0]), "to": float(GRID[-1]), "step": 0.05}}


# --- C5: the five numbers overlap ------------------------------------------------------------------------


def sensitivities(k, years_, a, b, rho, m, sigma):
    """d(volatility) / d(parameter) at each k: one row a strike, one column a parameter."""
    x = k - m
    h = np.sqrt(x * x + sigma * sigma)
    of_w = np.stack([np.ones_like(k), rho * x + h, b * x, -b * (rho + x / h), b * sigma / h], axis=1)
    return of_w / (2.0 * years_ * volatility(k, years_, a=a, b=b, rho=rho, m=m, sigma=sigma))[:, None]


def left_wing_reading(a, b, rho, m, sigma) -> dict:
    """The three numbers a smile shows well below k = m, where it is its left line and a
    correction: w = a - b (1 - rho) (k - m) + b sigma^2 / (2 |k - m|), nearly."""
    return {"slope": -b * (1.0 - rho), "line_at_the_forward": a + b * (1.0 - rho) * m, "b_sigma_squared": b * sigma * sigma}


def scaled_singular_values(J):
    """The singular values of J with each column scaled to length 1, and the scaling.

    Five columns pointing five separate ways give values near 1. A value near 0 means some
    combination of the columns nearly cancels: the strikes cannot tell those moves apart.
    """
    lengths = np.linalg.norm(J, axis=0)
    _, values, rows = np.linalg.svd(J / lengths)
    return values, rows, lengths


def overlap(base: dict) -> dict:
    p, T = five(base), MARKET["expiry_days"] / 365.0
    forward = MARKET["spot"] * exp(MARKET["rate"] * T)
    strikes = np.array(MARKET["strikes"])
    k = np.log(strikes / forward)
    below = strikes < forward
    J = sensitivities(k, T, **p)

    bump = 1e-6
    by_bump = np.stack([(volatility(k, T, **{**p, name: p[name] + bump}) - volatility(k, T, **{**p, name: p[name] - bump}))
                        / (2.0 * bump) for name in PARAMETERS], axis=1)

    values = {name: scaled_singular_values(J[rows])[0] for name, rows in
              (("below", below), ("above", ~below), ("all", np.ones_like(below)))}

    # The combination of moves the strikes below the forward feel least, sized so that rho moves by the step.
    _, directions, lengths = scaled_singular_values(J[below])
    least_felt = directions[-1] / lengths
    least_felt = least_felt / abs(least_felt[PARAMETERS.index("rho")])

    others = []
    for sign in (-1.0, 1.0):
        q = dict(zip(PARAMETERS, (np.array([p[name] for name in PARAMETERS]) + sign * OVERLAP_RHO_STEP * least_felt).tolist()))
        difference = volatility(k, T, **q) - volatility(k, T, **p)
        others.append({
            **q, "valid": is_valid(**q), "shape": shape(**q), "left_wing_reading": left_wing_reading(**q),
            "largest_vol_difference_below": float(np.max(np.abs(difference[below]))),
            "largest_vol_difference_above": float(np.max(np.abs(difference[~below]))),
            "vol_difference_at_the_last_strike": float(difference[-1]),
            "vol_difference_at_k_0.5": float(volatility(0.5, T, **q) - volatility(0.5, T, **p)),
            "vol_difference": difference.tolist(),
        })
    return {
        "expiry_years": T, "forward": forward, "strikes": MARKET["strikes"], "k": k.tolist(),
        "strikes_below_the_forward": int(below.sum()), "strikes_above_the_forward": int((~below).sum()),
        "base": {**p, "shape": shape(**p), "left_wing_reading": left_wing_reading(**p), "vol": volatility(k, T, **p).tolist()},
        "sensitivities_largest_difference_from_a_bump": float(np.max(np.abs(J - by_bump))),
        "scaled_singular_values": {name: v.tolist() for name, v in values.items()},
        "largest_over_smallest": {name: float(v[0] / v[-1]) for name, v in values.items()},
        "least_felt_direction": dict(zip(PARAMETERS, least_felt.tolist())),
        "rho_step": OVERLAP_RHO_STEP,
        "other_slices": others,
    }


# --- C7: the limit of the Heston smile, by hand ---------------------------------------------------------------


def heston_limit_variance(x, *, kappa, theta, sigma, rho):
    """Implied variance of the Heston model at the strike F exp(x T), as T grows without bound.

    Gatheral and Jacquier, "Convergence of Heston to SVI" (2011), Proposition 1. It needs
    kappa - rho sigma > 0. The paper's stock has no drift, so its strike is S0 exp(x T); with
    a rate, the forward stands where the paper has the spot, and C7 holds that reading to
    QuantLib's prices.
    """
    root = sqrt(1.0 - rho * rho)
    lean = 2.0 * kappa - rho * sigma
    omega_1 = 4.0 * kappa * theta / (sigma * sigma * root * root) * (sqrt(lean * lean + sigma * sigma * root * root) - lean)
    omega_2 = sigma / (kappa * theta)
    return 0.5 * omega_1 * (1.0 + omega_2 * rho * x + np.sqrt((omega_2 * x + rho) ** 2 + root * root)), omega_1, omega_2


def heston_limit_slice(years_: float, *, kappa, theta, sigma, rho) -> dict:
    """The same curve as a raw SVI slice at one expiry: total variance against k = x T."""
    _, omega_1, omega_2 = heston_limit_variance(0.0, kappa=kappa, theta=theta, sigma=sigma, rho=rho)
    return {"a": 0.5 * omega_1 * years_ * (1.0 - rho * rho), "b": 0.5 * omega_1 * omega_2, "rho": rho,
            "m": -rho * years_ / omega_2, "sigma": sqrt(1.0 - rho * rho) * years_ / omega_2}


def heston_limit_by_hand(heston: dict, expiry_days: int) -> dict:
    x = np.array(LIMIT_X)
    variance, omega_1, omega_2 = heston_limit_variance(x, **heston)
    T = expiry_days / 365.0
    raw = heston_limit_slice(T, **heston)
    return {"heston": heston, "kappa_less_rho_sigma": heston["kappa"] - heston["rho"] * heston["sigma"],
            "omega_1": omega_1, "omega_2": omega_2, "x": list(LIMIT_X), "limit_variance": variance.tolist(),
            "limit_variance_at_the_forward": float(heston_limit_variance(0.0, **heston)[0]),
            "slice": {"expiry_days": expiry_days, **raw, "valid": is_valid(**raw), "shape": shape(**raw)},
            "raw_form_largest_difference_from_the_curve": float(np.max(np.abs(total_variance(x * T, **raw) - T * variance)))}


# --- the reference files and QuantLib ------------------------------------------------------------------------------


def read_golden(name: str) -> dict:
    return json.loads((GOLDEN / name).read_text(encoding="utf-8"))


def reference_file(ql, slice_generator) -> tuple[dict, list[dict]]:
    """C1: this file's formula against the committed volatilities and against QuantLib now."""
    doc = read_golden("svi_slice.json")
    rows = doc["cases"] + doc["edge_cases"]
    from_file = from_quantlib = 0.0
    for row in rows:
        p = five(row)
        k = log(row["strike"] / row["forward"])
        vol = float(volatility(k, row["expiry_years"], **p))
        from_file = max(from_file, scaled_difference(vol, row["vol"]))
        section = ql.SviSmileSection(row["expiry_years"], row["forward"], slice_generator.quantlib_svi_parameters(**p))
        from_quantlib = max(from_quantlib, scaled_difference(vol, section.volatility(row["strike"])))

    def in_the_papers_order(q: dict) -> dict:
        """What QuantLib makes of the five handed over by position, as the papers list them."""
        right = float(volatility(0.0, 1.0, **q))
        try:
            section = ql.SviSmileSection(1.0, 100.0, [q[name] for name in PARAMETERS])
        except RuntimeError as refusal:
            return {**q, "quantlib": "refused", "message": str(refusal), "right_vol_at_the_forward": right}
        return {**q, "quantlib": "valued", "vol_at_the_forward": section.volatility(100.0), "right_vol_at_the_forward": right}

    p = five(BASE)
    result = {
        "file": "golden/svi_slice.json", "rows": len(rows), "tolerance": doc["tolerances"]["cases"],
        "oracle": doc["oracle"], "largest_difference_from_the_file": from_file,
        "largest_difference_from_quantlib_now": from_quantlib,
        "base_slice_is_in_the_file": any(all(s[key] == BASE[key] for key in BASE) for s in doc["slices"]),
        "handed_over_in_the_papers_order": {"base": in_the_papers_order(p),
                                            "rho_to_plus_0.8": in_the_papers_order({**p, "rho": 0.8})},
    }
    return result, doc["slices"]


def on_the_market(base: dict, limit_slice: dict) -> dict:
    """C6: QuantLib's fitted 365-day slice against that expiry's quotes, and C7's limit slice
    against the same quotes. Files are read; nothing is fitted."""
    market = read_golden("heston_quotes_quantlib_2026-12-10.json")
    fit = read_golden("svi_fit.json")
    days = MARKET["expiry_days"]
    quotes = [q for q in market["quotes"] if q["expiry_days"] == days]
    fitted = next(s for s in fit["slices"] if s["expiry_days"] == days)
    fitted_vols = np.array([f["vol"] for f in fit["fits"] if f["expiry_days"] == days])
    T, forward = quotes[0]["expiry_years"], quotes[0]["forward"]
    strikes = np.array([q["strike"] for q in quotes])
    quoted = np.array([q["vol"] for q in quotes])
    k = np.log(strikes / forward)

    def against_the_quotes(q: dict) -> dict:
        gap = volatility(k, T, **q) - quoted
        worst = int(np.argmax(np.abs(gap)))
        return {"largest_gap": float(abs(gap[worst])), "at_strike": float(strikes[worst]),
                "root_mean_square_gap": float(sqrt(np.sum(gap * gap) / (len(gap) - 1))), "gap": gap.tolist()}

    p_fit, closed = five(fitted), shape(**five(fitted))
    return {
        "expiry_days": days, "expiry_years": T, "forward": forward, "quotes": len(quotes),
        "strikes": strikes.tolist(), "k": k.tolist(), "quoted_vol": quoted.tolist(),
        "ladder_is_the_files": strikes.tolist() == MARKET["strikes"]
                               and scaled_difference(MARKET["spot"] * exp(MARKET["rate"] * T), forward) <= 1e-14,
        "fitted": {**p_fit, "shape": closed, "vol": volatility(k, T, **p_fit).tolist(),
                   "largest_difference_from_the_files_fitted_vols":
                       float(np.max(np.abs(volatility(k, T, **p_fit) - fitted_vols))),
                   "files_max_error": fitted["max_error"], "files_rms_error": fitted["rms_error"],
                   **against_the_quotes(p_fit),
                   "vertex_strike": forward * exp(closed["vertex_k"]),
                   "lowest_strike": forward * exp(closed["lowest_k"]),
                   "lowest_vol": sqrt(closed["lowest_w"] / T),
                   "last_quoted_strike": float(strikes[-1])},
        "base": {**five(base), **against_the_quotes(five(base)),
                 "largest_parameter_difference_from_the_fit":
                     max(abs(base[name] - fitted[name]) for name in PARAMETERS)},
        "heston_limit": {**five(limit_slice), **against_the_quotes(five(limit_slice))},
    }


def heston_limit_on_quantlib(ql, generator, by_hand: dict) -> dict:
    """C7 on QuantLib: Heston's implied variance at long expiries against the limit."""
    heston = by_hand["heston"]
    limit = np.array(by_hand["limit_variance"])
    common = importlib.import_module("generator_common")
    common.use_evaluation_date()
    model = generator.heston_model(**{**generator.HESTON_PARAMETERS, **heston})
    engine = ql.AnalyticHestonEngine(model, generator.PRIMARY_RELATIVE_TOLERANCE, generator.PRIMARY_MAX_EVALUATIONS)
    rate_curve, dividend_curve = common.flat_curve(generator.RATE), common.flat_curve(generator.DIVIDEND_YIELD)

    convergence = []
    for days in LIMIT_EXPIRY_DAYS:
        expiry, T = common.expiry_date(days), common.expiry_years(days)
        discount = rate_curve.discount(expiry)
        forward = generator.SPOT * dividend_curve.discount(expiry) / discount
        variance = []
        for x in LIMIT_X:
            # A strike priced and turned into a volatility as the market's generator does it,
            # at the strike F exp(x T), which is not on the generator's ladder.
            strike = forward * exp(x * T)
            option_type = ql.Option.Put if strike < forward else ql.Option.Call
            option = ql.VanillaOption(ql.PlainVanillaPayoff(option_type, strike), ql.EuropeanExercise(expiry))
            option.setPricingEngine(engine)
            std_dev = ql.blackFormulaImpliedStdDev(
                option_type, strike, forward, option.NPV(), discount, 0.0,
                generator.GUESS_VOL * sqrt(T), generator.IMPLIED_ACCURACY, generator.IMPLIED_MAX_ITERATIONS)
            variance.append(std_dev * std_dev / T)
        gap = np.array(variance) - limit
        convergence.append({"expiry_days": days, "expiry_years": T, "implied_variance": variance, "gap": gap.tolist(),
                            "largest_gap": float(np.max(np.abs(gap))),
                            "gap_at_the_forward_times_years": float(gap[LIMIT_X.index(0.0)] * T)})

    market = read_golden(generator.FILE_NAME)
    return {"heston_is_the_markets": all(market["model"]["parameters"][key] == value for key, value in heston.items()),
            "convergence": convergence}


# --- D12 ------------------------------------------------------------------------------------------------


def d12_fixtures(base: dict) -> dict:
    p, T = five(base), years(base)

    def curve(q: dict) -> dict:
        return {**q, "w": total_variance(GRID, **q).tolist(), "vol": volatility(GRID, T, **q).tolist()}

    return {"expiry_years": T, "k": GRID.tolist(), "base": curve(p),
            "variations": [{"label": v["label"], **curve({**p, v["parameter"]: v["value"]})} for v in VARIATIONS]}


# --- run -----------------------------------------------------------------------------------------------


def run(params: dict) -> tuple[dict, dict]:
    base = params["base"]
    res = {
        "base": closed_forms_held(base),
        "wings": wings(base),
        "one_at_a_time": one_at_a_time(base),
        "limits": limits(base),
        "overlap": overlap(base),
        "heston_limit": heston_limit_by_hand(params["heston_limit"], params["market"]["expiry_days"]),
        "d12": d12_fixtures(base),
    }
    environment = {"numpy": np.__version__}
    if not params["quick"]:
        import QuantLib as ql

        sys.path.insert(0, str(GOLDEN))          # the generators import their shared module by name
        slice_generator = importlib.import_module("generate_svi_slice")
        market_generator = importlib.import_module("generate_heston_quotes")
        environment["quantlib"] = ql.__version__
        res["reference_file"], slices = reference_file(ql, slice_generator)
        res["reference_slices"] = [closed_forms_held(s) for s in slices]
        res["market"] = on_the_market(base, res["heston_limit"]["slice"])
        res["heston_limit"].update(heston_limit_on_quantlib(ql, market_generator, res["heston_limit"]))
        environment["golden_oracle"] = res["reference_file"]["oracle"]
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

    # C2 on the base slice.
    base = res["base"]
    closed = base["closed_form"]
    truth("the base slice is a valid slice", base["valid"])
    add("C2 the left wing's slope is -b (1 - rho) = -0.081", closed["left_slope"], -0.081, 1e-15)
    add("C2 the right wing's slope is b (1 + rho) = 0.009", closed["right_slope"], 0.009, 1e-15)
    add("C2 the smile is lowest at k = 0.44, not at m = 0.2", closed["lowest_k"], 0.44, 1e-14)
    add("C2 where total variance is 0.02086", closed["lowest_w"], 0.02086, 5e-9)
    add("C2 at k = m the level is a + b sigma = 0.0241", closed["vertex_w"], 0.0241, 1e-15)
    add("C2 the slope there is b rho = -0.036", closed["vertex_slope"], -0.036, 1e-15)
    add("C2 and the curvature b / sigma = 0.25", closed["vertex_curvature"], 0.25, 1e-15)
    truth("C2 each of those is its measurement, within the tolerance for it", base["within_tolerance"])
    add("C2 the closed-form slope is the central difference at every k of the grid",
        base["slope_on_the_grid_largest_difference"], 0.0, 1e-7)
    add("C2 and the closed-form curvature the second difference",
        base["curvature_on_the_grid_largest_difference"], 0.0, 1e-4)

    wing = res["wings"]
    near = {row["k"]: row for row in wing["near"]}
    truth("C2 the smile lies above its line on each side, at every k tabled",
          all(row["gap"] > 0.0 for row in wing["near"] + wing["far"]))
    truth("C2 and closes on it going outwards on each side",
          near[-5.0]["gap"] < near[-2.0]["gap"] < near[-1.0]["gap"] < near[-0.5]["gap"]
          and near[5.0]["gap"] < near[2.0]["gap"] < near[1.0]["gap"] < near[0.5]["gap"])
    for row in wing["far"]:
        if abs(row["k"]) > 500.0:
            add(f"C2 far out the gap to the line is b sigma^2 / 2 over the distance from m (k = {row['k']:g})",
                row["gap_times_distance"], wing["gap_times_distance_limit"], 1e-6, "rel")
            side = "left" if row["k"] < 0 else "right"
            add(f"C2 and the volatility grows like the square root of |k| (k = {row['k']:g})",
                row["vol_over_root_distance"], wing["vol_over_root_distance_limit"][side], 2e-2, "rel")
    add("C2 the curvature at k = -1 is under a hundredth of the curvature at k = m",
        near[-1.0]["curvature"] / closed["vertex_curvature"], 0.0, 1e-2)

    # C3.
    table = res["one_at_a_time"]
    add("C3 the base slice's volatility at the forward is 0.18790", table["base"]["vol"][1], 0.18790, 5e-6)
    add("C2 which is the 0.18790 the closed forms' block records", base["vol"]["at_the_forward"], table["base"]["vol"][1], 0.0)
    add("C2 the lowest volatility is 0.14443", base["vol"]["lowest"], 0.14443, 5e-6)
    for row in table["variations"]:
        truth(f"C3 {row['label']}: what moves is {', '.join(row['expected_to_move'])}, and nothing else",
              row["moved"] == row["expected_to_move"])
        truth(f"C3 {row['label']}: the volatility changes at each k tabled", all(change != 0.0 for change in row["vol_change"]))
    by_label = {row["label"]: row for row in table["variations"]}
    expected_vols = {"a + 0.01": (0.28935, 0.21286, 0.17591), "b doubled": (0.36256, 0.23370, 0.16089),
                     "rho to +0.8": (0.15272, 0.14460, 0.20626), "m + 0.1": (0.28583, 0.20626, 0.14460),
                     "sigma doubled": (0.27681, 0.20428, 0.16213)}
    for label, vols in expected_vols.items():
        for k, measured, expected in zip(READ_AT, by_label[label]["vol"], vols):
            add(f"C3 {label}: the volatility at k = {k:g}", measured, expected, 5e-6)
    identities = table["identities"]
    add("C3 changing the sign of rho reflects the smile about k = m", identities["reflection_largest_difference"], 0.0, 1e-15)
    truth("C3 so the two wings exchange their slopes: the new smile is not the old one moved along",
          identities["sign_change_exchanges_the_slopes"])
    add("C3 m + 0.1 is the same smile 0.1 to the right", identities["slide_largest_difference"], 0.0, 1e-15)
    add("C3 a + 0.01 adds 0.01 of total variance at every k", identities["lift_largest_difference_from_0.01"], 0.0, 1e-15)
    lift = by_label["a + 0.01"]["vol_change"]
    truth("C3 which is more volatility where the smile is low than where it is high", lift[0] < lift[1] < lift[2])
    add("C3 rho to +0.8 leaves the lowest total variance where it was",
        by_label["rho to +0.8"]["shape"]["lowest_w"], closed["lowest_w"], 0.0)
    truth("C3 and rho to -0.4 raises it", by_label["rho to -0.4"]["shape"]["lowest_w"] > closed["lowest_w"])
    add("C3 sigma doubled moves the lowest point from k = 0.44 to 0.68", by_label["sigma doubled"]["shape"]["lowest_k"], 0.68, 1e-14)
    add("C3 and leaves both wings' slopes alone", by_label["sigma doubled"]["shape"]["left_slope"], closed["left_slope"], 0.0)

    # C4.
    lim = res["limits"]
    for row in lim["sigma_to_zero"]:
        add(f"C4 sigma = {row['sigma']:g}: the smile is b sigma from its two lines at most", row["largest_gap"], row["b_sigma"], 1e-15)
    truth("C4 and furthest from them at k = m", all(row["at_k"] == params["base"]["m"] for row in lim["sigma_to_zero"]))
    wing_rows = lim["rho_to_minus_one"]
    truth("C4 as rho goes to -1 the right wing's slope goes to 0, the lowest point runs off to the right "
          "and the lowest total variance falls to a",
          all(later["right_slope"] < earlier["right_slope"] and later["lowest_k"] > earlier["lowest_k"]
              and 0.0 < later["lowest_w_less_a"] < earlier["lowest_w_less_a"]
              for earlier, later in zip(wing_rows, wing_rows[1:])))
    add("C4 at rho = -0.9999 the lowest point is past k = 12", wing_rows[-1]["lowest_k"], 12.9, 0.1)
    truth("C4 and on the grid the smile is within b (1 + rho) |k - m| of the smile with no right wing at all",
          all(row["largest_distance_from_the_limit"] <= 1.2 * row["right_slope"] * (1.0 + 1e-12) for row in wing_rows))
    flat = lim["b_to_zero"]
    for earlier, later in zip(flat, flat[1:]):
        add(f"C4 b = {later['b']:g}: a tenth of the b, a tenth of the distance from a",
            later["largest_distance_from_a"] / earlier["largest_distance_from_a"], 0.1, 1e-12)

    # C5.
    lap = res["overlap"]
    add("C5 twelve of the ladder's strikes are below the forward", lap["strikes_below_the_forward"], 12, 0)
    add("C5 the sensitivities in closed form are the bumped ones", lap["sensitivities_largest_difference_from_a_bump"], 0.0, 1e-8)
    ratio = lap["largest_over_smallest"]
    truth("C5 below the forward the five sensitivities are nearly dependent: the largest scaled singular value "
          "is more than 50,000 times the smallest", ratio["below"] > 5e4)
    truth("C5 with the strikes above the forward as well, it is under 200 times", ratio["all"] < 200.0)
    for other in lap["other_slices"]:
        name = f"rho = {other['rho']:.2f}"
        truth(f"C5 {name}: a valid slice", other["valid"])
        truth(f"C5 {name}: within a basis point of the base slice's volatility at every strike below the forward",
              other["largest_vol_difference_below"] < BASIS_POINT)
        truth(f"C5 {name}: and more than ten times as far from it above the forward",
              other["largest_vol_difference_above"] > 10.0 * other["largest_vol_difference_below"])
        truth(f"C5 {name}: rho has moved by 6% and b by 3%",
              abs(other["rho"] / lap["base"]["rho"] - 1.0) > 0.06 and abs(other["b"] / lap["base"]["b"] - 1.0) > 0.025)
        for key, reference in lap["base"]["left_wing_reading"].items():
            add(f"C5 {name}: while the left wing's {key} is the base slice's within 1%",
                other["left_wing_reading"][key], reference, 1e-2, "rel")

    # C7, by hand.
    heston = res["heston_limit"]
    truth("C7 the market's Heston parameters meet the condition kappa - rho sigma > 0", heston["kappa_less_rho_sigma"] > 0.0)
    add("C7 the limit curve, written as a raw SVI slice in total variance, is the same curve",
        heston["raw_form_largest_difference_from_the_curve"], 0.0, 1e-15)
    truth("C7 and a valid slice at the market's one-year expiry", heston["slice"]["valid"])
    add("C7 its rho is the model's correlation, -0.7", heston["slice"]["rho"], -0.7, 0.0)

    if "reference_file" not in res:
        return checks

    # C1.
    ref = res["reference_file"]
    add("C1 the file has 507 rows", ref["rows"], 507, 0)
    add("C1 the formula gives every volatility in golden/svi_slice.json, within the file's 1e-12",
        ref["largest_difference_from_the_file"], 0.0, ref["tolerance"])
    add("C1 and every volatility QuantLib's SviSmileSection gives now",
        ref["largest_difference_from_quantlib_now"], 0.0, ref["tolerance"])
    truth("C1 the file was written by QuantLib 1.43, which is the QuantLib running now",
          ref["oracle"]["version"] == "1.43" == params["quantlib"])
    truth("C1 the base slice is one of the file's eleven", ref["base_slice_is_in_the_file"])
    by_position = ref["handed_over_in_the_papers_order"]
    truth("C1 handed the base slice by position in the papers' order, QuantLib refuses it: it reads rho = -0.8 as sigma",
          by_position["base"]["quantlib"] == "refused")
    silent = by_position["rho_to_plus_0.8"]
    truth("C1 handed the same slice with rho = +0.8 that way, it values it without complaint, and wrongly",
          silent["quantlib"] == "valued" and abs(silent["vol_at_the_forward"] - silent["right_vol_at_the_forward"]) > 0.01)

    # C2 on the file's slices.
    slices = res["reference_slices"]
    add("C2 eleven slices from the file", len(slices), 11, 0)
    truth("C2 on each of them every closed form is its measurement, within the tolerance for it",
          all(s["within_tolerance"] for s in slices))
    add("C2 one of them, with b = 0, is flat and has no one lowest point",
        sum(1 for s in slices if not s["has_a_lowest_point"]), 1, 0)
    add("C2 the closed-form slope is the central difference on every slice's grid",
        max(s["slope_on_the_grid_largest_difference"] for s in slices), 0.0, 1e-7)
    add("C2 and the closed-form curvature the second difference",
        max(s["curvature_on_the_grid_largest_difference"] for s in slices), 0.0, 1e-4)

    # C6.
    market = res["market"]
    fitted = market["fitted"]
    add("C6 the market has 23 quotes at 365 days", market["quotes"], 23, 0)
    truth("C6 on the ladder and at the forward C5 used", market["ladder_is_the_files"])
    add("C6 QuantLib's five numbers give the fitted volatilities the file records",
        fitted["largest_difference_from_the_files_fitted_vols"], 0.0, 1e-13)
    add("C6 the fitted slice's largest gap from a quote is the file's max_error", fitted["largest_gap"], fitted["files_max_error"], 1e-12)
    add("C6 which is 0.00038", fitted["largest_gap"], 0.00038, 5e-6)
    add("C6 at the strike of 50", fitted["at_strike"], 50.0, 0)
    add("C6 and its root-mean-square gap is the file's rms_error", fitted["root_mean_square_gap"], fitted["files_rms_error"], 1e-12)
    truth("C6 the quotes pass the fitted slice's vertex and stop short of its lowest point",
          fitted["vertex_strike"] < fitted["last_quoted_strike"] < fitted["lowest_strike"])
    truth("C6 the base slice is that fit in round numbers: no parameter differs by more than 0.02",
          market["base"]["largest_parameter_difference_from_the_fit"] < 0.02)
    add("C6 and is 0.0031 from the quotes at worst", market["base"]["largest_gap"], 0.0031, 5e-5)

    # C7 on QuantLib.
    truth("C7 the Heston parameters are the generated market's", heston["heston_is_the_markets"])
    rows = heston["convergence"]
    truth("C7 the Heston smile's largest distance from the limit falls at each longer expiry",
          all(later["largest_gap"] < earlier["largest_gap"] for earlier, later in zip(rows, rows[1:])))
    add("C7 from 0.011 of variance at 2 years", rows[0]["largest_gap"], 0.011, 5e-4)
    add("C7 to 0.0006 at 50 years", rows[-1]["largest_gap"], 0.0006, 5e-5)
    add("C7 at the forward the gap times the expiry settles near -0.02",
        rows[-1]["gap_at_the_forward_times_years"], -0.02, 1e-3)
    add("C7 at one year the limit's own slice is 0.095 of volatility from the quotes at worst",
        market["heston_limit"]["largest_gap"], 0.095, 5e-4)
    truth("C7 which is more than a hundred times QuantLib's fit's largest gap",
          market["heston_limit"]["largest_gap"] > 100.0 * fitted["largest_gap"])
    return checks


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--quick", action="store_true",
                        help="snippet check: the arithmetic on the base slice only, without QuantLib or golden/, no JSON written")
    args = parser.parse_args()

    params = {
        "quick": args.quick,
        "base": BASE,
        "formula": "w(k) = a + b (rho (k - m) + sqrt((k - m)^2 + sigma^2)), k = ln(K / F), vol = sqrt(w / T)",
        "variations": [{key: (sorted(value) if key == "moves" else value) for key, value in v.items()} for v in VARIATIONS],
        "read_at_k": list(READ_AT),
        "market": MARKET,
        "overlap_rho_step": OVERLAP_RHO_STEP,
        # The limit curve does not involve v0, the variance the model starts from.
        "heston_limit": {"kappa": 2.0, "theta": 0.05, "sigma": 0.4, "rho": -0.7},
        "limit_expiry_days": list(LIMIT_EXPIRY_DAYS),
        "limit_x": list(LIMIT_X),
        "shape_tolerance": SHAPE_TOLERANCE,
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
