# T8 — tollgate verdict

Tollgate T8 · 2026-12-11 · Fable review per constitution §6.
Reviewer: a fresh Fable session in the owner's Claude Project (configured model id
`claude-fable-5-2`), opened from `touchstone/T8-tollgate-handover.md`, which the v2 session
wrote. §6 asks for a session that reads only the pack. This one was fresh and did not stop at
the pack: as the handover asked, it followed every row of the claims map to the test or file
the row names, and it built, ran and probed the branch. What the handover says the v2 session
had established was not used as evidence. Every figure below was produced here.

**Basis.** `m/T8` at `fc1058b`, fifteen commits on `main` at `af1b934`. Read: `CONSTITUTION.md`
and the v2 section of `ROADMAP.md` on the branch; the pack's `summary.md`, `claims.md`,
`tests.txt`, `review.md`, `diff.txt` and both batch logs; every line the branch adds to or
changes in `ARCHITECTURE.md` and `README.md`; `svi.hpp`, `svi_fit.hpp`, `svi_surface.hpp`,
`minimise.hpp`, `detail/svi_scan.hpp`, the smile's part of `detail/scales.hpp`, `svi.cpp`,
`svi_fit.cpp` and `svi_surface.cpp` in full; `tests/test_svi.cpp` from the fit's suite to the
end; the fit's section of `golden/SVI-SCHEMA.md`; `ci.yml`. Re-established here:

- **Build and suite.** g++ 13.3.0 and clang 18.1.3, RelWithDebInfo, warnings as errors, no
  warning: 26 of 26 ctest entries on each; 204 cases and 4,209,914 assertions, none failed.
  The whole binary prints the same lines on both, apart from the line number a `MESSAGE` that
  spans lines is reported at.
- **Criterion 5.** `main` at `af1b934`, built here with g++: 153 cases, 4,206,392 assertions.
  Of the 899 lines its whole binary prints, every one but doctest's two closing counts is in
  `m/T8`'s output, in order and unchanged, file and line numbers included.
- **Criteria 1, 2 and 4, from the tests.** 3.53e-12 against 1e-9. 0.00082109, 0.000700921,
  0.000382718 and 0.0000422451 against 0.001. 2.21855e-06, 1.19938e-06, 3.40825e-07 and
  4.02325e-09 against 1e-4. 0.0123695, 0.0134892, 0.0082856 and 0.000907412 against 0.02, at
  strikes 105, 105, 105 and 110. The pack's figures are another build's and differ in late
  digits, as the documents say they may.
- **The same outside the library.** Python written here, from the five numbers the tests
  print for each fitted slice and the two committed files: the raw formula against the quotes
  and against QuantLib's fitted volatilities, and Black's formula against the quoted prices,
  give the figures above to the digits nine-digit parameters allow.
- **The fit is the least there is to find on this market.** The first-order objective at the
  library's four answers, against scipy's SLSQP from 301 starts and differential evolution
  inside the same limits: equal to ten digits at each expiry, and nothing lower.
- **Criterion 3.** 0 of 20,010 points differ on 11 pairs; 2,001 left out, all on the surface
  whose two slices are the same five numbers. A pair has a stretch below zero exactly where a
  compared spread of prices is below zero.
- **The claims map.** 68 rows, 185 to 252. Every test case a row names exists; every phrase a
  row quotes from a header or a schema is there; every count holds (26 ctest entries, ten
  translation units, twenty-two headers, eight SVI suites, five reference files, 81 quotes).
  Every number and every "every", "any", "never", "always", "exactly" and "identical" in the
  new sentences of the two documents was followed to its row's test or file. The defects
  below are what did not hold.
- **I4 and I19.** Every `#include` in the new headers and sources names a standard header or
  one of the library's own. The library target links nothing new. `wasm/`, `third_party/`,
  `CONSTITUTION.md`, `pyproject.toml` and `uv.lock` have no difference from `main`.
- **CI and the pull request,** read from the owner's linked computer through GitHub's API.
  Pull request #15 is open, mergeable and not merged, head `fc1058b` on base `af1b934`. Runs
  48813320781 (push) and 48814917061 (pull request) on `fc1058b`: six jobs each, all passed.
  The `golden` job among them regenerates each reference file and requires the committed
  bytes.

Not done here: QuantLib was not installed and no reference file was regenerated; the
WebAssembly artifact was not rebuilt; no fault was planted. `build.txt`, batch 1's review, the
two briefs and `tests/test_minimise.cpp` beyond its case names were not read.

## Verdict

