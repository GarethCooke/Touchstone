# `svi_slice.json` and the generated market — schema, and what each file says

Two files for the volatility surface, both generated here from QuantLib-Python and both read
by Touchstone's C++ tests. QuantLib is the oracle and never a dependency (`CONSTITUTION.md`
I4).

| File | Schema id | Generator | Verifier | Read by |
|---|---|---|---|---|
| `svi_slice.json` | `touchstone/golden/svi_slice@1` | [`generate_svi_slice.py`](generate_svi_slice.py) | [`verify_svi_slice.py`](verify_svi_slice.py) | `tests/test_svi.cpp` |
| `heston_quotes_quantlib_2026-12-10.json` | `touchstone/golden/heston_quotes@1` | [`generate_heston_quotes.py`](generate_heston_quotes.py) | [`verify_heston_quotes.py`](verify_heston_quotes.py) | `tests/test_svi.cpp`, for its market and its forwards; T8's fit of slices to quotes |

A change to the meaning of any field, or to its units, is a new schema id — not an edit to
this one. Both files are written one row a line, as `bs_vanilla.json` is, so that `git diff`
names the rows that moved. The conventions are `bs_vanilla.json`'s: Actual/365 Fixed with
whole-day expiries, so `expiry_years` is exactly `expiry_days / 365`; the evaluation date is
fixed in source; nothing comes from the clock; floats are written at shortest round-trip
precision.

---

## `svi_slice.json` — slice volatilities from `SviSmileSection`

### The formula

The library's slice is the raw SVI form of Gatheral and Jacquier, "Arbitrage-free SVI
volatility surfaces", *Quantitative Finance* 14(1), 2014, equation 3.1 (arXiv 1204.0646).
In total implied variance `w` against log-moneyness `k`:

```
w(k) = a + b ( rho (k − m) + sqrt( (k − m)² + sigma² ) )

k    = ln(K / F)          positive above the forward, negative below
vol  = sqrt( w(k) / T )
```

The five parameters are named `a`, `b`, `rho`, `m`, `sigma`, in that order, here and in the
library. **`sigma` is a parameter of the curve, not a volatility:** it sets how smoothly the
curve turns at its vertex `k = m`, in units of `k`. `b` scales both wings, `rho` rotates the
curve, `m` translates it, `a` lifts it.

### QuantLib's order is not the file's

`SviSmileSection(timeToExpiry, forward, sviParameters)` takes the five as
`[a, b, sigma, rho, m]`. A vector right in three elements and wrong in two is still a curve,
and QuantLib would value it without complaint. So the generator hands the parameters over
through one function, `quantlib_svi_parameters(*, a, b, rho, m, sigma)`, by name, and builds
no parameter vector anywhere else. The file records QuantLib's order in
`oracle.parameter_order`. A row's value is
`SviSmileSection(expiry_years, forward, [a, b, sigma, rho, m]).volatility(strike)`.

### Document structure

```
{
  "schema", "generator", "documentation",
  "model":                 { name, formula, k, vol, source },
  "oracle":                { library, version, binding, class, parameter_order, note },
  "conventions":           { one line per field, stating its units },
  "tolerances":            { cases, edge_cases, note },
  "strikes":               [ the 41 strikes of the main block ],
  "edge_strike_multiples": [ the 7 multiples of the forward of the edge block ],
  "slices":                [ the 11 slices of the main block ],
  "edge_slices":           [ the 8 slices of the edge block ],
  "fields":                [ the keys every row carries ],
  "counts":                { cases, edge_cases, total },
  "cases":                 [ 451 rows: each main slice at each strike ],
  "edge_cases":            [ 56 rows: each edge slice at each multiple of its forward ]
}
```

### Fields

Every row of both blocks carries all eleven, in this order.

| Field | Type | Meaning |
|---|---|---|
| `label` | string | The slice's name. |
| `a` | float | Level of total variance. May be negative, as long as the least total variance is not. |
| `b` | float | Scale of both wings' slopes in total variance against `k`. `b ≥ 0`. |
| `rho` | float | Rotation, in (−1, 1). |
| `m` | float | Translation along `k`. |
| `sigma` | float | Smoothness of the vertex, in units of `k`; `sigma > 0`. Not a volatility. |
| `expiry_days` | int | Days to expiry. |
| `expiry_years` | float | `T`, exactly `expiry_days / 365`. |
| `forward` | float | `F`, in currency units. |
| `strike` | float | `K`, in the forward's units. |
| `vol` | float | Black volatility, annualised, as a decimal: `sqrt(w(k) / T)` at `k = ln(K/F)`, as QuantLib returned it. |

