# Touchstone — Architecture

**Status:** describes Touchstone 1.2.0: the library, with its volatility surface, and the
WebAssembly module, which now carries the surface too. It is written as the source the
portfolio's architecture page will be rendered from. Every claim below is listed, numbered,
against the test or file that holds it, in
[`docs/evidence/T5/claims.md`](docs/evidence/T5/claims.md); those 1.1.0 added or changed in
[`docs/evidence/T6/claims.md`](docs/evidence/T6/claims.md); those the volatility surface
added or changed in [`docs/evidence/T8/claims.md`](docs/evidence/T8/claims.md); and those
1.2.0 added or changed in [`docs/evidence/T9/claims.md`](docs/evidence/T9/claims.md).
The rules the programme runs by are in [`CONSTITUTION.md`](CONSTITUTION.md); this file
describes the library those rules produced.

---

## 1. What this is

Touchstone is a C++20 library that prices European calls and puts on one underlying under
Black–Scholes–Merton, with a constant rate, a constant volatility and a continuous dividend
yield, in three ways: the closed form with its six analytic Greeks, Monte Carlo, and
Crank–Nicolson finite differences. They are independent in method — a formula, a sample, a
grid — and not in every line: all three form their scalars through one file of scale
functions, the Monte Carlo and the grid share the payoff, and the Monte Carlo takes its
discount factor and discounted strike from the closed form's volatility-free half. The
finite-difference grid also prices the American contract. Around the three sit implied
volatility by two solvers, Greeks by bumping any pricer, and sample paths of Brownian and
geometric Brownian motion drawn from a frozen random-number generator: one path from a seed,
or a whole sample stepped from the normals a caller supplies.

Beside them sits one underlying's volatility surface, as raw SVI slices: a slice's total
variance with its slope and curvature, its volatility and the density it implies; the fit of
one expiry's quotes to a slice; the butterfly test of a smile and the calendar test between
neighbouring slices, each a scan; slices joined across expiries in total variance; and a
European vanilla priced from the surface, by the closed form at the volatility the surface
gives at the option's strike and expiry.

It is one half of a pair. The other half is touchstone.garethcooke.com, a tutorial whose demos
run on this library compiled to WebAssembly.

**What is claimed.** That the closed form agrees with QuantLib's reference values on every
row of the committed reference file, and the grid on every row of its 7,200-row main block
at 512 space intervals by 256 time steps, coarser than its defaults; that the Monte Carlo
agrees with the closed form in units of its own standard error on the rows where enough
paths finish in the money to score it; that the three agree side by side on 136 of the rows;
all within tolerances the tests state and assert. For the surface: that a slice's
volatilities agree with QuantLib's `SviSmileSection` on every row of its reference file,
within 1e-12 in volatility, relative where the volatility is above one; that the fit, given
quotes that are exactly one of the slices the tests sample, each inside the fit's limits,
returns that slice's five numbers, each within 1e-9, relative where the number is above one;
that on the generated market it comes within 0.001 in volatility of every quote, and within
1e-4 in volatility of QuantLib's own SVI fit at every quote; that each of the two tests agrees
in sign with prices from the closed form at every point compared — `g` with a butterfly of
calls, the gap in total variance with a calendar spread; and that a vanilla priced from the
fitted surface reprices each of the generated market's 81 quotes within 0.02 in price, on a
spot of 100. Through the WebAssembly module: that a slice's volatilities agree with the same
reference file within the same tolerance; that its fit of the generated market is within
1e-8 in volatility of a committed record of the native library's, at every quote and at nine
points between expiries, and every native build's is too; that it reprices the 81 quotes
within 0.02; and that its butterfly and calendar tests and its join return the native tests'
known answers, within 1e-9 and 1e-12. That an input the closed form,
the Monte Carlo, the path functions, a slice, the fit or a surface accept never produces a
NaN. That a seed draws the same numbers here as the tutorial's TypeScript generator recorded
in the committed fixture. And the timings in §7, for one machine on one date.

**What is not.** The claim is never that Touchstone is fast, or faster than anything: §7 is
a measurement on one machine, not a comparison. Nothing is claimed for MSVC, which CI does
not build; for a browser, which this repository's CI does not run; or for anything outside
the scope above — no term structure of rates or dividends, no stochastic volatility, no second
underlying. QuantLib is the oracle and never a dependency: Touchstone does not link it.

For the surface, the fit is the best answer from twelve fixed starts, not a proven global
best. Its numbers are the same every time on one build, and differ in late digits from one
build to another: no claim is made that two compilers or platforms give the same bits. A
slice outside the fit's limits is not recovered: one of the tests' slices has an `a` below
zero, and at the default floor of zero the fit holds `a` at zero and misses its quotes by
about 0.024 in volatility. Quotes that do not reach a slice's vertex fix its volatilities and
not its five numbers: for a slice inside the limits whose vertex is beyond its highest quote,
the fit comes within 1e-9 of every quoted volatility, and how far its five numbers are from
the slice's, 2e-8 on one build, is where the search stopped, which the test reports and does
not hold. Below a floor of zero on `a`, the fit can refuse quotes it would fit at the floor
of zero (§5). Each test is a scan with a bounded claim: it looks at evenly spaced points of a
stated range, and claims nothing outside the range or narrower than its spacing. The surface
answers nothing outside its first and last expiry, and claims nothing about butterflies
between expiries beyond what the scan at that expiry finds. The market it is fitted to is
generated, from a Heston model by QuantLib; it is not market data.

## 2. System overview

```
 QuantLib-Python ──► golden/bs_vanilla.json ─────────┐  regenerated and re-derived
 (the oracle, run     golden/american_vanilla.json   │  independently in CI
  by golden/*.py)     golden/heston_quotes_*.json    │
                      golden/svi_slice.json          │
                      golden/svi_fit.json            ▼
                    include/ + src/ ───────────► tests/  doctest; 26 ctest entries
                    the library: C++20,              ▲
                    standard library only            │  golden/rng-known-answers.json
                          │                          │  golden/paths-known-answers.json
                          │                          │  golden/normal-known-answers.json
                          │                          │  golden/svi-known-answers.json
                          │                          │  experiments/2_11_where_it_breaks.json
                          │                          │  golden/svi_fit_touchstone.json:
                          │                          │  the tests' own record of the fit
                          ▼
                    wasm/binding.cpp ──► touchstone.mjs + touchstone.wasm
                    translation only        │  smoke-tested in Node in CI
                                            ▼
                               a GitHub release on a v* tag ──► the tutorial's demos
```

The library is a static library of ten translation units and twenty-two headers. Its
consumers in this repository are the tests, the WebAssembly binding, a check that compiles
each header on its own, and the timing harness in `bench/`, which is built with the tests and
never run by them.

## 3. Repo layout