**PASS WITH DEFECTS.** Given at `fc1058b`. All five exit criteria are met, and nothing was
found wrong in the library's arithmetic. Six defects, two medium and four low. Five are words
in the documents or the pack. The sixth, defect 2, is a refusal of the fit that can be
reached, that no test holds, and that the pack says cannot be reached.

- **An exact slice is returned within a stated tolerance — pass.** Six slices inside the
  fit's limits, from eight sets of quotes, each of the five numbers within 1e-9.
- **The market's quotes and QuantLib's own fit — pass.** All 81 quotes within 0.001 in
  volatility, and within 1e-4 of QuantLib's fitted volatility.
- **The calendar test from the surface and from closed-form prices (I20) — pass,** in the
  sense T7's criterion was passed in: the same sign at every point compared, and a crossing
  found exactly where the prices cross. The verdict "a later wing is flatter" is a statement
  about `k` beyond any range, and the tests hold it by the wing slopes alone. Checked here on
  the one surface built for it: the later slice is lower from `k` of about ±19, the spread of
  closed-form prices is below zero at ±20, ±25 and ±30, and a scan from −30 to 30 finds both
  stretches.
- **A vanilla from the surface reprices its quote — pass.** All 81 within 0.02 in price.
- **Every v1 test passes unchanged — pass,** with one line to record (defect 5).

## Defects

Against §1's register and the deliverable "`ARCHITECTURE.md` and `README.md` brought up to
date", unless another is named.

1. **`ARCHITECTURE.md` §1, "given quotes that are exactly a slice, returns its five numbers
   within 1e-9" — medium.** Stated of any slice; held on six.
   - The suite's own case "vogt, outside the limits, is not recovered" is a slice it is false
     of at the defaults: `a` is held at 0 and the largest error is 0.0239.
   - Found here: of 20,000 random slices inside the default limits, sampled at 5 to 30 quotes,
     the fit returned every quoted volatility within 1e-9 for all of them and the five numbers
     within 1e-9 for 19,961. The other 39 are out by up to 1.9e-6. In all 39 the slice's
     vertex is outside the quotes, which then do not pin the five numbers down.

   *Fix:* say what is held. For example: "that the fit, given quotes that are exactly one of
   the slices the tests sample, each inside its limits, returns the five numbers within 1e-9".
   Add to "What is not" that a slice outside the limits is not recovered, and that quotes
   which do not reach the vertex fix the volatilities and not the five numbers. Row 188
   follows. The summary's row for this criterion names the slices as they are: four `skew-*`
   and `symmetric` at the market's strikes; `skew-365d`, `symmetric` and
   `fails-near-the-money` at the wide strikes.
2. **The fit with a floor on `a` below zero — medium. Also P5.** Three things, one cause.
   - `ARCHITECTURE.md` §5 says "every limit on the slice is a straight line in them", the
     three unknowns `a`, `c = b sigma` and `d = rho b sigma`. The slice's own condition, a
     least total variance above zero, is `a + sqrt(c² − d²) > 0`, which is not a straight
     line. It follows from the straight-line limits only while the floor on `a` is zero or
     more, the default.
   - With `min_a` below zero, which the header offers and the suite uses for vogt, the fit's
     last `require_valid(slice)` is reached. Found here: quotes at and above the forward
     only, on a straight line in total variance, give `std::runtime_error`, "svi fit: the
     best fit is not a valid slice", on 36 smiles of 36. One of them: nine quotes at `k` from
     0 to 0.4 by 0.05, total variance `0.01 + k`, an expiry of 1 and a floor of −0.05. On
     random smiles with noise of 0.002 in volatility and a floor of −1, 570 fits of 9,000 are
     refused this way, 36 of them among the 3,000 with quotes on both sides of the forward.
   - The summary's "Found and not fixed" and batch 1's "Not done" say this check "can't be
     reached while the rest is right". That holds for the wing check, which was not reached
     here. It does not hold for this one, and no test holds the refusal.

   At the defaults nothing is wrong: 18,000 fits of random smiles here, none refused.
   *Fix:* a test that holds the refusal, with its reason; the two statements in the pack
   corrected; §5's sentence bounded to the limits the fit holds, with what happens below a
   floor of zero. Whether the fit should hold the slice's own condition when the floor is
   below zero, where it now refuses, is a change to the method and the owner's to rule. The
   header already describes the refusal, so documenting and testing it is the reversible
   course.
3. **`std::runtime_error` is nowhere in `ARCHITECTURE.md` — low.** §4 and §6's first rule say
   the library refuses with `std::invalid_argument`. `fit_svi_slice` also throws
   `std::runtime_error`: a search out of evaluations, which the case "a flat smile is fitted
   flat, and a search cut short is refused" holds, and a best fit it will not return. So do
   both scans, where a root search runs out of steps. They are the library's only throws
   that are not `std::invalid_argument`.
   *Fix:* one sentence in §4 and a row. T9 inherits it: `wasm/binding.cpp` says the library
   refuses by `std::invalid_argument`, which it returns as a `RangeError`, and it returns any
   other exception as an `Error`.
