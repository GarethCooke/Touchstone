# T8, batch 1 — the fit of a slice to quotes — brief

For Claude Code in `Touchstone`, Opus 5.5, effort high, ultracode off, one session. Written
2026-12-11 by the session orchestrating v2 (claude-fable-5-2), against `main` at `af1b934`.

## Why

T8 is ROADMAP's "The fit and the surface". It runs in two batches on one branch, `m/T8`. This is
the first: the fit of one expiry's quotes to an SVI slice, with QuantLib's own fit committed as
the reference it is held to. Batch 2 writes the surface, the calendar test and the price, brings
`ARCHITECTURE.md` and the README up to date, closes the pack and opens the pull request. T8's
tollgate is a full review by another session, so write what a reviewer will need to see.

The owner answered "T8 entry rulings" on 2026-12-11 at 03:55, the recommendation on all nine,
verbatim: `objective: A`, `method: A`, `limits: A`, `join: A`, `ends: A`, `calendar: A`,
`ssvi: A`, `api: A`, `tolerances: A`. This batch carries out `objective`, `method`, `limits`, the
fit's part of `api` and `tolerances`, and one sentence of `ends`. What each ruled is written where
it is used below, in the words he was shown. Where this brief goes further than a ruling it says
so, and those parts are yours to improve and report.

Nothing existing changes its behaviour or its numbers: every test that passes at `af1b934`
passes unchanged. `wasm/binding.cpp` gains nothing. `ARCHITECTURE.md` and `README.md` do not
change in this batch. The version stays 1.1.0. No pull request is opened.

## Read first (P1)

`CONSTITUTION.md` (I4, I6, I19, I20, P2 to P7 as amended by A14); `ROADMAP.md`, T8;
`ARCHITECTURE.md` sections 4 and 6; `docs/briefs/T3a-design-rulings.md`, "Standing rules";
`docs/evidence/T7/summary.md` and `review.md`; `golden/SVI-SCHEMA.md`, `golden/README.md`,
`golden/generator_common.py` and `verifier_common.py`; `include/touchstone/svi.hpp`,
`root_finding.hpp` and `detail/scales.hpp`; `src/svi.cpp`; `tests/test_svi.cpp`; the `golden` job
of `.github/workflows/ci.yml`.

## Before anything

1. `git status --short` shows this brief, untracked, and nothing else. An untracked
   `Claude outputs/` is the desktop app's: leave it alone, keep it out of every commit, and go on.
   If anything else is modified or untracked, stop and report.
2. `git fetch origin`, `git switch main`, `git merge --ff-only origin/main`. `git rev-parse HEAD`
   is `af1b934ac92254c029b8b07ebc95c90993aaef5e`. If it is anything else, stop and report.
3. `git switch -c m/T8`.
4. `uv sync --frozen`, then `uv run --frozen python -c "import QuantLib as ql; print(ql.__version__)"`
   prints `1.43`.
5. Build and run the whole native suite as it stands, on each compiler you have, and keep the
   output: it is the baseline every later run is compared with, line for line.

## Standing rules

- **No repeated code,** in the tests and the scripts as in the library. A formula, a rule, a list
  or a constant is written once. A review for repeated code by an agent that did not write the
  change is section H.
- **Comments give the reasoning, not the history.** A new or changed comment names no milestone,
  tollgate, ruling, brief or date. The schema document may name its consumers by milestone.
- **Validate, then compute.** An input outside the domain is an `std::invalid_argument` naming
  the reason.
- **An accepted input never produces a NaN.**
- **Each product is formed once, in one association,** through `detail/scales.hpp`.
- **No dependency in the library.** Free functions over plain value types.

## A. One sentence of ROADMAP

**Ruled** (`ends: A`): the surface refuses an expiry outside its first and last, so ROADMAP's
"a volatility at any strike and expiry" is narrowed. The surface itself is batch 2's; the sentence
is changed here, in a commit of its own, so that the roadmap the review reads is the one the
owner ruled. `git hash-object ROADMAP.md` is `191a9fe569f7311c5e233070c89a9186815013a7` before.
One exact replacement; change nothing else in the file.

Replace:

