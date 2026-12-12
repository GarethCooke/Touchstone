### 2026-12-11 · claude-opus-5-5 · T8 batch 1: the fit of a slice to quotes, held to exact slices, to the market and to QuantLib's own fit; reviewed, and the review closed

## Work order (P3)

**Goal.** Batch 1 of T8, from `docs/briefs/T8-batch-1-fit.md`. Its SHA-256,
`4e4a20a5…cead`, was checked before anything else, and the brief was committed unedited. The
batch has five parts:

- QuantLib's own SVI fit of the generated market, committed as `golden/svi_fit.json` with its
  generator and an independent verifier;
- Nelder and Mead's simplex as a general method (`minimise.hpp`);
- the fit of one expiry's quotes to a raw SVI slice (`svi_fit.hpp`, `svi_fit.cpp`);
- its tests;
- a review by an agent that did not write the change.

The surface, the calendar test, `ARCHITECTURE.md`, the README and the pack's summary are
batch 2's.

**Unchanged.** Every existing behaviour, number and printed line. Also unchanged: `wasm/`,
`ARCHITECTURE.md`, `README.md`, `CONSTITUTION.md`, `ROADMAP.md` beyond section A's sentence,
every existing golden file's bytes, and the version (1.1.0). No pull request.

**Read first (P1):**
- `CONSTITUTION.md` (I4, I6, I19, I20, P2 to P7 as amended by A14);
- `ROADMAP.md`, T8;
- `ARCHITECTURE.md` §4 and §6;
- `T3a-design-rulings.md`, "Standing rules";
- T7's `summary.md` and `review.md`;
- `golden/SVI-SCHEMA.md`, `golden/README.md`, `generator_common.py` and `verifier_common.py`;
- `svi.hpp`, `root_finding.hpp`, `detail/scales.hpp`, `svi.cpp`, `test_svi.cpp`;
- the `golden` job of `ci.yml`.

**Steps.**

1. `main` at `af1b934`, as the brief requires, then `m/T8`. The baseline is the whole native
   suite on g++ 15.2 and clang 22.1: 21/21 under ctest, 153 cases and 4,206,392 assertions on
   each.
2. Section A: ROADMAP's T8 sentence (`12f7c87`).
3. Section B: `test_al.cpp` corrected to `test_american.cpp` in T7's pack, and one
   `days_per_year` (`156f940`).
4. Section C: QuantLib's fit as a golden file, with generator, verifier, schema, README and CI
   (`463145b`). Then CI's own `svi_fit.json`, its digests checked (`2b62e5a`).
5. Section D: `nelder_mead` (`ef0ab7d`).
6. Sections E and F: `fit_svi_slice` and its tests (`25c2775`). Then a fix CI found on Linux
   (`69650a2`).
7. Section G: the build on both compilers and the WebAssembly artifact against `main`'s.
8. Section H: the review, and its closures (`75ff912`).
9. This log and `outputs.txt`, the push, and CI.

## Done

- **Section A** (`12f7c87`). ROADMAP's T8 deliverables sentence was replaced exactly as given.
  `git hash-object ROADMAP.md` is `57fef21c…713d`, the brief's.
- **Section B** (`156f940`). T7's `summary.md`, `review.md` and `batch-2/log.md` name
  `test_american.cpp`. `tests/row_inputs.hpp` holds `days_per_year`, and both `test_american.cpp`
  and `test_svi.cpp` read it, each edited on the line it was already on. Every test prints
  exactly what it printed before, line numbers included, on both compilers.
- **Section C** (`463145b`, `2b62e5a`). There are three new files under `golden/`:
  - `generate_svi_fit.py` fits each expiry of the generated market with
    `SviInterpolatedSmileSection`, vega weighting off, from one fixed starting point, and
    writes `svi_fit.json`: 4 slices and 81 fitted volatilities.
  - `verify_svi_fit.py` imports no QuantLib. It re-derives every fitted volatility from its
    slice (within 1e-13) and each slice's errors (within 1e-12). It holds every `max_error`
    below 0.001, and every slice inside QuantLib's domain with neither of its guards acting.
  - `SVI-SCHEMA.md` and `golden/README.md` describe the file.

  CI regenerates it and requires the committed bytes.

  The committed file is the one CI wrote. The first push's `golden` job failed only at the new
  regenerate step, as expected, since the file committed then was this machine's. Its
  `regenerated-golden` artifact was downloaded; both of section C's digests on it match
  exactly, and its verifier passes. The other golden files in that artifact are byte-identical
  to the committed ones.