4. **"within 0.02" has no unit — low.** `ARCHITECTURE.md` §1 and the README give the
   repricing tolerance as a bare 0.02, and §1 gives 0.001 and 1e-4 without "in volatility".
   The 0.02 is a difference in price on a spot of 100, and the market's cheapest quote is
   worth 0.0102.
   *Fix:* "within 0.02 in price, on a spot of 100" in both; "in volatility" in §1.
5. **The summary's row for criterion 5 — low. P5 as amended by A14.** It gives batch 2's
   step, 183 cases from `307d417`, and not the milestone's, 153 from `af1b934`, which is in
   batch 1's log. It does not say that one line of a v1 test was edited:
   `tests/test_american.cpp` line 342, `/ 365.0` to `/ touchstone::testing::days_per_year`,
   the same value (`156f940`). The criterion holds, as re-established above.
   *Fix:* the row gives both steps and names the line.
6. **Two rows of `claims.md` say more than their tests — low.**
   - Row 197, "each end and the double beyond it, through every entry point": `price` is
     held at an expiry of 1.5, not at the double beyond an end.
   - Row 224, "too steep exactly beyond where the line reaches 2": the test holds 0.01 of the
     way either side of it.

   *Fix:* each row says what its test does.

Not defects, for the record.

- **The decisions the handover lists stand.**
  - `ScanSettings` with no alias: `svi.hpp` is in no release.
  - The calendar verdict's order follows the butterfly's.
  - The ceiling on `a` excludes nothing a quote asks for: a raw SVI slice is nowhere below
    its `a`, so one with `a` above the largest quoted total variance lies above every quote.
  - `ARCHITECTURE.md`'s status claims no version for the surface.
  - A join that would be a NaN or zero is refused; an expiry is at a slice's when the two
    doubles are equal; `price` validates the surface first.
- **The found-and-not-fixed items stand, but for two.** One is defect 2. The other is the two
  repeats of T7's test code, about ten lines each. The reason given is that sharing them
  would edit T7's tests, which "must pass unchanged". No exit criterion asks that of T7's
  tests, since criterion 5 is v1's, and this batch edited T7's two derivative cases in place
  to share their checks. The owner's standing rule on repeated code makes them his call.
- **The 0.02 is the owner's tolerance** and is about twice the cheapest quote's price, so on
  its own it says little about the cheapest quotes. Measured here, the worst error as a
  fraction of its own quote is 3 per cent, at the 91-day put struck at 70.
- **`ROADMAP.md`'s T8 sentence** was changed on the branch by the executing session, from the
  brief, on the owner's ruling `ends: A`. P7 says the roadmap is edited only by the owner.
- **A printed figure's digits depend on which cases ran before it.** A suite run alone prints
  3.22908e-13 and 1.93053e-15 where the whole binary prints 3.23e-13 and 1.93e-15, as if an
  earlier case left the stream's precision set. No assertion depends on it.
- **One line of `ARCHITECTURE.md` §5,** in "The join", is 137 characters wide. Cosmetic.
- **The portfolio's write-up** of `ARCHITECTURE.md` is now behind its source. That is P3's.

## Amendments

One proposed, for the owner to rule.

**A20 (proposed) · §6.** Before: "A tollgate session reads only what the prompt names; it MUST
NOT re-read the codebase unless a defect requires it." After: the same, and where a
milestone's deliverables include a claims map, following each row to the test or file it
names, and building and running the suite, is reading that a criterion needs. Reason: T5's
tollgate recorded this departure and left the question to the owner; T8's handover asked for
the same review, and four of the six defects above could not have been found from the pack.

## Unlocks

T9 — Bound and released (entry: T8), and the study sessions S12 to S14, which need T8.

Before either, in order: the brief that closes the six defects on `m/T8`, which the v2
session writes and re-checks from its commit; the brief that saves this file as
`docs/evidence/T8/verdict.md`, completes T8's row in `ARCHITECTURE.md` §10.1 and adds it to
the README's status table; the owner's merge of pull request #15 and his tick of T8.

T9's first step is its entry rulings, put to the owner before anything is built. From this
tollgate they should include what the binding returns for the library's `std::runtime_error`
(defect 3), and whether the fit's settings are bound whole or at their defaults (defect 2).
S12, 4.2 SVI, can open beside it in a fresh Fable session with the owner.