```
**Deliverables:** the fit of a slice to quotes; a surface: slices joined across expiries in
total variance, with the calendar test; a volatility at any strike and expiry, and a European
vanilla's price, read from the surface; `ARCHITECTURE.md` and `README.md` brought up to date.
```

With:

```
**Deliverables:** the fit of a slice to quotes; a surface: slices joined across expiries in
total variance, with the calendar test; a volatility at any strike, and at any expiry from the
surface's first to its last, and a European vanilla's price, read from the surface;
`ARCHITECTURE.md` and `README.md` brought up to date.
```

`git hash-object ROADMAP.md` is then `57fef21c0b1144ab241b8a05a3d5aaf76286713d`. If it is not,
stop and report.

## B. Two things carried from T7

1. `docs/evidence/T7/summary.md` (line 76), `review.md` (line 27) and `batch-2/log.md` (line 137)
   name a file `test_al.cpp`. There is no such file: `tests/test_american.cpp` is meant. Correct
   the three.
2. The number of days in a year, 365, is written in `tests/test_svi.cpp` (`days_per_year`) and in
   `tests/test_american.cpp` (line 342). T7 left it because sharing it edits an existing suite.
   Share it: one constant, where both suites and this batch's tests read it. Every line the
   existing tests print stays as it is.

## C. QuantLib's own fit, as a committed file

**Ruled** (`objective: A`, and `oracle: A` of 2026-12-10): the library's fit makes the squared
error in volatility small, every quote counted equally, and is held to QuantLib's own fit on
volatilities, not on parameters, with QuantLib called with its vega weighting off. By I4 QuantLib
is the oracle and never a dependency, so its fit is a committed file with a generator and a
verifier, as T7's two files are.

`golden/generate_svi_fit.py` writes `golden/svi_fit.json`, schema id
`touchstone/golden/svi_fit@1`. It reads the committed market,
`golden/heston_quotes_quantlib_2026-12-10.json`, and for each expiry, in the file's order, fits
that expiry's quotes:

```
SviInterpolatedSmileSection(option_date, forward, strikes, False, 0.0, vols,
                            a, b, sigma, rho, m,
                            False, False, False, False, False,
                            False)
```

- `option_date` is the evaluation date plus the expiry in days; with the evaluation date set and
  the class's default day count, Actual/365 Fixed, its time is exactly `expiry_days / 365`.
- `forward`, `strikes` and `vols` are that expiry's, as the market file has them.
- The fourth argument is `hasFloatingStrikes`: false, the strikes are absolute. The fifth is an
  at-the-money volatility that QuantLib reads only when strikes float; 0.0 is passed and the
  answer does not depend on it (tried: the fitted volatilities are identical with another value).
- The starting point, each a literal: `a = 0.01`, `b = 0.05`, `sigma = 0.2`, `rho = -0.7`,
  `m = 0.1`. QuantLib's order here is a, b, sigma, rho, m: hand them over by name, through one
  function, as `generate_svi_slice.py` does for the slice.
- The five `False` are "is fixed": every parameter is free. The last `False` is `vegaWeighted`.
- Everything else is QuantLib's default: Levenberg–Marquardt, and one fit from the starting
  point unless its error exceeds QuantLib's acceptance level of 0.002.

The document carries, in `SCHEMA.md`'s form, the schema id, the generator, the documentation, the
market file's name, the oracle (library, version, binding, the class, each argument above and
the defaults relied on), the conventions (a line of units for every field), the tolerances
(`fitted_vol: 1e-4`, the tolerance the library's fit is held to against these rows, in
volatility), the fields, the counts, and two lists, each one row a line:

- `slices`, one row an expiry, fields in this order: `expiry_days`, `a`, `b`, `rho`, `m`, `sigma`
  (QuantLib's `a()`, `b()`, `rho()`, `m()`, `sigma()`), `rms_error` (`rmsError()`), `max_error`
  (`maxError()`), `end_criteria` (`endCriteria()` as an integer).
- `fits`, one row a quote, in the market file's order, fields in this order: `expiry_days`,
  `strike`, `vol` (`volatility(strike)`).

`golden/verify_svi_fit.py`, without QuantLib:

- the 81 rows of `fits` are the market file's 81 quotes, expiry and strike, in its order;
- every `vol` is `sqrt(w(ln(strike / forward)) / expiry_years)` from that expiry's row of
  `slices`, with the forward and the years from the market file, within 1e-13 of
  `max(|vol|, 1)`;
- every expiry's `max_error` is the largest `|vol − quote|` over its rows, and its `rms_error` is
  `sqrt(sum of squared differences / (n − 1))`, QuantLib's definition, each within 1e-12;
- every `max_error` is below 0.001;
- every slice is inside QuantLib's own domain, and neither of QuantLib's guards acted on a row
  (`verify_svi_slice.py` has both checks: share them);
- the document's structure, as the other verifiers hold it.

`golden/SVI-SCHEMA.md` gains the file, in the document's own form: what it is (QuantLib's fit of
the committed market, not the library's), how QuantLib is called and why the weighting is off,
that QuantLib's limit on `rho` is ±0.999999 and its 91-day answer sits on it, the fields, the
tolerance, how to regenerate and verify, and who reads it. `golden/README.md` gains its row and
its sentence. The `golden` job of CI gains the verifier, the generator with
`git diff --exit-code`, and the new step's id in the upload's condition.

**The numbers a Linux host gives.** The orchestrating session ran this specification on Linux
x86-64 with QuantLib 1.43, on a host where every existing generator reproduces its committed file
byte for byte. The digest is T7's: SHA-256 of
`"\n".join(json.dumps([row[f] for f in FIELDS], separators=(",", ":")) for row in rows)`.

| Rows | Count | Digest on Linux |
|---|---|---|
| `slices` | 4 | `81caeec0ab926af334df6e65d2d4dee6e147f141d476b2439ee31495fc40105b` |
| `fits` | 81 | `6fb4d59a3dc04b074543c02187cca004f9f3143645dc637441ab78c1681d7b0a` |

| Days | `a` | `b` | `rho` | `m` | `sigma` | `max_error` |
|---|---|---|---|---|---|---|
| 91 | 0.004626655458228105 | 0.014438427432252165 | −0.9999989998181806 | 0.1095837771317997 | 0.047407317748189286 | 0.0008226447171647 |
| 182 | 0.009372999673344784 | 0.025006250759441843 | −0.9805257789159215 | 0.13807603417247888 | 0.07858854585044231 | 0.0007021205497541039 |
| 365 | 0.01651962142874016 | 0.04327741238271222 | −0.8115670287651408 | 0.21712695088633657 | 0.17972916722832627 | 0.00038305844974528824 |
| 730 | 0.02450090299309249 | 0.06578663031175112 | −0.674177199323636 | 0.3937914252689333 | 0.4079165287176329 | 0.00004224916595779726 |

`end_criteria` was 3 at every expiry. Each `vol` was reproduced by the formula with a difference
of zero.

**This file is an optimiser's stopping point, so it is less exact than T7's.** From a different
starting point QuantLib's fitted volatilities moved by up to 1.8e-8. On another platform expect
differences of that size, not of a last bit. So:

- A count, a strike, or a volatility that differs from the table by more than 1e-6 is a wrong
  generator. Fix it, or stop and report both numbers.
- Anything smaller is the platform. The committed bytes are Linux's, by the route
  `golden/SVI-SCHEMA.md` already describes: commit what your machine writes, push, and when CI's
  `golden` job fails at this file's regenerate step, download `regenerated-golden`, run the
  verifier on its `svi_fit.json`, and commit that file.
- On the file CI wrote, both digests must match exactly. If one does not, stop and report.

## D. A minimiser

**Ruled** (`api: A`, `method: A`): `nelder_mead`, in a new header `include/touchstone/minimise.hpp`,
a general minimiser of a function of a few variables, beside `brent` and in its style: a settings
struct that says when to stop, a result struct that says where it stopped, how many evaluations
it took and whether it converged. Running out of evaluations returns `converged = false`; it does
not throw. The same start gives the same answer, bit for bit: nothing random.

The method is Nelder and Mead's (Nelder and Mead, "A simplex method for function minimization",
The Computer Journal 7(4), 1965): reflection, expansion, contraction and shrink, with the
standard coefficients 1, 2, 1/2 and 1/2. How the first simplex is built from a starting point,
and the exact stopping rule, are yours: say both in the header.