- **Section D** (`ef0ab7d`). `nelder_mead<N>` in `minimise.hpp`, in the Lagarias form, with
  coefficients 1, 2, ½ and ½.
  - **The first simplex:** the start, and the start plus `initial_step` along each variable.
  - **The stopping rule:** every vertex within `x_tolerance` of the best in every variable,
    the worst value within `f_tolerance` of the best, and the best finite. Both must hold.
  - **A value that is not finite** ranks as +inf.
  - **A budget too small** returns the best point seen, with `converged = false`.

  There is a `require_valid(SimplexSearch)`, and a braced-start overload. The suite `minimise`
  is in its own file, 12 cases since the review.
- **Sections E and F** (`25c2775`, `69650a2`, `75ff912`). `fit_svi_slice(quotes, expiry_years,
  settings)` works in two levels:
  - **The inner problem:** for each `(m, sigma)`, the best `A = a`, `c = b sigma` and
    `d = rho b sigma`. It is the weighted least-squares problem reduced once by Householder
    reflections. The answer is its stationary point if that is inside the limits; otherwise the
    least objective over every face, edge and corner: 3 levels of `A` times 16 sets of the five
    lines.
  - **The outer search:** over `(m, ln sigma)`, from 12 fixed starts, by `nelder_mead`.

  The suite `svi-fit` is 18 cases, and every section F tolerance holds on both compilers with
  the same worst cases (`outputs.txt` §3):

  | # | Tolerance | Worst |
  |---|---|---|
  | 1 | 1e-9 | 3.52e-12 (skew-730d, rho) |
  | 2 | 0.001 | 0.00082109 (91d) |
  | 3 | 1e-4 | 2.22e-6 (91d), against Linux's QuantLib numbers (2.19e-6 against this machine's) |

- **Where the fit lands.** Within 4.7e-7 scaled of the recorded six-digit landings, at 91d `m`.
  Each sum of squares is the recorded one's within the rounding of its six digits.
  - At 91 days the report names `rho` (at −0.999).
  - At 182, 365 and 730 days it names no limit.
- **Section G.** Warnings are errors on both compilers, and none of ours appeared. The new
  sources and headers join the library's lists, and the headers are compiled alone. The
  WebAssembly artifact is 214,865 bytes (69,556 gzipped), main's size exactly; at `25c2775`
  its `.wasm` was byte-identical to main's. The size check and the smoke test (24/24) pass.
- **Section H** (`review.md`). The review found 19 things and ran 69 mutants, of which 34
  survived. Every finding is closed in `75ff912` except a few, each left with its reason:
  - finding 5, the duplicated `day_count`, which records a different thing;
  - two guards that can't be reached;
  - the rank tolerance against zero;
  - the sort, an equivalent mutant.

  Rerun against the closed tests, 61 of the 69 mutants are caught, and the 8 left are
  equivalent or unreachable.
- **CI.** All six jobs pass on `75ff912` (run 48769795660), and on `69650a2` before it.

## Decisions (with why)

- **The fit's tests are a new suite in `test_svi.cpp`, not a new file.** Section C's documents
  first named a `tests/test_svi_fit.cpp`. The suite needs the slice file's loader, the market file's loader,
  `Worst`, `report` and `scaled_error`, which already live in `test_svi.cpp`'s anonymous
  namespace. A second file would have repeated them or moved them, and moving them would have
  changed the line numbers every existing test prints. The suite is appended after the last
  existing line, so nothing before it moves. `golden/README.md` and `SVI-SCHEMA.md` now name
  "`tests/test_svi.cpp`, suite `svi-fit`" (in `25c2775`).
- **"Below 2" is a margin in the inner problem, and a refusal after it.** The inner problem
  holds `c ± d` at or below `(1 − 1e-12) max_wing_slope sigma`. That is about 4,500 ulps inside
  the limit, against the few ulps of rounding between those numbers and `butterfly_test`'s slopes
  `b (1 ∓ rho)`. The fit then refuses (`runtime_error`) to return a slice whose slope, formed as
  `butterfly_test` forms it, is not below the setting. Wings pushed to 2, 3 and 4 are fitted at
  1.999999999998 and named. A test holds each held slope between `2 (1 − 1e-11)` and 2.
- **On a rho limit the slice's `rho` is the limit itself** (`69650a2`). `d / c` on the rho line
  equals the limit only to a rounding. On Linux it fell one ulp inside −0.95, and section F's
  "|rho| set to 0.95 gives rho = −0.95" failed on the three Linux jobs, though it passed here.
  This was not a tolerance that failed: the library returned the limit's rounding rather than
  the limit it reports sitting on. The library was fixed and the test was not changed.
- **The search is over `ln sigma`, and `sigma` is floored at `min_sigma`.** Taking the log keeps
  `sigma` above zero without a limit the simplex would have to respect, and makes one step and
  one tolerance serve both variables. Below `ln min_sigma` the objective is flat, and a start
  below the floor starts on it (a test holds that).