| Path | Owns |
| --- | --- |
| `include/touchstone/` | The public headers: the whole API. `detail/` beneath it is internal. |
| `src/` | The implementation: closed form, Monte Carlo, paths, grid, implied vol, bump Greeks, tridiagonal solvers; the SVI slice, its fit and the surface. |
| `tests/` | doctest suites, one ctest entry per suite and one that runs them all. |
| `wasm/` | The embind binding, its error shim, its build script, its Node smoke test and its timing script. |
| `bench/` | The timing harness behind §7. |
| `golden/` | QuantLib-generated reference values — the vanilla grid, American prices, the generated Heston market, SVI slice volatilities and QuantLib's SVI fit of that market — their generators and independent verifiers; four known-answer fixtures: the generator's, the paths', the normal distribution's, and the surface's scans and join; and the record of the library's own fit of the generated market, written by the test executable, which every native build and the module are held to. |
| `experiments/` | numpy scripts behind the tutorial's Part 2 pages, each with its committed JSON result. |
| `third_party/` | doctest and nlohmann/json, single headers, linked by the test executable only. |
| `docs/` | The curriculum, the technology decisions, the RNG specification, rulings, and one evidence pack per milestone. |

## 4. The public surface

Free functions over plain value types. Underneath, three classes hold the state the
functions would otherwise recompute: `ClosedForm` (public, with its volatility-free half
`ClosedFormQuote`), `detail::GridSolver` and `detail::PathGenerator` (internal). There is no
inheritance and no virtual function anywhere in the library.

| Entry point | Header | Contract | Defaults |
| --- | --- | --- | --- |
| `price_and_greeks`, and `price`, `delta`, `gamma`, `vega`, `theta`, `rho`, `dividend_rho` | `black_scholes.hpp` | European | — |
| `price_and_greeks` over a `ClosedFormSweep`: many (spot, time to expiry) points | `black_scholes.hpp` | European | — |
| `monte_carlo` | `monte_carlo.hpp` | European | seed 1; 32,768 paths; exact terminal sampling; no antithetics |
| `crank_nicolson`, `crank_nicolson_surface` | `pde.hpp` | European or American | 1,024 space intervals; 512 time steps; half-width 6 σ√T; 2 Rannacher steps; cell-averaged payoff; every level kept |
| `implied_vol` (Newton, then Brent) | `implied_vol.hpp` | European | price tolerance 1e-14 of the price scale; volatility up to 10; 64 Newton steps |
| `implied_vol_safeguarded` (Newton with a bisection guard) | `implied_vol.hpp` | European | start 0.2; bracket [1e-6, 5]; price tolerance 1e-12; bracket width 1e-14; 100 iterations |
| `bump_greeks` | `bump_greeks.hpp` | European | over the closed form, or any `VanillaPricer`; relative spot bumps 1e-6 (delta) and 3e-5 (gamma); 1e-6 in vol, rate and yield; 1e-5 years in expiry |
| `brownian_path`, `gbm_path` | `paths.hpp` | — | seed 1; horizon 1 |
| `gbm_paths`: a sample, from the caller's normals | `paths.hpp` | — | horizon 1; one step a path |
| `total_variance`, `vol` and `butterfly` of a slice; `forward`, `log_strike_over_forward` | `svi.hpp` | — | — |
| `butterfly_test` of a slice | `svi.hpp` | — | 2,001 points of `k` from −2.5 to 2.5; a wing too steep at a slope of 2 |
| `nelder_mead` | `minimise.hpp` | — | first step 0.1; tolerances 1e-10 in every variable and 1e-14 in the value; 2,000 evaluations |
| `fit_svi_slice` | `svi_fit.hpp` | — | `rho` within ±0.999; each wing's slope below 2; `sigma` at least 0.005; `a` from 0 to the largest quoted total variance; at least 5 quotes; 12 starts; the search's first step 0.1, tolerances 1e-11 in `m` and `ln sigma` and 1e-14 in the value relative to the quotes' size, 2,000 evaluations a start |
| `total_variance`, `vol`, `butterfly` and `butterfly_test` of a surface, at a `k` and an expiry | `svi_surface.hpp` | — | `butterfly_test`'s as for a slice |
| `calendar_test` | `svi_surface.hpp` | — | `butterfly_test`'s scan |
| `price` from a surface | `svi_surface.hpp` | European | — |

**The contract's exercise style is its type.** `EuropeanVanilla` and `AmericanVanilla` are
both `Vanilla<E>`, so their fields are written once. The grid accepts either; every other
pricing entry point accepts the European one only, and refuses the American one at compile
time. `payoff`, which both exercise styles share, accepts either, at one spot or at each of
many. `with_exercise` converts
one contract to the other, and nothing converts implicitly.

**The market is a type of its own,** `BlackScholesMarket`, and `QuotedMarket` is the same
market without its volatility, for the functions whose job is to find it.

**Every entry point validates before it computes,** and refuses an input outside its domain
with `std::invalid_argument` naming the reason. Each family has a `require_valid` a caller
can call to ask without pricing. Two refusals of the pricers sit outside them: `monte_carlo`'s
check that `σ²T` is representable, and `crank_nicolson_surface`'s refusal of a stride of zero.
For the surface, `require_valid` takes a slice, a surface or a settings type, and an argument
passed beside one — a `k`, an expiry, the fit's quotes — is checked by the function it is
passed to, before that function computes anything. `fit_svi_slice`, `butterfly_test` of a
slice or of a surface, and `calendar_test` also throw `std::runtime_error`, for a result the
library will not return rather than an input it will not accept: the fit where the search
that found the best fit ran out of evaluations, and rather than return a best fit that is not
a valid slice, has a wing at or above its limit, cannot be valued at a quote, or has errors
that overflow a double; the two tests where a root search for the end of a stretch runs out
of steps. Every other throw in the library is an `std::invalid_argument`.

**The coordinate of a smile is `k = ln(K/F)`,** the log of the strike over the forward at the
smile's own expiry: positive for a strike above the forward. `log_strike_over_forward` forms it. The
closed form's `forward_log_moneyness` is `ln(F/K)`, the same quantity with the opposite sign.

**A slice or a surface with an arbitrage is a valid value.** `require_valid` refuses what the
formulas cannot evaluate — a parameter outside its range, a least total variance at or below
zero, expiries that do not ascend — and nothing about arbitrage. A wing too steep, a stretch of
negative density and two slices that cross are what `butterfly_test` and `calendar_test`
report, and the tests hold that each is accepted and reported.

**Every Greek is a raw partial derivative:** vega per 1.00 of volatility, theta per year,
rho per 1.00 of rate. Scaling for display is the caller's.

## 5. How each method is built