Tests, in their own suite: a quadratic bowl in two and in three variables, to its known minimum;
Rosenbrock's function, to (1, 1); a start already at the minimum; an evaluation budget too small,
which returns `converged = false` and the best point seen; the same call twice, bit for bit; a
function that returns a NaN or an infinity somewhere, which must not corrupt the search (say what
it does, and test it).

## E. The fit

**Ruled** (`api: A`): `SviQuote`, a plain struct of `k` and a volatility; `SviFitSettings`, the
limits below and the fixed starting points; and

```
fit_svi_slice(quotes, expiry_years, settings)
```

returning the fitted `SviSlice` with a report: the largest and the root-mean-square error in
volatility, each limit the answer sits on, and how many evaluations it took. Names may change
only on a collision, reported. The signatures and types are yours, in `svi.hpp`'s style. Put the
fit where it reads best: in `svi.hpp` and `svi.cpp`, or in a header and source of its own.

**Ruled** (`method: A`): the quasi-explicit fit of De Marco and Martini ("Quasi-Explicit
Calibration of Gatheral's SVI model", Zeliade Systems white paper ZWP-0005, 2009, revision 1.2.0
of 2012). With `m` and `sigma` held fixed, and `y = (k − m) / sigma`,

```
w = A + d y + c sqrt(y² + 1),      c = b sigma,   d = rho b sigma,   A = a
```

is a straight-line combination of `A`, `d` and `c`. So for each `(m, sigma)` the best three are a
least-squares problem in three unknowns inside limits that are straight lines, and it is solved
exactly: the stationary point if it is inside the limits, otherwise the least value over the
faces, edges and corners. Only `m` and `sigma` are searched, by `nelder_mead`, from a fixed set
of starting points, and the best of them is the answer. The same quotes always give the same
slice. (The paper writes SVI for variance and carries a factor of `T`; in total variance against
`k`, as here, it has none.)

**Ruled** (`objective: A`): squared error in volatility, every quote counted equally. The inner
problem is linear in total variance, so each quote's total-variance error is divided by
`2 vol T`, which makes it the volatility error to first order:

```
minimise   sum over quotes of  ( (w_model(k_i) − vol_i² T) / (2 vol_i T) )²
```

That is the one approximation, and it is stated in the header. The report's two errors are the
true differences in volatility.

**Ruled** (`limits: A`): `|rho| ≤ 0.999`; each wing's slope below 2; `sigma ≥ 0.005`; `a ≥ 0`; at
least five quotes, at distinct strikes, each with a volatility above zero. Each limit is a
setting with that default, and the report names every limit the answer sits on. In the inner
problem's terms: `c ≥ 0`; `|d| ≤ 0.999 c`; `c + |d|` held below `2 sigma`; `A ≥ 0`.

**Beyond the rulings, decided here, yours to improve and report:**

- **A ceiling on `A`.** The paper also keeps `A` at or below the largest quoted total variance.
  The session's transcription kept it. Keep it, as a setting, and have the report name it like
  any other limit.
- **"Below 2" has to be a number.** A fitted slice must never be one that `butterfly_test`
  reports as too steep. Choose how the limit is represented so that holds after rounding, test it
  on quotes built to push a wing to the limit, and say what you chose.
- **The search's variables and starting points.** The transcription searched `m` and
  `ln(sigma − 0.005)`, from twelve starts: `m` at half the lowest `k`, zero, half the highest `k`
  and the highest `k`, each with `sigma` at 0.05, 0.2 and 0.6. That reached the answers below. It
  cost 20,000 to 55,000 inner solves a slice, which is more than it needs: fewer starts or a
  looser stop that still lands on the same answers is an improvement. Report the evaluations and
  the time of one fit.
- **What is refused,** with `std::invalid_argument`: fewer than five quotes; two quotes at the
  same `k`; a `k` or a volatility that is not finite; a volatility of zero or less; an expiry of
  zero or less; settings that are not finite, or that contradict themselves.
- **What cannot be returned.** The result is a slice `require_valid` accepts, or the fit throws
  `std::runtime_error` saying why. If the best `c` is zero the slice is flat and `rho` has no
  meaning: return `rho = 0`, `b = 0`.