- **The objective the search compares is divided by `sum (vol_i / 2)²`,** the objective of a
  total variance of zero. With `f_tolerance` absolute, 1e-20 sat below the rounding of some
  objectives and above others: the best start ran out of evaluations on ordinary quotes. Divided
  so, `f_tolerance = 1e-14` is relative to the quotes' own size. The report's `objective` is not
  divided.
- **An unconverged best start is accepted if its value is within `f_tolerance` of zero.** The
  objective is never below zero, so no fit can improve on it by more than that. For a flat
  smile every `(m, sigma)` fits exactly, and there is nothing to converge to. The header states
  this, and the review's closures test both sides of it.
- **The quotes are sorted by `k` before anything else,** so the same quotes in any order give the
  same slice, bit for bit. A test holds that.
- **The report carries `objective`, `evaluations` and `starts`** beside the errors and the
  limits. The objective is the number the starts are compared by, so a test of the best start
  needs it.
- **`min_quotes` must be at least 3,** the unknowns of the inner problem. Its default is the
  ruled 5.
- **`start_m` is a reach in `[−1, 1]`:** a negative `r` starts `m` at `−r` times the lowest `k`,
  a positive one at `r` times the highest. That way the starts follow the quotes, whatever the
  expiry.
- **Twelve starts,** `start_m {−0.5, 0, 0.5, 1}` by `start_sigma {0.05, 0.2, 0.6}`. On the
  market, one start alone lands on the same answers in about 200 evaluations. The twelve are
  kept for quotes with more than one dip, where the test "the best of the starts is the answer"
  needs them. The fit takes 2,298 to 2,387 evaluations, and 2.4 to 3.0 ms (7.9 ms at 91
  days, where `rho` is on its limit and more faces are solved): `outputs.txt` §6.
- **A ceiling on `a`** (`max_a_over_largest_total_variance`, default 1) beside the ruled floor.
  Without it, the search can trade a large `a` against a large `c` far from the quotes. The
  report names it when it binds; it binds on no market expiry.
- **`require_valid(SimplexSearch)`**, so the search's settings are refused before a fit
  prepares its quotes, with the reason.
- **Refusals and limits beyond the rulings:**
  - **Refusals:** `max_wing_slope` above `wing_slope_bound`; `min_sigma` not above zero;
    `min_a` not finite; the ceiling's setting not above zero or not finite; `min_quotes` below
    3; no start, a `start_m` outside `[−1, 1]` or a `start_sigma` not above zero; an expiry not
    finite or not above zero; a `vol² T` or `2 vol T` that a double cannot hold above zero; a
    ceiling on `a` that overflows; a floor on `a` above its ceiling.
  - **`runtime_error`s:** a best start that did not converge (with the exception above); a
    best slice that `require_valid` refuses; a wing at or above its limit; a report that is not
    finite.
- **`SVI-SCHEMA.md` gives this machine's numbers beside Linux's** for QuantLib's fit from other
  starting points. Linux's moved by up to 1.8e-8 and this machine's by 2.5e-8 to 3.7e-8, three
  starts each. A reader on either platform can then see why the tolerance is 1e-4.
- **The review's closures beyond its suggestions:**
  - the sigma-300 case;
  - the check that the `m` found on the sigma floor is the best there;
  - the tie in the simplex's step test;
  - the defaults held in both suites;
  - the header's "the first of equals" for the starts, with the flat smile's answer at the
    first start.

## Not done

- **Finding 5 of the review,** the `day_count` in `defaults_relied_on`, was left with its reason
  (`review.md`).
- **The rank tolerance's value against zero** is justified in its comment, not by a test: no case
  was found that tells them apart.
- **The wing check** at the end of the fit can't be reached while the rest is right, and is not
  tested: the inner problem's limits, with their margin, keep every answer's slopes below the
  limit.
- **`require_valid(slice)`** at the end of the fit was said here, with the wing check, to be
  unreachable. That holds only while the floor on `a` is zero or above, the default, under which
  the limits keep the least total variance above zero wherever `a` or `b` is. Below a floor of
  zero it is reached: T8's tollgate found quotes whose best fit has no least total variance
  above zero (`verdict.md`, defect 2). A test now holds that refusal, "below a floor of zero
  on a, a best fit without a least total variance above zero is refused" (corrected after the
  tollgate; `tollgate.md`).
- **`summary.md`** is batch 2's, at the milestone's close.
- **No pull request,** as the brief says.

## Exact next step

Batch 2 of T8, from its brief: the surface over the four fitted slices, the calendar test, the
price, `ARCHITECTURE.md` and the README, the pack's `summary.md`, and the pull request.