### The main block: `cases`

Eleven slices at a forward of 100, each at the same 41 strikes, in ascending order: 20 to 90
in steps of 5, then 92.5, 95, 97.5, 100, 102.5, 105, 107.5, 110, then 115 to 140 in steps
of 5, then 150, 160, 175, 200, 225, 250, 275, 300, 350, 400, 450 and 500. That is `k` from
ln 0.2 to ln 5, dense near the forward.

| `label` | `a` | `b` | `rho` | `m` | `sigma` | days | What it is for |
|---|---|---|---|---|---|---|---|
| `skew-91d` | 0.0040 | 0.020 | −0.70 | 0.02 | 0.06 | 91 | An index smile's shape at the market's first expiry. |
| `skew-182d` | 0.0080 | 0.035 | −0.75 | 0.04 | 0.10 | 182 | … at the second. |
| `skew-365d` | 0.0160 | 0.045 | −0.80 | 0.20 | 0.18 | 365 | … at the third. |
| `skew-730d` | 0.0250 | 0.065 | −0.67 | 0.39 | 0.41 | 730 | … at the fourth. |
| `symmetric` | 0.02 | 0.08 | 0.0 | 0.0 | 0.15 | 365 | No skew: the two wings mirror each other in `k`. |
| `flat` | 0.04 | 0.0 | 0.0 | 0.0 | 0.10 | 365 | `b = 0`: a constant volatility of 0.2 at every strike. |
| `vogt` | −0.0410 | 0.1331 | 0.3060 | 0.3586 | 0.4153 | 365 | Gatheral and Jacquier's Example 3.1: a butterfly arbitrage far out on the call side. |
| `fails-near-the-money` | 0.002 | 0.3 | 0.0 | 0.0 | 0.01 | 365 | A butterfly arbitrage near the forward. |
| `wing-slope-2` | 0.02 | 1.25 | 0.6 | 0.0 | 0.20 | 365 | Right-hand slope `b (1 + rho)` of 2. |
| `wing-slope-3` | 0.02 | 2.0 | 0.5 | 0.0 | 0.20 | 365 | Right-hand slope of 3. |
| `wing-slope-4` | 0.02 | 2.5 | 0.6 | 0.0 | 0.20 | 365 | Right-hand slope of 4. |

### The edge block: `edge_cases`

Eight slices, each at its own forward, each at the seven strikes that are the forward times
0.0067, 0.37, 0.9, 1.0, 1.1, 2.7 and 148.0, in that order: `k` of about −5, −1, −0.1, 0,
0.1, 1 and 5. They are where a correct implementation and a correct oracle can still part
in the last digits.

| `label` | `a` | `b` | `rho` | `m` | `sigma` | days | `forward` |
|---|---|---|---|---|---|---|---|
| `sharp-vertex` | 0.02 | 0.10 | −0.5 | 0.0 | 0.005 | 365 | 100 |
| `rho-near-plus-one` | 0.02 | 0.10 | 0.99 | 0.0 | 0.10 | 365 | 100 |
| `rho-near-minus-one` | 0.02 | 0.10 | −0.99 | 0.0 | 0.10 | 365 | 100 |
| `least-variance-1e-8` | −0.01732049807568877 | 0.10 | −0.5 | 0.0 | 0.20 | 365 | 100 |
| `one-day` | 0.00005 | 0.001 | −0.5 | 0.0 | 0.01 | 1 | 100 |
| `ten-years` | 0.30 | 0.20 | −0.5 | 0.5 | 0.80 | 3652 | 100 |
| `tiny-forward` | 0.0160 | 0.045 | −0.80 | 0.20 | 0.18 | 365 | 0.01 |
| `large-forward` | 0.0160 | 0.045 | −0.80 | 0.20 | 0.18 | 365 | 1000000 |

`least-variance-1e-8` has a least total variance, `a + b sigma sqrt(1 − rho²)`, of about
10⁻⁸. Every strike in the file is a literal, or a literal multiple of a literal forward, so the
inputs are the same doubles on every platform; none is made with `exp` or a power.

Across both blocks the volatilities run from 0.0083 to 2.55.

### Tolerance, and how to compare

Both blocks are held to 10⁻¹², compared as `SCHEMA.md` compares:

```
pass = |actual − reference| / max(|reference|, 1)  ≤  1e-12
```

Both tolerances are in the file's `tolerances` block, so a test reads them rather than
hard-codes them. `verify_svi_slice.py`, run on Windows against the committed file, finds the
formula and QuantLib's values a worst 1.1 × 10⁻¹⁶ apart: one rounding, four orders inside the
tolerance.

### QuantLib's two guards