**The closed form** evaluates `N(x)` through `std::erfc`, so the left tail survives: at
`x = −10` the subtraction `1 − N(10)` returns zero where the true value is 7.6e-24. A
`ClosedForm` validates once, computes once, and serves all seven outputs; its
`ClosedFormQuote` is the half that does not depend on the volatility, and both implied-vol
solvers build it once per solve. `price_and_greeks` over a `ClosedFormSweep` holds the strike,
the direction, the volatility, the rate and the dividend yield fixed and evaluates a
`ClosedForm` at each (spot, time to expiry) pair, returning one array per output. Every point
is validated before any is computed; a point it refuses refuses the call, and the message
names the point.

**The Monte Carlo** draws one normal per path and samples the terminal law exactly, or steps
Euler–Maruyama over `steps` equal steps from the same generator. It reports the standard
error beside the price, and a pathwise delta with its own standard error. With antithetics
the sampling unit is the pair, and the standard error is computed from pair means, so that
the error bar is the estimator's own and not plain sampling's. An Euler path may
go negative and is not clipped, because clipping would change the rate the scheme converges
at.

**The grid** solves the pricing equation in log-spot, where its coefficients are constant and
one uniform grid serves every spot. It runs Crank–Nicolson after two fully implicit half-step
pairs (Rannacher's start), from a payoff averaged over each node's cell, and places the spot
exactly on a node, so the price is a node value and delta and gamma are central differences
about it. Each step is a Thomas sweep without pivoting; the matrix's diagonal dominance, which
is the condition that sweep needs, is measured and reported with the mesh Péclet number
rather than assumed. The American contract replaces the sweep with its projected form and
raises the boundary to immediate exercise; every other line of the solve is shared.
`crank_nicolson_surface` runs the same solve and keeps the solution at the levels asked for,
and its last level at the spot is `crank_nicolson`'s price, bit for bit.

**Implied volatility** has two solvers that share the closed form's volatility-free half and
the no-arbitrage bounds, and keep separate stopping rules. `implied_vol` runs Newton from the
Manaster–Koehler seed (Brenner–Subrahmanyam at the money) and hands over to Brent on
`[0, max_vol]`, which always finishes because `require_valid` has established the bracket.
`implied_vol_safeguarded` is the solver the tutorial's page 2.11 teaches: Newton inside a
bracket the sign of each error narrows, bisecting wherever Newton would leave it, recording
every iterate on request. It answers a price outside the no-arbitrage bounds with a status
and a volatility of zero or infinity, never a NaN; `implied_vol` refuses such a price with
`std::invalid_argument`.

**Bump Greeks** take thirteen prices: the base and six central pairs — one each in
volatility, rate, dividend yield and expiry, and two in spot, a narrow one for delta and a
wider one for gamma, because a second difference balances truncation against
cancellation at a larger bump than a first difference does. `tests/test_bump_greeks.cpp`
sweeps the bumps for delta, gamma, vega and rho from 1e-9 to 1e-2 against the analytic
Greeks, and asserts that each is most accurate at the size `BumpSizes` defaults to (1e-6;
3e-5 for gamma) and more than ten times less accurate at both ends of the sweep. Gamma's
default is the worst case's optimum and not the typical option's: over the main golden grid
a bump of 1e-4 is the more accurate on most rows, and the worst gamma error at 1e-5 and at
1e-4 is each more than three times the default's, which the same file asserts.

**The generator and the paths.** The generator is xoshiro128\*\* seeded through the
MurmurHash3 finaliser, with 53-bit uniforms and normals by Wichura's AS241 inverse, frozen by
[`docs/rng.md`](docs/rng.md). `brownian_path` and `gbm_path` write a whole path into a span
the caller owns, one normal per step, and both GBM schemes are driven by the same normals, so
two paths from one seed differ by discretisation and nothing else. `gbm_paths` steps a whole
sample from normals the caller supplies: path `p` from the `p`-th run of `steps` of them,
through the same per-path loop as `gbm_path`, so that path 0 of a sample drawn as
`steps × paths` normals from one seed is `gbm_path`'s path at that seed, bit for bit. Both
schemes can be stepped from one array of normals, and normals recorded elsewhere can be
stepped too. A normal that is not finite is refused, because at a volatility of zero an
infinite one would make a step's exponent `0 × ∞`. The Monte Carlo draws from the same
generator through the same step.

**The slice** is raw SVI, Gatheral and Jacquier's equation 3.1, in total implied variance
`w = vol² T` against `k`. Its total variance is evaluated in an exact rearrangement,
`(a + b s) + b (rho h + x)² / (h + rho x + s)` with `x = k − m`, `h = sqrt(x² + sigma²)`
and `s = sigma sqrt(1 − rho²)`, whose two terms are each at least zero, so it cannot fall below
the least total variance that `require_valid` holds above zero; equation 3.1 as written rounds
to zero on an accepted slice, and the tests keep that slice. `w`, its slope and its curvature
come from one evaluation, and nothing is clamped. `butterfly` gives Gatheral and Jacquier's
`g`, whose sign is the density's, and the density of `ln(S_T / F)` at `k`; `g` is formed only
from finite numbers and returned only if finite.

**The scan.** `butterfly_test` evaluates `g` at evenly spaced `k`, reports the least value and
where it was first found, ends each stretch below zero with `brent`, and compares each wing's
slope, `b (1 − rho)` on the left and `b (1 + rho)` on the right, with 2. `calendar_test` is the
same walk over the gap in total variance between neighbouring slices, the later less the
earlier, with each later wing's slope compared with the earlier's; a later wing that is
flatter makes the later slice lower somewhere far out, whatever range is scanned. Each test
claims nothing outside its range or narrower than its spacing.

**The fit** works on two levels, after De Marco and Martini's quasi-explicit method. With `m`
and `sigma` held, total variance is a straight-line combination of `a`, `b sigma` and
`rho b sigma`, and every limit the fit holds on them — `b` at least zero, `|rho|` at most its
setting, each wing's slope below its limit, and a floor and a ceiling on `a` — is a straight
line in them, so the best three are a least-squares problem in three unknowns, solved
exactly: its stationary point if that is inside the limits, and otherwise the least value
over every face, edge and corner of them. The slice's own condition, a least total variance
`a + b sigma sqrt(1 − rho²)` above zero, is not a straight line in them, and is not one of
those limits. With `a` at zero or above, the default, it follows from them wherever `a` or
`b` is above zero, since `|rho|` is held below one and `sigma` above zero. Below a floor of
zero it does not follow: where the best fit found has no least total variance above zero,
the fit refuses it with `std::runtime_error` rather than look for a valid slice near it, and
a test holds that refusal for quotes the fit accepts at the floor of zero.
`m` and `ln sigma` are searched by `nelder_mead` from twelve fixed starts, and the best answer,
the first of equals, is the fit. What is minimised is the squared error in volatility, every
quote counted equally: each quote's error in total variance is divided by `2 vol T`, which is
its error in volatility to first order and keeps the inner problem linear. The errors the
fit reports are the true differences in volatility. The quotes are taken in ascending `k`
first, so the same quotes in any order give the same slice, bit for bit. The fit refuses to
return a slice whose wing slope is not below its limit, as `butterfly_test` forms the slope.

**The join.** Between neighbouring slices at `T₁ < T₂`, the surface at `T` is
`(1 − t) w₁(k) + t w₂(k)` with `t = (T − T₁) / (T₂ − T₁)`, at the same `k` — the same strike
over the forward at `T`, not the same strike — and the same line for the slope and the
curvature. At a slice's own expiry the line is not formed, and the surface returns the
slice's own numbers: the tests hold every one identical. Along the line the total variance
at each `k` moves from `w₁(k)` to `w₂(k)` at a constant rate, so if two neighbouring slices
do not cross, no expiry between them does, and
`calendar_test` of the neighbours is a test of the whole surface. A smile between expiries is
not a raw SVI slice: its butterfly test scans its own `g`, and compares the line between the
two slices' wing slopes with 2. Where the line would add an infinity to the opposite infinity,
or weigh an infinity by zero, the surface refuses rather than return a NaN; and where two
total variances so near the smallest double join to zero, it refuses rather than return a
total variance of zero.

**A price from the surface** is the closed form at the surface's volatility: the forward at
the option's expiry, `k` from the strike and that forward, the volatility at `k` and the
expiry, and `price` at the market with that volatility. The rate and the dividend yield are
the market's constants.

**One association per product.** The products the domain checks guard — `σ√T`, `½σ²T`,
`(r − q)T`, the discount factors and the rest — are each written once, in
`detail/scales.hpp`, and the checks call the same functions the formulas do. So are the
smile's: the least total variance, each wing's slope, which the fit's limit and both tests
read, the volatility from a total variance, and the join's weight and line. A check
that formed the same quantity with a different grouping would guard a different set of inputs
from the one the formulas use (§10.2 has the input that showed it).

**The WebAssembly binding** is translation and nothing else: plain JavaScript objects in, the
library's value types across, plain objects and `Float64Array`s back, under the names and
shapes of the tutorial's `PricingBackend` interface, with `monteCarlo`, `crankNicolson`,
`crankNicolsonSurface` and `bumpGreeks` beyond it; `payoff` at many spots, `normCdf` and
`normPdf`; `gbmPaths`, a sample stepped from the normals it is given; `priceAndGreeksAt`, the
closed form at many points in one call; and `impliedVolNewtonBrent`, the library's
`implied_vol`, beside `impliedVol`, the safeguarded solver. And the volatility surface:
`forward` and `logStrikeOverForward`, the forward at an expiry and `k` at each of many
strikes; `sviSlice`, a slice's total variance, slope, curvature, volatility, `g` and density
at each of many `k`, as six `Float64Array`s; `sviButterflyTest`; `sviFit`, one expiry's `k`
and volatilities fitted to a slice, under every setting `SviFitSettings` has, its starting
points and its search's four numbers among them; `sviSurface`, a surface's same six arrays at
one expiry; `sviSurfaceButterflyTest` and `sviCalendarTest`; and `priceFromSurface`, a
European vanilla priced from a surface. A slice crosses as `{a, b, rho, m, sigma, expiryYears}`,
a surface as `{slices}`, a verdict as a name — `'wingTooSteep'`, `'negativeDensity'`,
`'noneFound'`, `'laterWingFlatter'`, `'slicesCross'`. `defaults()` exports the library's
default settings for every bound entry point that takes settings, the fit's and the scan's
among them. An array argument is a `Float64Array` or a plain array of numbers. Over many
points the loop is a library function called once where the library has one — the closed
form at many points, a sample of paths — and otherwise the binding's, calling the library's
one-point function at each point: `k` at each strike, and a smile's six numbers at each `k`.
A point the library refuses refuses the whole call. Either way a demo's redraw crosses the
boundary a few times rather than once a point, and every number it gets back is one the
library computed. An input the library refuses reaches JavaScript as a `RangeError`, an
argument of the wrong shape as a `TypeError` naming the field, and a result the library will
not return — a fit whose search ran out of evaluations, or whose best answer is not a slice —
as a plain `Error`, each with the library's reason. `forward` and `priceFromSurface` do not
read a market's `vol`, as the other functions that take the market without its volatility do
not. The artifact is one ES module and one `.wasm`, built by Emscripten 6.0.13 with C++
exception catching on.

## 6. Invariants (the library's own rules)

1. **Validate, then compute.** Every entry point checks its inputs before it computes, and
   an input outside the domain is an `std::invalid_argument` naming the reason (§4 names the
   checks that sit outside a `require_valid`).
   *Why:* a domain stated in code is a domain that can be tested at its boundary.
   *Held by:* `tests/test_limits.cpp`, `tests/test_monte_carlo.cpp`, `tests/test_pde.cpp`,
   `tests/test_implied_vol.cpp`, `tests/test_bump_greeks.cpp`, `tests/test_paths.cpp`,
   `tests/test_minimise.cpp` and the suites `svi-limits`, `svi-fit` and `svi-surface-limits`
   of `tests/test_svi.cpp`, each of which asserts the refusals.
2. **An input the closed form, the Monte Carlo, the path functions, a slice, the fit or a
   surface accept never produces a NaN.** From the closed form, price, delta, vega, rho and
   dividend rho are finite; gamma and theta may be infinite, where the true value is
   unbounded or exceeds a double. A Monte Carlo estimate or a path value may saturate to
   infinity the same way, and so may a slice's or a surface's total variance, slope,
   curvature, volatility or density; a total variance is never at or below zero, and `g` is
   returned only if finite. None of them may be a NaN. The grid, the implied-vol solvers and
   bump Greeks are held to the reference grid and to their refusals, not swept for NaNs. One
   documented exception: `norm_inv` accepts a probability of one or more and returns a NaN.
   *Why:* an infinity compares correctly against a tolerance, while a NaN makes every
   ordered comparison false, so a check written as `error <= tolerance` fails on it and one
   written as `error > tolerance` passes it.
   *Held by:* the domain sweep in `tests/test_limits.cpp`, the Monte Carlo's in
   `tests/test_monte_carlo.cpp`, `tests/test_paths.cpp`, `tests/test_associations.cpp`, and
   the three sweeps of `tests/test_svi.cpp`: over slices, over the fit's quotes and expiries,
   and over surfaces, `k` and expiries; the exception by `tests/test_rng.cpp`.
3. **Each product is formed once, in one association,** through `detail/scales.hpp`.
   *Why:* floating-point multiplication does not associate, so a check and a formula that
   group one product differently guard different domains. The wing slopes are an instance:
   the fit holds each below its limit as `butterfly_test` forms it, which is true only
   while both read one expression.
   *Held by:* `tests/test_associations.cpp`; for the wing slopes, `detail/scales.hpp`, which
   `src/svi.cpp`, `src/svi_fit.cpp` and `src/svi_surface.cpp` call, and the test of a wing
   pushed past its limit in `tests/test_svi.cpp`, which reads the same functions.
4. **The same seed gives the same result,** bit for bit, and the generator reproduces the
   committed fixture produced by the tutorial's TypeScript.
   *Held by:* `tests/test_rng.cpp`, `tests/test_monte_carlo.cpp`, `tests/test_paths.cpp`,
   and the smoke test through the module.
5. **The exercise style is part of the contract's type.**
   *Why:* a function that can price only one of two contracts should refuse the other before
   the program runs, rather than price it as the wrong thing.
   *Held by:* `tests/test_contract.cpp`, which fails by not compiling; for the price from a
   surface, `static_assert`s in `tests/test_svi.cpp` that it accepts a European contract and
   not an American one.
6. **No dependency in the library.** The library includes nothing outside the C++ standard
   library; doctest and nlohmann/json are linked by the test executable only.
   *Held by:* `CMakeLists.txt`, where the library target links nothing but the project's
   warning flags, and `tests/CMakeLists.txt`, where the test executable alone links the
   vendored headers; every `#include` under `include/` and `src/` names a standard header or
   one of the library's own.
7. **Nothing is thrown across the WebAssembly boundary.** Each bound function catches every
   C++ exception and returns a JavaScript error, which `wasm/errors.post.js` throws once the
   call has returned: `RangeError` for an input the library refuses, `TypeError` for an
   argument of the wrong shape, `Error` for a result the library will not return, or anything
   else.
   *Why:* an exception unwinding WebAssembly frames leaves the module's stack pointer behind;
   T4 measured a module killed by it at call 2,074.
   *Held by:* `wasm/smoke.test.mjs`, which makes 600,000 refused calls — 100,000 of them a
   throwing getter, refused before the module is entered, and 100,000 a fit whose search runs
   out of evaluations — and then reproduces the RNG fixture, one golden row and the fit of one
   expiry exactly as before.
8. **One scan.** The butterfly test of a slice, the butterfly test of a smile between two
   expiries and the calendar test are one walk, in `detail/svi_scan.hpp`, over three
   functions, with one settings type, `ScanSettings`, and one `require_valid` for it; and
   `butterfly` of a surface is the slice's formulas applied to the surface's three numbers.
   *Why:* a rule written twice can be changed in one place and not the other, and then two
   tests that are meant to look alike do not.
   *Held by:* `include/touchstone/detail/svi_scan.hpp` (`scan_below_zero`, which both tests
   call; `svi_butterfly_test`, which both butterfly tests call); `tests/test_svi.cpp` (the
   calendar test refuses the settings the butterfly test refuses, with the same messages; at a
   slice's expiry the surface's report is the slice's, field for field).

## 7. Timings — one machine, one date

`bench/timing.cpp` times nine entry points at their defaults on one option: a call struck at
100 with a year to expiry, on a spot of 100, a volatility of 0.2, a rate of 0.05 and a
dividend yield of 0.02. `implied_vol` inverts the closed-form price of that option at that
volatility; `bump_greeks` is the overload over the closed form. The surface's four run on a
surface of four slices at 91, 182, 365 and 730 days, the generated market's fits rounded to a
few digits: `fit_svi_slice` fits 23 quotes that are the one-year slice exactly, at strikes 50
to 160 at that market's forward; `butterfly_test` scans the one-year slice; `calendar_test`
scans the four; and `price` prices the option from the four, at the one-year slice's expiry.
The harness reads no file and forms these itself.

Taken on 2026-12-13 on an AMD Ryzen 7 3800X under Windows 11 Pro 10.0.26300, with g++ 15.2.0
(MinGW-Builds), `-O3 -DNDEBUG -std=c++20`, the library as a static library. Each process was
pinned to one logical core at high priority as it started and ran 25 rounds; each round took
the median of five batches of each entry point, a batch being as many calls in a row as take
at least 20 ms. The table gives each of three processes' median round, lowest to highest.

| Entry point | Median of one call, three runs |
| --- | --- |
| `price_and_greeks` | 69.0 – 69.5 ns |
| `implied_vol` | 306 – 308 ns |
| `bump_greeks` | 1.30 – 1.31 µs |
| `monte_carlo` | 1.69 – 1.72 ms |
| `crank_nicolson` | 4.54 – 4.55 ms |
| `fit_svi_slice` | 1.97 – 2.00 ms |
| `butterfly_test` of a slice | 49.8 – 50.1 µs |
| `calendar_test` of four slices | 245 – 247 µs |
| `price` from a surface | 183 – 185 ns |

These are one machine's numbers on one date, with one compiler at one setting of its flags.
They say nothing about another machine, compiler or flag, about the WebAssembly build, which
this section does not time (§9), or about inputs other than the one above. Nothing was tuned for this
measurement, and there is no fast path: the library timed is the library released. Nine of
its ten object files are byte for byte those built at the same flags from `main` at
`11ae702`, where 1.2.0's work began; the tenth, `svi_surface.cpp`'s, differs where a
refusal's message is written, which no timed call reaches, and in `calendar_test`, which is
timed: the same instructions, with three doubles in each other's stack slots. The raw
output, the machine and the method
are in `docs/evidence/T9/timing.txt`; the first measurement, of the first five, is in
`docs/evidence/T5/timing.txt`.

## 8. Decisions already made (with rationale)

- **Free functions over plain value types, with three classes underneath.** The functions
  are the public face; `ClosedForm` is public because a caller that wants several outputs,
  or one input at many volatilities, gains by holding it; the grid solver and the path
  generator are internal.
- **The grid's three entry points stay overloaded per exercise style.** `require_valid`,
  `crank_nicolson` and `crank_nicolson_surface` are each declared twice in `pde.hpp`, and
  each pair forwards to one template in `pde.cpp`, so no logic is written twice. One
  `template <Exercise E>` declaration per pair was considered. For `require_valid` it is
  unsafe: `bump_greeks.hpp` declares a three-argument `require_valid` taking `BumpSizes`,
  and where both headers are included `require_valid(option, market, {})` is today an
  ambiguous call that does not compile, while with a template in the pair's place overload
  resolution prefers the non-template and the same line validates bump sizes instead of a
  grid. A probe that mirrors the two headers' declarations shows both outcomes under g++
  15.2 and clang 22.1.7. The other two pairs have no such neighbour, but the validator and
  the two solvers it guards are one family, and a header in which two are templates and the
  third a pair reads as though the third were different. All three stay pairs.
- **Each implied-vol solver keeps its own stopping rule.** `implied_vol` stops relative to
  the scale the price is computed at; the safeguarded solver stops as page 2.11's experiment
  specifies, and is held to that experiment's committed trace iterate by iterate.
- **The safeguarded solver answers a price outside the bounds with a volatility of zero or
  infinity and its status,** never a NaN; `implied_vol` refuses it.
- **A path's step keeps its two zero tests,** which make an infinity times a zero impossible
  in a path. T3a measured their cost on one machine at 1.5 ms of a 31.5 ms Euler run of 64
  steps, and timed one alternative that returned the same bits, which was no faster.
- **Errors are returned across the WebAssembly boundary and thrown in JavaScript** (§6, 7),
  and arguments are structured-cloned before the module is entered, so that a getter that
  throws does so before any WebAssembly frame exists. A typed array that is a view into part
  of a larger buffer is first copied into a buffer of its own, because the clone copies a
  view's whole buffer, and a slice should cost its own length: one path's spots handed over
  as a `subarray` of a whole sample.
- **An American option reaches the binding as an `exercise: 'american'` field,** which the
  grid's entry points and `bumpGreeks` over the grid accept, and every other entry point
  refuses with a `TypeError`.
- **WebAssembly's own exception handling, not Emscripten's JavaScript-based kind:** at T4 it
  cost 31,650 bytes against 79,115.
- **A number goes into a message without a stream.** The surface's refusals write their
  expiries as C's `%.17g`. A `std::ostringstream` did it, and brought iostreams and locales
  into everything that links the library: with it the shipped module was 420,974 bytes, and
  it is 304,241 without, against 214,865 before the module carried the surface.
  `std::snprintf`, which `std::to_string` already links, writes the same text in a program
  that changes neither the C locale nor the C++ global locale, as the library changes
  neither: the known-answers file's refusals hold it natively and through the module.
  `std::to_chars` would have left the module at 410,923. The text no longer follows the C++
  global locale, its decimal point or its digit grouping; its decimal point is the C
  locale's, as in `std::to_string`'s text. `snprintf` measures the text before writing it,
  since C does not limit a locale's decimal point to one byte.
- **The grid's half-width defaults to 6 total volatilities.** `pde.hpp` estimates the
  boundary's contribution there as `exp(−α²/2)`, about 1.5e-8; `tests/test_pde.cpp` widens
  the domain at a fixed step on one row and finds the price moves by at most 1.3e-8 for any
  half-width from 3 to 12, against a discretisation error of 2.8e-6.
- **Thomas without pivoting, with its precondition measured:** the dominance margin is
  computed for every grid and reported in `PdeResult`, as is the mesh Péclet number, which
  is reported rather than enforced.
- **A wing is too steep at a slope of 2, Lee's bound, and not at QuantLib's 4.** Lee's moment
  formula bounds the slope of total variance in each wing by 2, and at exactly 2 a raw SVI
  wing still fails Gatheral and Jacquier's Lemma 2.2. QuantLib 1.43 checks
  `b (1 + |rho|) <= 4`, so it accepts and values slices this library reports as too steep;
  `tests/test_svi.cpp` values two of them through QuantLib's reference file.
- **The fit is held to QuantLib's fit at the volatilities, not the five numbers.** Two fits
  that agree in volatility at every quote answer the question equally well however they
  spend the parameters, and at 91 days QuantLib's answer sits on its limit for `rho`, where a
  parameter can move a long way for a small change in volatility. The tolerance, 1e-4 in
  volatility, is wide beside how far QuantLib's own fit moves from other starting points,
  which `golden/SVI-SCHEMA.md` records.
- **The fit minimises the squared error in volatility, every quote counted equally, through a
  first-order weight.** Dividing each quote's error in total variance by `2 vol T` makes it
  its error in volatility to first order while the inner problem stays linear in its three
  unknowns, which is what lets that problem be solved exactly. The errors reported are the
  true ones. QuantLib's fit is generated with its vega weighting off, so the two answer the
  same question.
- **Each expiry is fitted on its own.** A joint fit across expiries, or SSVI, can keep the
  slices from crossing, but only by letting each expiry's quotes move the others' slices.
  Here the fit of an expiry is the fit of its own quotes, and two slices that cross are what
  `calendar_test` reports.
- **The surface joins its slices by a straight line in total variance at the same `k`.** It
  needs nothing beyond the two slices, it is the slice at a slice's own expiry, and along it
  the total variance at each `k` moves at a constant rate, so neighbours that do not cross
  make a surface that does not cross between them. The same `k`, not the same strike,
  because the condition on total variance across expiries, Gatheral and Jacquier's Lemma
  2.1, is stated at a fixed `k`.
- **The surface refuses an expiry outside its first and last.** Any answer there would be a
  model of the smile beyond the quotes that no slice holds, so there is none, and the
  refusal names both ends of the range.
- **The module is held to a record of the native library's own fit, at a tolerance and not
  to the bit.** QuantLib's fit is within 1e-4 in volatility of the library's, too far apart to
  show that two builds of one library agree, and the module cannot run the native build. So
  the test executable writes the native fit of the generated market at its defaults, and the
  surface it joins into, to `golden/svi_fit_touchstone.json` when asked; the bytes committed
  are CI's gcc build's on Linux; and every native build and the module are held to it within
  1e-8 in volatility at each quote and at nine points between expiries. A fit is where a
  search stopped: two native builds, gcc 13.3 on Linux and gcc 15.2 on Windows, were measured
  9.7e-11 apart in volatility and 1.4e-8 apart in the five numbers, so the volatilities are
  held and the five numbers are printed. Python re-derives each recorded volatility from its
  slice and holds it to its quote and to QuantLib's fit, so the record cannot move away from
  either unseen.
- **The committed reference bytes are Linux's.** CI regenerates every reference file on
  Linux and requires the committed bytes. Another platform can differ in the last bit of a
  `log`, an `exp` or an integration, and QuantLib's fit in its late digits; that is inside
  every tolerance, but it changes the bytes, so the file committed is the one CI writes.
- **No `.clang-format`.** The closest configuration found still rewrites 46 lines in 14
  files — hand-aligned coefficient tables and initialiser rows, continuation lines, switch
  and enum layout — and the sources are not reformatted to suit a tool. `.editorconfig`
  states what the sources already do.

## 9. Deliberately unspecified / out of scope

Out of scope, and entering only by amendment of the constitution: local and stochastic
volatility, jumps, rates and curve building, exotics, credit, and live market data. American
exercise is priced by the grid alone, with no closed form and no early-exercise boundary
reported.

Not done by the surface: SSVI, or any fit of more than one expiry at a time; Greeks read
from a surface; an answer at an expiry before its first slice or after its last; a join
proved free of butterfly arbitrage; and bid and ask, since a quote is one mid volatility.

Not claimed, because not done here: an MSVC build; a browser loading the artifact in this
repository's CI, which runs it in Node; any timing beyond §7. The closed form, and the
volatility surface's two redraws, were timed through the WebAssembly module in Node on one
machine, and `docs/evidence/T6/timing.txt` and `docs/evidence/T9/timing.txt` record them as
that machine's numbers; nothing here claims them.

## 10. History

### 10.1 Milestones

| Milestone | Passed | What it added |
| --- | --- | --- |
| T0 | 2026-08-29 | The golden file: 7,200 grid rows and 34 edge rows from QuantLib 1.43, reproducible byte for byte; CI regenerates it from T1 on. |
| T1 | 2026-08-29 | The CMake project; the closed form and its analytic Greeks; `N(x)` through `erfc`; the golden-file, parity and limit tests; CI on GCC and Clang with warnings as errors. Fable tollgate: PASS. |
| T2 | 2026-08-30 | The shared generator, reproducing the tutorial's known answers; Monte Carlo, exact and Euler, with standard errors, antithetics and a pathwise delta. |
| T3 | 2026-08-31 | Crank–Nicolson with the Thomas solver; implied volatility by Newton and Brent; bump Greeks; American exercise as the stretch; `scales.hpp` and the repaired `require_valid`. |
| T3a | 2026-11-13 | The path API; the second implied-vol solver; `AmericanVanilla` as a type; `scales.hpp` under `detail/`; the three classes; nine repeated pieces of code removed. |
| T4 | 2026-11-13 | The WebAssembly artifact and its release workflow; `crank_nicolson_surface`; released as `v0.4.0`. |
| T5 | 2026-11-14 | This document, the timings in §7, comments that carry reasoning and not history, version 1.0.0; released as `v1.0.0`. Fable tollgate: PASS WITH DEFECTS, all of them wording, closed before the merge. |
| T6 | 2026-11-20 | What the demos need from the browser build: the payoff at many spots, a sample of paths from the caller's normals, the closed form at many points, and their bindings with `normCdf`, `normPdf` and `impliedVolNewtonBrent`; an array argument costs its own length; version 1.1.0; released as `v1.1.0`. The signatures were proposed by the session and ruled on by the owner before any was built. |
| T7 | 2026-12-10 | The SVI slice: its total variance, slope and curvature, its volatility, `g` and the density, and the butterfly test, with a wing too steep at Lee's 2; the generated Heston market and QuantLib's slice volatilities as reference files. |
| T8 | 2026-12-12 | The fit of one expiry's quotes to a slice, by `nelder_mead` over an inner problem solved exactly, with QuantLib's own fit as a reference file; the surface, its slices joined in total variance; the calendar test, one scan with the butterfly test; a European vanilla priced from the surface; this document and the README brought up to the surface. Fable tollgate: PASS WITH DEFECTS, five of them words in this document and the evidence pack and one a refusal of the fit that no test held, closed before the merge. |
| T9 | 2026-12-14 | The volatility surface bound for the browser: nine exports, the fit's settings whole, and a result the library will not return reaching JavaScript as an `Error`; the module held to the slice's reference file, to a committed record of the native library's own fit, to the quotes' prices, and to the native tests' known answers, now in a file both read; §7 taken again with the surface's four entry points; version 1.2.0; released as `v1.2.0`. |

Each has an evidence pack under `docs/evidence/<milestone>/`.

### 10.2 Reviews, and what they changed

- **T1.** An adversarial review by a second session re-derived every formula, mutated the
  implementation to see whether the suite noticed, and searched the domain for NaNs. It
  found seven real problems, and all were fixed; four of the inputs are kept in
  `tests/test_limits.cpp` as regressions. The Fable tollgate passed T1.
- **T2.** A review flagged a hazard in `require_valid`: its checks formed the same products
  the formulas did, but nothing made them form them the same way. The review was redone by
  Fable at the owner's request: PASS WITH DEFECTS, the defects in the evidence pack and a
  comment, none in the library.
- **T3.** The hazard was real. T1's check took the drift as one product, `(r − q + ½σ²)T`,
  while the formulas form `(r − q)T` and `½σ²T` separately; at `σ = √(2·10³⁰⁰)`, `q =
  10³⁰⁰`, `r = 0`, `T = 10¹⁰` the sum is zero and the input passed, while the two terms are
  −∞ and +∞ and all seven outputs were NaN. The repair was `scales.hpp`, and
  `tests/test_associations.cpp` keeps the input.
- **T3a.** A review for repeated code by a session that had not written the change; each of
  its findings is closed or kept with a reason in `docs/evidence/T3a/review.md`.
- **T4.** An audit by Fable loaded the artifact in Node and in headless Chromium, in a page
  and in a worker, and found the release job would have failed on the tag: its files were
  uploaded under their build paths, not flat. They are now assembled flat and downloaded on
  every push.
- **T5.** The claims in this document were checked one by one against their citations by an
  agent that did not write it. Of 129 claims, 9 said more than their sources held — among
  them that every accepted input avoids a NaN, that the three methods share no arithmetic,
  and that the tutorial's demos already run on the WebAssembly build — and 26 needed a
  narrower wording or a better citation. Each was corrected before 1.0.0;
  `docs/evidence/T5/claims.md` records them.
- **T5 tollgate.** Fable passed T5 with defects, all of them wording: the claims the check
  had narrowed here still stood unnarrowed in the README's opening list and in the file
  comments of `pde.hpp` and `monte_carlo.hpp`, and two settings comments gave figures
  nothing held. `MonteCarloSettings` promised about a cent of standard error at the
  defaults, where §7's option measures 0.077; `PdeSettings` said the suite held every golden
  row to 3e-4 at the defaults, where the suite runs the defaults on 136 rows and the whole
  grid only at a coarser resolution. A scan for more of both kinds found them in
  `normal.hpp`, `bump_greeks.hpp` and three test files. The tollgate's re-check found four
  more, in `bump_greeks.hpp` and `pde.hpp`. All were corrected before 1.0.0;
  `docs/evidence/T5/tollgate.md` lists each.

### 10.3 What the comments used to say

The comments in `include/`, `src/`, `tests/`, `wasm/`, `bench/`, the CMake files and the
workflows give reasoning and name no milestone, review or governance id. Where a comment
carried such history, the text is recorded here as it was. The golden-file and experiment
scripts and their documents, outside that list, still name ids.

Removed at T3a (`docs/evidence/T3a/history.md`):

| Was in | Text removed |
| --- | --- |
| `include/touchstone/scales.hpp`, file comment | "T2's review found exactly that gap and left it for T3; the file below is the repair, and `tests/test_associations.cpp` is what holds it shut." |
| same | "**Three methods must agree (I20).**" |
| `src/black_scholes.cpp`, `require_valid` | "T1 checked their sum instead — `(r - q + 0.5 sigma^2) T` — and that is a different domain, by more than an ulp." and "T1 accepted it and returned a NaN price for it, which is the one outcome this function exists to rule out." |
| `src/monte_carlo.cpp`, `Accumulator::add` | "which is the failure mode T1 ruled out for the closed form" |
| `src/monte_carlo.cpp`, `monte_carlo` | "Rejected rather than returned, for T1's reason:" |
| `src/monte_carlo.cpp`, `total_volatility` | "T3 moved the expression itself into `scales.hpp`; this signature stays because the callers below read better with it." |
| `include/touchstone/monte_carlo.hpp`, `Scheme::EulerMaruyama` | "…and claims need tests (I1)." |
| `include/touchstone/pde.hpp`, `Exercise::American` | "v1 has no closed form for this and QuantLib is the oracle for it" |
| `CMakeLists.txt`, header self-containment | "which at T4 is the Emscripten binding" |

Removed at T5:

| Was in | Text removed |
| --- | --- |
| `include/touchstone/black_scholes.hpp`, file comment | "Scope is the constitution's I21" |
| `include/touchstone/bump_greeks.hpp`, file comment | "Tech-decision B6 puts analytic and bump-and-revalue Greeks in v1" |
| `include/touchstone/implied_vol.hpp`, file comment | "Tech-decision B3 fixes the method" |
| `include/touchstone/implied_vol.hpp`, `price_tolerance` | "the 1e-8 round trip the roadmap asks for" |
| `include/touchstone/monte_carlo.hpp`, file comment | "Constitution I20 wants closed form, Monte Carlo and finite differences to agree. T1 built the first; this is the second" |
| `include/touchstone/monte_carlo.hpp`, `seed` | "(I6)" |
| `include/touchstone/monte_carlo.hpp`, `price_standard_error` | "(I20)" |
| `include/touchstone/normal.hpp`, file comment | "the closed form here at T1, the inverse transform the Monte Carlo will need at T2, the implied-vol solver at T3" |
| `include/touchstone/normal.hpp`, `norm_cdf` | "by decision B3" |
| `include/touchstone/pde.hpp`, file comment | "Constitution I20 wants closed form, Monte Carlo and finite differences to agree. T1 built the first and T2 the second; this is the third" |
| `include/touchstone/pde.hpp`, `PdeSettings` | "at about eight milliseconds", which no measurement supported; §7 has one |
| `include/touchstone/rng.hpp`, file comment | "(constitution I16)" and "Nothing here may be changed without amending the constitution" |
| `include/touchstone/tridiagonal.hpp`, file comment | "Tech-decision B3 puts a Thomas solver at the centre of the Crank-Nicolson scheme and rules out a linear-algebra dependency" |
| `tests/rng_fixture.hpp`, file comment | "at L0" |
| `tests/test_associations.cpp`, file comment | "T1 made the promise", "T2's review found the promise's method fragile … and left it for T3. T3 found it was not merely fragile: one input got through." |
| `tests/test_associations.cpp`, test names | "the input T1 accepted and returned a NaN for"; "the volatility band T2 relies on is still priced" |
| `tests/test_associations.cpp`, four comments | "T1's drift check was"; "T2's Monte Carlo prices this row"; "the whole of T2's accepted band"; "or T1's evidence describes a library that no longer exists" |
| `tests/test_bump_greeks.cpp`, file comment | "the two halves of constitution I20's second sentence meet: \"analytic and bump Greeks likewise\"" |
| `tests/test_closed_form.cpp` | "the roadmap's stated T1 figure" |
| `tests/test_euler.cpp`, file comment | "have to be tested here (I1)" |
| `tests/test_implied_vol.cpp`, file comment | "The roadmap's exit criterion for this is one sentence" |
| `tests/test_limits.cpp`, file comment | "The two limits the roadmap names for T1" and, ending a quotation of `golden/SCHEMA.md`, "and T1 tests them directly rather than against this file." |
| `tests/test_limits.cpp`, regressions | "Each of these came from an adversarial review of this library's first version" |
| `tests/test_monte_carlo.cpp` | "Constitution I6." and "T1 made this a promise for the closed form" |
| `tests/test_pde.cpp` | "the way T1 does" |
| `tests/test_rng.cpp` | "at L0" and "Constitution I6, in its simplest form." |
| `tests/test_three_way.cpp` | "Constitution I20, stated as one test." with its quotation; "the same discipline T2 established"; "the second sentence of I20"; "T2 established that rule"; and the report's opening words, "I20 on" |
| `CMakeLists.txt`, warnings | "Tech-decision B1:" |
| `third_party/CMakeLists.txt` | "the WASM artifact at T4" |
| `.github/workflows/ci.yml` | "Tech-decision B7:"; "T0 proved the generator reproducible by hand. This is that proof as a standing check"; "T3's American reference." |
| `wasm/smoke.test.mjs` | "The one golden row the roadmap's criterion names" |

## 11. Changes to this document

| Date | Change |
| --- | --- |
| 2026-11-14 | First version, with Touchstone 1.0.0. |
| 2026-11-14 | §10.1: T5's row completed with its date, its release and its tollgate, once T5 had passed. |
| 2026-11-19 | Touchstone 1.1.0: §1 to §9 for what it added and the sentences it made untrue; §10.1's T6 row. |
| 2026-11-20 | §10.1: T6's row completed with its date and its release, once T6 had passed. |
| 2026-11-28 | §1: the tutorial's demos run on the WebAssembly build, once the tutorial's milestone L5 had passed. |
| 2026-12-11 | The volatility surface: the status; §1 to §6 and §8 to §10.1 for the slice, its fit, the surface, its two tests and its price, and the sentences they made untrue. §7 unchanged. |
| 2026-12-12 | The T8 tollgate's defects: §1, §4 and §5 for what the fit recovers, the limits it holds, its refusal below a floor of zero on `a`, the `std::runtime_error`s and the units of the tolerances; §10.1: T8's row completed with its date and its tollgate, once T8 had passed. |
| 2026-12-12 | Touchstone 1.2.0: the status; §1, §2, §3, §5, §6 rule 7, §8 and §9 for the surface in the WebAssembly module and the record of the native fit it is held to; §7 taken again with the surface's four entry points; §10.1's T9 row. |
| 2026-12-13 | §7 taken again on the library as released, with what its object files share with `main`'s; §8: a number goes into a message without a stream, and what the stream cost the module. |
| 2026-12-14 | §10.1: T9's row completed with its date and its release, once T9 had passed. |
| 2026-12-26 | §5: `x` in the slice's rearrangement defined, `x = k − m`. |
