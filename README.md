# Touchstone

A C++20 pricing and risk library for European vanilla options, with one underlying's
volatility surface, built for the browser as a WebAssembly module. Version 1.2.0 carries the
surface in the library and in the module, which refuses an input the library rejects as a
`RangeError`, an argument of the wrong shape as a `TypeError`, and a result the library will
not return as a plain `Error`.

It prices European calls and puts on one underlying, with a constant rate and volatility and
a dividend yield, three ways, independent in method though not in every line
([`ARCHITECTURE.md`](ARCHITECTURE.md) §1 names what they share):

- the Black-Scholes-Merton closed form and its six analytic Greeks, agreeing with QuantLib's
  committed reference values to better than 3e-13 on the 7200-row grid and to 1.7e-11 on the
  34-row edge block (scaled errors; the file's tolerances are 1e-10 and 1e-8);
- Monte Carlo on the shared random-number generator, exact and Euler-Maruyama, with
  antithetics, a pathwise delta and its standard error, held to the closed form in units of
  that standard error on the 6,470 of the golden file's 7,234 rows where enough paths finish
  in the money to score it (the other 764 are too rare to score);
- Crank-Nicolson on a log-spot grid, held to QuantLib's values on the 7,200-row grid at 512
  space intervals by 256 time steps, coarser than its defaults (the 34-row edge block is
  reported, not held), and also pricing the American contract.

The three are also compared side by side on 136 rows of the grid, and analytic Greeks against
bumped ones.

Around them: implied volatility by two solvers (Newton with a Brent fallback, and the
step-recording Newton with a bisection guard that the tutorial teaches); Greeks by bumping
any pricer; sample paths of Brownian motion and geometric Brownian motion, drawn from the
same seeded stream the tutorial's demos use, one path from a seed or a whole sample from the
stream's normals; and the closed form at many points in one call.

And one underlying's volatility surface, as raw SVI slices:

- a slice's total variance with its slope and curvature, its volatility and the density it
  implies, its volatilities within 1e-12 of QuantLib's `SviSmileSection` on every row of the
  reference file, in volatility and relative where the volatility is above one;
- the fit of one expiry's quotes to a slice, within 0.001 in volatility of every quote of a
  market generated from a Heston model, and within 1e-4 in volatility of QuantLib's own SVI
  fit of it;
- the butterfly test of a smile and the calendar test between neighbouring slices, each a
  scan of a stated range, whose findings agree in sign with butterflies and calendar spreads
  of closed-form prices at every point compared;
- slices joined across expiries by a straight line in total variance, and a European vanilla
  priced from the surface, which reprices each of the generated market's 81 quotes within
  0.02 in price, on a spot of 100.

The WebAssembly module carries the surface too, held to the same reference file, to a
committed record of the native library's own fit within 1e-8 in volatility at every quote,
to the 81 quotes' prices within 0.02, and to the native tests' known answers for the two
tests and the join.

Touchstone is one half of a pair. The other half is
[touchstone.garethcooke.com](https://touchstone.garethcooke.com), a tutorial for developers who work
alongside quants, whose checks are this library's tests and whose demos run on it, compiled
to WebAssembly. The organising thesis of both: linear products are priced by discounting and
no-arbitrage; only nonlinear payoffs need stochastic calculus.

**[`ARCHITECTURE.md`](ARCHITECTURE.md)** describes how the library is built, what it holds
itself to, what it does not claim, one machine's timings of nine entry points, and its
history. Every claim in it is numbered against the test or file that holds it in
[`docs/evidence/T5/claims.md`](docs/evidence/T5/claims.md); those 1.1.0 added or changed in
[`docs/evidence/T6/claims.md`](docs/evidence/T6/claims.md); those the volatility surface
added or changed in [`docs/evidence/T8/claims.md`](docs/evidence/T8/claims.md); and those
1.2.0 added or changed in [`docs/evidence/T9/claims.md`](docs/evidence/T9/claims.md).

## Governance

This repository is governed by documents, not convention. Read them before changing anything.

| Document | What it is |
|---|---|
| [`ARCHITECTURE.md`](ARCHITECTURE.md) | How the library is built, what it claims and what it does not, and its history. |
| [`CONSTITUTION.md`](CONSTITUTION.md) | Normative. Truth, publication, architecture invariants (I1–I22); session and tollgate protocol; the amendment log. |
| [`ROADMAP.md`](ROADMAP.md) | Milestones T0–T9 for this repository, each with entry, deliverables, exit criteria and tollgate. |
| [`docs/tech-decisions-v1.md`](docs/tech-decisions-v1.md) | Why each technology was chosen, and what was rejected. |
| [`docs/quant-learn-index-v1.md`](docs/quant-learn-index-v1.md) | The tutorial curriculum this library serves. |
| [`docs/evidence/`](docs/evidence/) | One pack per completed milestone: what was done, why, and the proof. |

Two rules shape everything in this repository, and both are worth knowing before you read
the code:

- **QuantLib is the oracle, never a dependency** (I4). Reference prices and Greeks are
  generated by QuantLib-Python, committed as versioned JSON, and read by the C++ tests.
  Touchstone does not link QuantLib, and will not.
- **Correctness is three-way agreement** (I20). Closed form, Monte Carlo and finite
  differences must agree within stated tolerances; analytic and bump Greeks likewise; Monte
  Carlo standard error is reported, never hidden. A fitted surface reprices its quotes within
  a stated tolerance, and its no-arbitrage tests agree two ways: from the parametrisation and
  from closed-form prices.

## Status

Milestones are ticked in `ROADMAP.md` when their tollgate passes.

| Milestone | State |
|---|---|
| T0 — repo, experiments, golden values | passed — [evidence](docs/evidence/T0/) |
| T1 — closed form and analytic Greeks | passed — [evidence](docs/evidence/T1/) |
| T2 — Monte Carlo and the shared RNG | passed — [evidence](docs/evidence/T2/) |
| T3 — finite differences, implied vol, bump Greeks | passed — [evidence](docs/evidence/T3/) |
| T3a — settle the library before it is bound | passed — [evidence](docs/evidence/T3a/) |
| T4 — WASM artifact | passed — [evidence](docs/evidence/T4/) |
| T5 — architecture write-up, `v1.0.0` | passed — [evidence](docs/evidence/T5/) |
| T6 — what the demos need from the browser build, `v1.1.0` | passed — [evidence](docs/evidence/T6/) |
| T7 — the SVI slice | passed — [evidence](docs/evidence/T7/) |
| T8 — the fit and the surface | passed — [evidence](docs/evidence/T8/) |
| T9 — the volatility surface bound for the browser, `v1.2.0` | passed — [evidence](docs/evidence/T9/) |

## Layout

```
include/touchstone/  the public headers — the whole API surface; detail/ is internal
src/                 the implementation
tests/               doctest suites, one per claim; see the table below
wasm/                the WebAssembly binding, its build script and its Node smoke test
bench/               the timing harness behind ARCHITECTURE.md's timings
third_party/         doctest and nlohmann/json, single headers, test target only
golden/              the oracle: QuantLib-generated reference values the C++ tests read, and
                     the generated market the surface is fitted to
experiments/         numpy scripts behind the tutorial's Part 2 pages, each with its JSON result
docs/                the curriculum, the technology decisions, and the evidence packs
```

## The C++ side

C++20, CMake, no dependencies. GCC and Clang are both built with warnings as errors; the two
vendored headers under `third_party/` are linked by the test executable and by nothing else.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j
ctest --test-dir build --output-on-failure
```

`build/bench/touchstone_timing` times nine entry points; `ARCHITECTURE.md` gives what
it printed on one machine, with the machine.

One ctest entry per suite, and one that runs them all. The whole suite takes a few minutes,
almost all of it in the statistical and finite-difference sweeps over the golden grid. What a
failure in each would mean:

| Entry | What a failure would mean |
|---|---|
| `ts_normal` | `N(x)`, `phi(x)` or the inverse CDF is wrong — including the left tail, which an implementation computing `1 - N(-x)` loses entirely. |
| `ts_rng` | The generator no longer draws what `docs/rng.md` specifies, so the library and the browser would disagree from the same seed. |
| `ts_closed-form` | The price or a Greek disagrees with QuantLib somewhere on the 7200-row grid or the 34-row edge block, at the tolerances `golden/bs_vanilla.json` itself carries. |
| `ts_parity` | Put-call parity, or one of the six identities the Greeks inherit from it, does not hold. This one reads the golden file for its parameters and for nothing else, so it would fail even if the oracle were wrong. |
| `ts_limits` | The closed form does not reduce to a forward contract as volatility goes to zero, or to its payoff as expiry does — or diverges where it should not, or returns a NaN anywhere on its domain. |
| `ts_associations` | A domain check and the formula it guards form the same quantity two different ways, and an accepted input can produce a NaN. |
| `ts_monte-carlo` | The Monte Carlo price or pathwise delta is not where the closed form is, in units of its own standard error, across the grid. |
| `ts_euler` | Euler-Maruyama's error does not shrink at its known rates: as `sqrt(dt)` path by path, as `dt` in a price. |
| `ts_paths` | A Brownian or GBM path differs from `golden/paths-known-answers.json`, the fixture the tutorial's demos are held to. |
| `ts_tridiagonal` | The Thomas sweep or its projected form solves the wrong system, or the projected one disagrees with projected SOR. |
| `ts_pde` | The grid's price, delta or gamma is not where the closed form is, or does not converge at second order in space and time. |
| `ts_american` | The grid's American price disagrees with three QuantLib lattices by more than they disagree with each other, or breaks a bound no American price can break. |
| `ts_implied-vol` | A golden price does not round-trip through Newton-Brent to 1e-8. |
| `ts_implied-vol-safeguarded` | The second solver does not reproduce page 2.11's committed trace iterate by iterate, or a golden price does not round-trip through it. |
| `ts_bump-greeks` | A bumped Greek disagrees with its analytic counterpart beyond what the bump size allows. |
| `ts_three-way` | Closed form, Monte Carlo and the grid do not agree within their stated tolerances. |
| `ts_contract` | An American contract compiles where only a European one can be priced. This suite fails by not compiling. |
| `ts_svi` | A slice's volatility differs from QuantLib's on a row of `golden/svi_slice.json`, its slope or curvature from differences of its value, or its forward and coordinate from the closed form's. |
| `ts_svi-butterfly` | The density or the sign of `g` disagrees with butterflies of closed-form prices, or the butterfly test misses or misplaces what is there. |
| `ts_svi-limits` | A slice, a strike or the scan's settings is accepted or refused at the wrong boundary, or an accepted slice gives a NaN or a total variance at or below zero. |
| `ts_minimise` | Nelder and Mead's simplex does not take the steps its coefficients make, stops on one test without the other, or does not find a known minimum. |
| `ts_svi-fit` | The fit does not recover an exact slice, misses the market's quotes or QuantLib's own fit, gives a different slice for the same quotes, or breaks a limit it was given. |
| `ts_svi-surface` | The surface at a slice's expiry is not the slice, the join is not the straight line its known answers say, or a vanilla priced from the fitted surface misses its quote. |
| `ts_svi-calendar` | The calendar test misses or misplaces a crossing, gets its verdict wrong, or disagrees in sign with calendar spreads of closed-form prices. |
| `ts_svi-surface-limits` | A surface, an expiry or a scan setting is accepted or refused at the wrong boundary, or an accepted surface gives a NaN. |
| `ts_all` | Everything above in one run, so a mistyped filter cannot leave a suite unrun. |

## The WebAssembly side

The library is compiled to WebAssembly by Emscripten, for the tutorial's demos, through an
embind binding: `wasm/binding.cpp` says what it carries and how a refused input reaches
JavaScript. The artifact is `touchstone.mjs`, an ES module whose default export
`createTouchstone()` resolves to the module, and `touchstone.wasm` beside it. Each version
tag's GitHub release carries both.

The module exports the tutorial's `PricingBackend` — `uniforms`, `normals`, `brownianPath`,
`gbmPath`, `priceAndGreeks`, `noArbitrageBounds` and `impliedVol`, the safeguarded solver —
and beyond it `monteCarlo`, `crankNicolson`, `crankNicolsonSurface`, `bumpGreeks`, `payoff`
(at many spots), `normCdf`, `normPdf`, `gbmPaths` (a sample stepped from the normals it is
given), `priceAndGreeksAt` (the closed form at many points), `impliedVolNewtonBrent` (Newton,
then Brent), `defaults()` and `version`. For the volatility surface it exports `forward`,
`logStrikeOverForward`, `sviSlice` (a slice's total variance, slope, curvature, volatility,
`g` and density at many `k`), `sviButterflyTest`, `sviFit` (one expiry's quotes fitted to a
slice, with every setting of the fit), `sviSurface` (the same six at one expiry),
`sviSurfaceButterflyTest`, `sviCalendarTest` and `priceFromSurface`. An array argument is a
`Float64Array` or a plain array of numbers, and costs its own length even when it is a slice
of a larger array. An input the library refuses is a `RangeError`, an argument of the wrong
shape a `TypeError` naming the field, and a result the library will not return — a fit whose
search ran out of evaluations, or whose best answer is not a slice — a plain `Error`, each with
the library's reason.

```bash
source <emsdk>/emsdk_env.sh            # Emscripten 6.0.13, the version CI builds with
wasm/build.sh                          # build-wasm/: with and without exception catching, sizes
node --test wasm/smoke.test.mjs        # load it in Node and hold it to the fixtures
node wasm/timing.mjs                   # the closed form and the surface's redraws, one machine's numbers
```

The smoke test reproduces the RNG fixture, the golden file, the path fixture with its
samples and page 2.11's solver trace through the module, checks the Monte Carlo, the grid and
bump Greeks against the closed form, holds the closed form at many points to the closed form
at each and the second solver to the golden file's price round trip, holds the surface to the
slice's reference file, the record of the native fit, the quotes' prices and the native tests'
known answers, and makes six hundred thousand refused calls before checking the fixtures
again.

## The Python side

Both `golden/` and `experiments/` are Python. The environment is a single `uv` project
rooted at the repository root; it exists only to run those scripts and is never linked into
the library.

```bash
uv sync                                  # Python 3.12, QuantLib, numpy — pinned by uv.lock
uv run golden/generate_bs_vanilla.py     # regenerate the golden file
uv run golden/verify_bs_vanilla.py       # check it against an independent implementation
uv run golden/generate_paths.py          # regenerate the path fixture
```

The generators are deterministic: same QuantLib version, same bytes, and CI regenerates each
file and requires the working tree to be clean. If a regenerated file differs from the
committed one, either QuantLib changed or the inputs did, and the diff says which.

See [`golden/SCHEMA.md`](golden/SCHEMA.md) for the golden file's structure, units and
tolerances, and [`experiments/README.md`](experiments/README.md) for the script-plus-JSON
discipline every experiment follows.

## Licence

MIT — see [`LICENSE`](LICENSE). This repository has been public since T0 (I12). The WebAssembly
build also contains code from the Emscripten toolchain that links it: see
[`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md).