- **Each expiry is fitted on its own.** Nothing here stops two fitted slices crossing; batch 2's
  calendar test reports it if they do.

## F. The tests

In a suite of their own. The market and both reference files are read from `golden/`; do not
retype a quote or a slice. A quote's `k` is `log_strike_over_forward(strike, forward)` with the
market file's forward.

**Ruled** (`tolerances: A`). Each test prints its worst case and the pack quotes it beside the
tolerance. A tolerance that fails is reported to the owner, not loosened.

| # | What agrees with what | Tolerance | The session's Python measured |
|---|---|---|---|
| 1 | The fit's five numbers with those of an exact SVI slice sampled at the market's strikes, scaled as `SCHEMA.md` scales | 1e-9 | 4.0e-12 at worst (`rho`, `skew-730d`) |
| 2 | The fitted volatility with each of the market's 81 quotes | 0.001 (10 basis points) | 0.000821090, 0.000700921, 0.000382718, 0.0000422451 at worst, by expiry |
| 3 | The fitted volatility with `golden/svi_fit.json`'s, at each quote | 0.0001 (1 basis point) | 0.0000022, 0.0000012, 0.0000003, under 0.0000001, by expiry |

How 1 is run: `skew-91d`, `skew-182d`, `skew-365d` and `skew-730d` of `golden/svi_slice.json`,
each sampled at the strikes the market quotes at that slice's own expiry (11, 16, 23 and 31
quotes), with the market's forward; and `symmetric` at the 365-day strikes. The volatilities
handed to the fit are the library's own `vol(slice, k)`.

Test 2's worst case is close to its tolerance, 8.2 against 10 basis points. The library's fit
should land where the transcription did. If it lands above 0.001, stop and report: do not loosen
it.

**More that the tests hold:**

- **Where the fit lands on the market,** as a record and held loosely, to 1e-3 scaled. The
  transcription's `(a, b, rho, m, sigma)`: 91 days (0.004625, 0.014446, −0.999, 0.109620,
  0.047439); 182 days (0.009373, 0.025005, −0.980592, 0.138072, 0.078581); 365 days (0.016520,
  0.043276, −0.811601, 0.217123, 0.179724); 730 days (0.024501, 0.065787, −0.674178, 0.393791,
  0.407916). Its root-mean-square errors, as the square root of the mean square: 0.000466696,
  0.000354718, 0.000163436, 0.0000141393. If the library finds a better fit, a smaller sum of
  squares, that is a finding: report both.
- **The limits the report names.** At 91 days `rho` sits on its limit and nothing else does. At
  182, 365 and 730 days the answer sits on no limit.
- **The fitted slices are sound.** Each of the four is accepted by `require_valid`, and
  `butterfly_test` at its defaults finds nothing: the transcription's least `g` was about 0.30,
  0.31, 0.32 and 0.35.
- **A slice outside the limits is not recovered, and the report says why.** `vogt` has
  `a = −0.041`. Sampled at the reference file's 41 strikes at a forward of 100 and fitted with
  the defaults, the answer has `a = 0`, the report names that limit, and the largest error is
  about 0.024. With the floor on `a` set to −0.1 the fit returns `vogt`'s five numbers (the
  transcription: to 6e-13).
- **Wide strikes.** `skew-365d`, `symmetric` and `fails-near-the-money` sampled at those 41
  strikes are each recovered to 1e-9 (the transcription: 4e-13 at worst).
- **Every limit as a setting:** `|rho|` set to 0.95 gives `rho = −0.95` at 91 and at 182 days,
  with largest errors of about 0.000837 and 0.000724.
- **Every refusal, at its boundary:** four quotes refused and five accepted; two quotes at one
  `k`; a volatility of zero.
- **The same quotes twice** give the same slice, bit for bit.
- **No NaN.** A sweep of quote sets the fit accepts, including five quotes only, quotes on one
  side of the forward only, a nearly flat smile and very small and very large volatilities:
  every answer is a valid slice with a finite report, or a `std::runtime_error`.

## G. The build

The new sources join the library's and the new headers the list of headers each compiled alone.
Warnings stay errors on both compilers. The WebAssembly build still passes its size check and
its smoke test: report the artifact's size beside `main`'s.

## H. The review