`SviSmileSection::volatilityImpl` (QuantLib 1.43,
`ql/experimental/volatility/svismilesection.cpp`) evaluates
`sqrt(max(0, w(ln(max(K, 1e-6) / F)) / T))`. So it treats a strike below 10⁻⁶ as 10⁻⁶,
and a negative total variance as zero. A row where either guard acted would be a value of
the guard, not of the formula. `verify_svi_slice.py` holds that neither did: every strike is
above 10⁻⁶ and every `w` is above zero.

### What the slice file does not say

It is QuantLib's value of the formula at each row, and nothing else. **It does not say a slice
is free of arbitrage.** `vogt`, `fails-near-the-money`, the `wing-slope` slices and
`least-variance-1e-8` are in it because they are not, or are at the edge.

In particular, QuantLib 1.43 accepts any slice with `b (1 + |rho|) ≤ 4`
(`checkSviParameters`, `ql/experimental/volatility/sviinterpolation.hpp`), and refuses one
above it. Lee's moment formula (Lee, "The moment formula for implied volatility at extreme
strikes", *Mathematical Finance* 14(3), 2004, Theorems 3.2 and 3.4) bounds the slope of total
variance in each wing by 2. The wings' slopes are `b (1 + rho)` on the right and
`b (1 − rho)` on the left, and the library's bound is 2 on each. So `wing-slope-3` and
`wing-slope-4` are slices that QuantLib accepts and values, and that the library values and
reports as too steep. **QuantLib is the oracle for the values, not for the bound.**

---

## `heston_quotes_quantlib_2026-12-10.json` — the generated market

### What it is

**Generated, not market data.** Every Part 4 page fits this one market. A Heston model with
fixed parameters prices out-of-the-money European options, and QuantLib turns each price into
a Black volatility. Quotes are mid only: no bid, no ask, no size. No page and no library
function prices with Heston; the model's only job is to be the market. The file's name
carries its source and the date it was first generated (I7); the date is a constant in the
generator, not the clock's.

### The model and the market

Heston, under the risk-neutral measure:

```
dS = (r − q) S dt + sqrt(v) S dW₁
dv = kappa (theta − v) dt + sigma sqrt(v) dW₂,     d⟨W₁, W₂⟩ = rho dt
```

| Parameter | Value | |
|---|---|---|
| `v0` | 0.03 | Initial variance. |
| `kappa` | 2.0 | Speed of mean reversion. |
| `theta` | 0.05 | Long-run variance. |
| `sigma` | 0.4 | Volatility of variance (QuantLib's `sigma`; not SVI's). |
| `rho` | −0.7 | Correlation of the two Brownian motions. |

The parameters satisfy Feller's condition: `2 kappa theta = 0.20`, above `sigma² = 0.16`.

The market: spot 100, rate 0.05, dividend yield 0, all continuously compounded; expiries of
91, 182, 365 and 730 days; the evaluation date, day count and calendar of `bs_vanilla.json`.

### The quoting rule

> At each expiry, a strike on the ladder from 50 to 200 in steps of 5 is quoted if its
> out-of-the-money option — a put if the strike is below the forward, a call otherwise — is
> worth at least 0.01.

The generator works through each expiry in order and each strike in ascending order. A
market shows no quote for an option worth less than its smallest tick, and 0.01 plays that
part. The other side of each strike carries the same volatility, by put–call parity.

### How a price and a volatility are made

1. **The forward** is the spot times the dividend curve's discount factor over the rate
   curve's, both from QuantLib's flat curves at the expiry date.
2. **The price** is `AnalyticHestonEngine(model, 1e-12, 1000000)`: adaptive Gauss–Lobatto
   integration at a relative tolerance of 10⁻¹².
3. **The cross-check.** The same option is priced again by `AnalyticHestonEngine(model)`,
   QuantLib's default Gauss–Laguerre integration. The generator refuses to write if any
   quote's two prices differ by more than 10⁻¹⁰ of `max(|price|, 1)`. It records the largest
   difference it found in `tolerances.largest_engine_difference`; that difference is of order
   10⁻¹⁴.
4. **The volatility** is
   `blackFormulaImpliedStdDev(type, strike, forward, price, discount, 0.0, 0.2·sqrt(T), 1e-15, 1000)`
   divided by `sqrt(T)`, with `discount` the rate curve's discount factor and `T` the year
   fraction. `experiments/2_11_where_it_breaks.py` makes its oracle's volatility the same way.
   Beside the forward, which is defined from QuantLib's discount factors, that division is the
   one piece of arithmetic applied to a QuantLib output in this file.

### Document structure

```
{
  "schema", "generator", "documentation",
  "model":        { name, description, parameters: { v0, kappa, theta, sigma, rho } },
  "market":       { spot, rate, dividend_yield, expiry_days },
  "oracle":       { library, version, binding, engine, cross_check, volatility,
                    day_count, calendar, evaluation_date },
  "conventions":  { one line per field, stating its units; note },
  "quoting_rule": { strikes, least_price, side, rule },
  "tolerances":   { black_reprice, engine_agreement, largest_engine_difference, note },
  "fields":       [ the keys every quote carries ],
  "counts":       { by_expiry_days: { "91", "182", "365", "730" }, total },
  "quotes":       [ 81 rows ]
}
```

### Fields

| Field | Type | Meaning |
|---|---|---|
| `expiry_days` | int | Days to expiry. |
| `expiry_years` | float | `T`, exactly `expiry_days / 365`. |
| `forward` | float | `F`, as above, in currency units. |
| `strike` | float | `K`, in currency units. |
| `type` | `"call"` \| `"put"` | The out-of-the-money side: a put where `K < F`, a call otherwise. |
| `price` | float | Present value of one option, in currency units. |
| `vol` | float | Black volatility, annualised, as a decimal. |

### The four expiries

Taken from the committed file.

| Days | Quotes | Puts | Calls | Strikes | `forward` |
|---|---|---|---|---|---|
| 91 | 11 | 7 | 4 | 70 to 120 | 101.25437747901869 |
| 182 | 16 | 9 | 7 | 60 to 135 | 102.52448958663607 |
| 365 | 23 | 12 | 11 | 50 to 160 | 105.12710963760242 |
| 730 | 31 | 13 | 18 | 50 to 200 | 110.51709180756477 |

81 quotes in all. At 730 days every strike of the ladder is quoted: the run is bounded by
the ladder, not by the least price.

### Tolerance

| Name | Value | Compared as |
|---|---|---|
| `black_reprice` | 10⁻¹⁰ | Black's formula at a row's `vol`, discounted at the rate, against its `price`, over `max(|price|, 1)`. |
| `engine_agreement` | 10⁻¹⁰ | The two integrations' prices, over `max(|price|, 1)`. The generator refuses to write above it. |

---

## Regenerating and verifying

```bash
uv sync
uv run golden/generate_svi_slice.py        # rewrites svi_slice.json
uv run golden/verify_svi_slice.py          # independent check, exit 0 on pass
uv run golden/generate_heston_quotes.py    # rewrites heston_quotes_quantlib_2026-12-10.json
uv run golden/verify_heston_quotes.py      # independent check, exit 0 on pass
```

Same QuantLib version on the same machine, same bytes: each generator has been run twice and
its two outputs' SHA-256 compared.

`verify_svi_slice.py` re-derives every volatility from the formula above, in the standard
library, and fails above 10⁻¹³ of `max(|vol|, 1)`. It holds that QuantLib's two guards acted
on no row, and it holds the document's structure: the counts, every row's field set, every
number finite, `expiry_years` exactly `expiry_days / 365`, and each block exactly the product
of the slices and strikes the file declares, in order.

`verify_heston_quotes.py` re-prices every quote from its `vol` with Black's formula, written
out in the verifiers' shared module, and fails above `black_reprice`. It holds every
`forward` to `spot · exp((rate − dividend_yield) · expiry_years)` within 10⁻¹⁴ of itself. It
holds the quoting rule as far as the file can show it: every price at least the least price,
every `type` the out-of-the-money side, every strike on the ladder, the strikes at each expiry
one unbroken ascending run of the ladder, the counts the file's. And it holds the structure
as above. It finds the file by its name, and fails unless exactly one
`heston_quotes_quantlib_*.json` is in `golden/`.

Neither verifier imports QuantLib.

### The committed bytes are Linux's

CI's `golden` job regenerates both files on Linux and requires the working tree to be clean,
so the committed bytes are the bytes Linux writes. Another platform can differ in the last
bit of a `log`, an `exp` or an integration. That moves a row's last digit, well inside
every tolerance above, but it changes the bytes.

To commit a change made on another platform: commit what that machine generates and push.
If the job then fails at a "still produces the committed file" step, it uploads what it
regenerated, every `golden/*.json`, as an artifact named `regenerated-golden`. Download it
(`gh run download <run-id> -n regenerated-golden`), run both verifiers on those files, and
commit them.

## Consumers

| Who | Reads | For |
|---|---|---|
| T7 — the slice | `svi_slice.json` | The library's slice volatilities, to 10⁻¹². |
| T8 — the fit and the surface | the market | Fitting slices to the quotes, and repricing them. |