When the code and tests are written and green: a review, by an agent that did not write the
change, for repeated code, for anything asserted in a header and not tested, and for mutants of
the fit that no test catches (a limit dropped, a weight dropped, the sign of `d`, the search's
best start not taken). Its findings and how each was closed go in
`docs/evidence/T8/batch-1/review.md`.

## The log

`docs/evidence/T8/batch-1/log.md`, in P7's form, with the work order at its top (P3). Beside it,
`outputs.txt`: the baseline suite and the suite after, on each compiler; the new tests' printed
worst cases beside their tolerances; the four verifiers' and the new verifier's output; the two
digests on the committed file; the evaluations and the time of one fit; the CI run's address and
its jobs' results. No `summary.md` yet: that is the milestone's close, in batch 2.

## The commits

Commit as the work divides; these are the least, with their messages. Put in what you found
where a body says so.

1. Section A, with this brief, unedited, as `docs/briefs/T8-batch-1-fit.md`:

```
ROADMAP: T8's surface answers from its first expiry to its last

The owner's ruling ends: A, of "T8 entry rulings": the surface refuses
an expiry outside its first and last, so T8's deliverable is a
volatility at any strike and at any expiry in that range, where it said
any strike and expiry. On the generated market, reading outside the
range was wrong by 35 to 171 basis points of volatility, against 16 to
32 between expiries.

docs/briefs/T8-batch-1-fit.md is the brief this commit and the next
five follow.
```

2. Section B:

```
T7's pack names test_american.cpp, and the tests share one days-in-a-year
```

3. Section C:

```
QuantLib's own SVI fit of the generated market, with generator and verifier

The reference the library's fit is held to (the owner's rulings oracle: A
and objective: A): QuantLib 1.43's SviInterpolatedSmileSection fitted to
each expiry of the committed market with its vega weighting off, its
fitted volatility at each of the 81 quotes and its five numbers for the
record. verify_svi_fit.py re-derives every row from the formula.
SVI-SCHEMA.md, the README and CI's golden job follow.
```

4. Section D:

```
minimise.hpp: Nelder and Mead's simplex, tested on functions whose minima are known
```

5. Section E and F:

```
SVI: the fit of a slice to quotes

The quasi-explicit fit of De Marco and Martini: for each m and sigma the
other three numbers are an exact least-squares solve inside straight-line
limits, and only m and sigma are searched, by Nelder and Mead from fixed
starting points. It makes the squared error in volatility small, to
first order, with every quote counted equally. Limits: |rho| at most
0.999, each wing's slope below 2, sigma at least 0.005, a at least 0;
the report names every limit the answer sits on. Held to exact slices,
to the generated market's quotes and to QuantLib's own fit.
```

6. The review's closure, if it changed anything, with a subject that says what; then the log:

```
T8 batch 1: the log and its outputs
```

If CI's files had to be fetched for section C, that is one more commit:
`The fit's golden file as Linux writes it`.

## Finish

Push `m/T8`. CI's six jobs on the last commit must all pass. No pull request.

Report, in this order:

1. The branch's head and each commit's hash and subject.
2. Section F's table again with your measured worst case in place of the session's, on each
   compiler.
3. Where the fit landed on the market, beside the transcription's five numbers at each expiry,
   and which limits each report names.
4. The two digests on the committed `svi_fit.json`, and whether CI's file had to be fetched.
5. `nelder_mead`'s first simplex and stopping rule, and the fit's starting points, evaluations
   and time.
6. How "below 2" is represented, and every refusal and limit beyond the rulings.
7. The review's findings and how each was closed.
8. The WebAssembly artifact's size beside `main`'s, and CI's run with each job's result.
9. Anything else you decided that this brief did not, and anything found and not fixed.

## Stop and report, without working around it

- A tolerance of section F that fails after you are sure the code is right.
- A digest from CI's own `svi_fit.json` that is not section C's.
- The fit landing somewhere other than the transcription's answers by more than 1e-3, with a
  larger sum of squares.
- Any existing test that no longer passes unchanged, or any line an existing test prints that
  changes.
- Anything that would need a change to `wasm/`, `ARCHITECTURE.md`, `README.md`,
  `CONSTITUTION.md`, an existing golden file's bytes, or `ROADMAP.md` beyond section A.
