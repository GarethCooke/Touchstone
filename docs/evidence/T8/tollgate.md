# T8 — the tollgate's defects, and what changed

## 1. The verdict

The T8 tollgate (Fable, 2026-12-11) ran against `fc1058b`: **PASS WITH DEFECTS**
([verdict.md](verdict.md), committed unedited). It followed every row of the claims map to the
test or file it names, and built, ran and probed the branch with g++ 13.3 and clang 18.1: 204
cases and 4,209,914 assertions on each, none failed. It found all five exit criteria met and
nothing wrong in the library's arithmetic. It checked the fit against scipy from 301 starts and
by differential evolution, and found nothing lower on the market. It re-established criterion 5
from `main`, and criterion 3 at 20,010 points. It found six defects, two medium and four low.
Five were words in the documents or the pack. The sixth was a refusal of the fit that can be
reached, that no test held, and that the pack said could not be reached: with a floor on `a`
below zero, the fit's last `require_valid(slice)`.

The owner ruled on 2026-12-12: the fit with a floor on `a` below zero keeps refusing, and the
method does not change; a test holds the refusal, and the documents say when it happens. The
two repeats of T7's test code are shared.

No number the library returns changed. Under `include/` the one change is the comment on
`min_a`; `src/`, `wasm/`, `CONSTITUTION.md`, `ROADMAP.md`, the version and every golden file's
bytes are unchanged. Old text below is at `fc1058b`.

## 2. What changed

| # | Where | Was | Now | `claims.md` |
| --- | --- | --- | --- | --- |
| 1 | `ARCHITECTURE.md` §1, "What is claimed" | "the fit, given quotes that are exactly a slice, returns its five numbers within 1e-9" | "given quotes that are exactly one of the slices the tests sample, each inside the fit's limits, returns that slice's five numbers, each within 1e-9, relative where the number is above one" | 188 |
| 1 | `ARCHITECTURE.md` §1, "What is not" | Nothing on what the fit does not recover | A slice outside the limits is not recovered: the tests' vogt, `a` below zero, is fitted with `a` on the default floor of zero, about 0.024 in volatility from its quotes. Quotes that do not reach a slice's vertex fix its volatilities, within 1e-9, and not its five numbers; how far those are, 2e-8 on one build, is reported and not held | 253, 254 |
| 1 | `tests/test_svi.cpp` | No test of a slice whose vertex is beyond its quotes | New case, "quotes that stop short of a slice's vertex fix its volatilities, not its five numbers": `(0.01, 0.2, −0.6, 0.9, 0.05)`, an expiry of 1, nine quotes at `k` from −0.4 to 0.4 by 0.1. It asserts every quoted volatility within 1e-9 and prints the five numbers' worst without asserting it | 254 |
| 1 | `summary.md`, criterion 1 | "Each of the four `skew-*` slices sampled at the market's strikes, and at the 41 wide strikes" | The four `skew-*` and `symmetric` at the market's strikes; `skew-365d`, `symmetric` and `fails-near-the-money` at the 41 wide strikes; and what is not held, with a link here | — |
| 2 | `svi_fit.hpp`, `min_a` | "below zero lets the fit reach a slice whose `a` is negative, if its least total variance is above zero" | The slice's own condition is not a straight line in the inner problem's unknowns and is not one of its limits. At a floor of zero or above it holds wherever `a` or `b` is above zero. Below zero the limits no longer keep it, and where the best fit found has none the fit refuses it with `std::runtime_error` and does not look for a valid slice near it | 257 |
| 2 | `ARCHITECTURE.md` §5, the fit | "every limit on the slice is a straight line in them" | "every limit the fit holds on them — `b` at least zero, `|rho|` at most its setting, each wing's slope below its limit, and a floor and a ceiling on `a` — is a straight line in them". Then the slice's own condition, why the default floor makes it follow, and the refusal below a floor of zero, held by a test | 217, 257 |
| 2 | `ARCHITECTURE.md` §1, "What is not" | — | "Below a floor of zero on `a`, the fit can refuse quotes it would fit at the floor of zero (§5)" | 255 |
| 2 | `tests/test_svi.cpp` | No test held the refusal | New case, "below a floor of zero on a, a best fit without a least total variance above zero is refused": nine quotes at `k` from 0 to 0.4 by 0.05, total variance `0.01 + k`, an expiry of 1. Refused at floors of −1, −0.05 and −0.001, each a `std::runtime_error` naming the slice's condition. Fitted at the defaults, the report naming rho, sigma and the floor on `a`; `a`, `rho` and `sigma` asserted on their limits, `b`, `m` and the largest error printed | 255, 256, 257 |
| 2 | `summary.md`, "Found and not fixed"; batch 1's `log.md`, "Not done"; batch 1's `review.md`, finding 10 and the surviving mutants | The wing check and `require_valid(slice)` "can't be reached while the rest is right" | Corrected in place. The wing check is still reached by no test: the inner problem's margin keeps every answer's slopes below the limit. `require_valid(slice)` is reached below a floor of zero, and a test now holds it | 220 |
| 3 | `ARCHITECTURE.md` §4 | `std::invalid_argument` only | `fit_svi_slice`, `butterfly_test` of a slice or a surface, and `calendar_test` also throw `std::runtime_error`, for a result the library will not return rather than an input it will not accept; each case named; every other throw is an `std::invalid_argument`. §6's first rule, about an input outside the domain, stays true as written | 256 |
| 4 | `ARCHITECTURE.md` §1, `README.md` | "within 0.02"; "within 0.001", "within 1e-4", "within 1e-12" and "within 1e-9" without a unit | "within 0.02 in price, on a spot of 100"; "in volatility" on 0.001, 1e-4 and 1e-12, the last "relative where the volatility is above one"; the five numbers' 1e-9 "relative where the number is above one" | 187, 188, 189, 191, 246 |
| 4 | `ARCHITECTURE.md` §4, `fit_svi_slice`'s defaults | "tolerances 1e-11 and 1e-14" | "tolerances 1e-11 in `m` and `ln sigma` and 1e-14 in the value relative to the quotes' size" | 208 |
| 5 | `summary.md`, criterion 5 | Batch 2's step only: 183 cases from `307d417` | Three steps: `af1b934` to `307d417` (153 cases, 4,206,392 assertions, every line unchanged; batch 1's `outputs.txt` §2), `307d417` to `fc1058b`, and this step's. Names the one edited line of a v1 test: `tests/test_american.cpp` line 342, `/ 365.0` to `/ touchstone::testing::days_per_year`, in `156f940` | — |
| 6 | `claims.md` row 197 | "each end and the double beyond it, through every entry point": `price` was refused only at 1.5 | **The test was extended.** "every refusal of an expiry, at its boundary" now refuses `price` at the double beyond each end too, with the same reason, wherever the other four are refused: eight assertions added. The row names the five entry points that take an expiry | 197 |
| 6 | `claims.md` row 224 | "too steep exactly beyond where the line reaches 2" | **The row was reworded.** "not too steep 0.01 of the way between the expiries before where the line reaches 2, and too steep, with the verdict a wing is too steep, 0.01 of the way after it": what the test holds. "Exactly" at a point that is a quotient of doubles is not held by any test that could be written cheaply | 224 |

`claims.md` gained rows 253 to 259: the two statements of "What is not" (253, 254), the refusal
below a floor of zero (255, 257), `std::runtime_error` (256), §11's row (258) and the README's
T8 row (259). Row 243 is §10.1's T8 row, now dated. Rows 187, 188, 189, 191, 197, 208, 217,
220, 224 and 246 changed as above.

### The two new tests, on each compiler

| | g++ 15.2 | clang 22.1 | The brief's session, g++ 13.3 |
| --- | --- | --- | --- |
| Vertex beyond the quotes: every quoted volatility (asserted, 1e-9) | 2.22e-16 | 2.22e-16 | 2.3e-16 |
| Vertex beyond the quotes: the five numbers, scaled (reported) | 2e-8, at `rho` | 2e-8, at `rho` | 3.0e-8 |
| Below a floor of zero: refused at −1, −0.05, −0.001 | each | each | each |
| The same quotes at the defaults: `a`, `b`, `rho`, `m`, `sigma` | 0, 0.50135584, 0.999, −0.00943308854, 0.005 | the same | 0, 0.50135584, 0.999, −0.00943308857, 0.005 |
| The same: on its limits; largest error | rho, sigma, a floor; 0.000675122857 | the same | —; 0.000675 |

## 3. The two repeats of T7's test code, shared

Finding 9 of batch 2's [review](review.md), parts (c) and (d).

- **(c) The soundness checks.** `unsound_stretches(stretches, least, range)` holds a scan's
  least value and its stretches: below zero exactly where there is a stretch, and each stretch
  inside the range with its ends in order. `unsound_report(report, range)` holds a butterfly
  report: a finite least `g`, no NaN where it was found or in either wing's slope, then
  `unsound_stretches`. T7's sweep of slices calls `unsound_report` where it had the three checks
  inline. The surface's sweep calls `unsound_report` for each butterfly report and
  `unsound_stretches` for each calendar pair; its lambda `stretches_sound` is gone.
- **(d) The loop over stretches.** `check_stretches(got, expected)` holds each stretch's ends to
  the known-answer tolerance and both of its range-end flags exactly. `check_scan` (T7's) and
  `check_calendar` (the surface's) both call it. T7's known answers became `NegativeStretch`es,
  and its `KnownStretch` is gone. Each known stretch now states `lower_is_range_end` as `false`,
  and the check compares it. That is what `CHECK_FALSE(stretch.lower_is_range_end)` asserted
  before, for every one of T7's stretches.

Nothing T7's cases held was weakened. Every assertion they made is still made, one for one:
`check_stretches` makes the same `REQUIRE` and the same four checks a stretch, and each sweep
still ends in `CHECK(broken == 0)`. A report the sweep of slices finds unsound now counts once
rather than once a fault. It still fails the case, and the first fault is still named.

**The comparison** (`tests.txt` §7). Each compiler's whole-binary output at `fc1058b` against its
own after this step:

- Every line printed from outside `tests/test_svi.cpp` is identical, line numbers included.
- Every line printed from `tests/test_svi.cpp` has the same text, in the same order. All 102
  moved, because the shared functions are defined above them, before their first use. Each one
  is listed in `tests.txt` §7, with its old and new line.
- Test cases: 204 before, 206 after, the two new ones. No case's name changed.
- Assertions: 4,209,914 before, 4,209,931 after. That is +9 in the two new cases and +8 in
  "every refusal of an expiry, at its boundary" (defect 6). Sharing changed the count by none.

## 4. The two small things

**`ARCHITECTURE.md` §5, "The join".** The 137-character line is wrapped as the rest.

**A printed figure's digits depend on which cases ran before it.** Found, and nothing changed.
doctest builds every `MESSAGE` in one thread-local `std::stringstream` (`g_oss` in
`doctest.h`), which it never resets. A manipulator streamed straight into a `MESSAGE` acts on
that stream:

- `std::setprecision(n)` is applied, and stays applied for every later `MESSAGE` in the run.
- `std::scientific` and `std::fixed` are not applied: doctest finds no insertion operator for a
  function pointer and prints `{?}`. The whole binary prints `{?}1.07e-12`, `{?}9.99e-13`,
  `{?}22.13` and `{?}0.0198`.

Fourteen messages do this, in seven v1 test files: `test_american.cpp` 92, 198, 280 and 351;
`test_bump_greeks.cpp` 298; `test_implied_vol.cpp` 384 and 613; `test_paths.cpp` 227;
`test_pde.cpp` 582 and 667; `test_rng.cpp` 275, 315 and 406; `test_tridiagonal.cpp` 506. In the
whole binary, files run in name order. The last of them before `test_minimise.cpp` and
`test_svi.cpp` is `test_implied_vol.cpp` 613, which leaves a precision of 3, so every later
message that streams a double with no precision of its own prints three digits. Paired with
`test_minimise.cpp` alone, `test_implied_vol.cpp`'s cases "Brent finishes what Newton cannot"
and "the price round trip, on every golden row" each leave it so; no other case of that file
does. Run alone, a suite starts at the default of six.

Run alone, seventeen lines print other digits than the whole binary prints: four in
`test_minimise.cpp`, eleven in `test_svi.cpp`, one in `test_rng.cpp` and one in
`test_tridiagonal.cpp` (`tests.txt` §7 lists them). Among them are the tollgate's 3.22908e-13
against 3.23e-13, and "1.125 ulps" against the "1.12 ulps" row 211 quotes. The tollgate's
other figure, 1.93053e-15, does not appear on this machine's builds, whose late digits differ
from g++ 13.3's.

Putting it right at its source, by keeping those fourteen messages from leaving the stream
set, would change what the whole binary prints. Every later figure that now prints three
digits would print six, and the `{?}`s would go. The pack quotes the whole binary's figures,
so nothing was changed. Setting the precision in each of the seventeen receiving messages
instead would leave the whole binary's lines as they are, but would edit v1 tests and leave
the leak in place. That is the owner's to rule. The two new tests format their figures in
streams of their own and depend on no earlier case.

## 5. Left, with reasons

- **Four of the six `std::runtime_error`s are reached by no test:** the fit's wing check, a best
  fit that cannot be valued at a quote, errors that overflow a double, and the scans' root
  search. Each guards against a fault elsewhere, and no input found reaches it. The wing check
  is held off by the inner problem's margin. No bracket found exhausts the root search's
  budget (batch 2's review, finding 14). `claims.md` row 256 says which test holds each of the
  other two.
- **The order-dependent digits** above.
- **The fit's method below a floor of zero**, by the owner's ruling. Whether the fit's settings
  are bound whole or at their defaults is among T9's entry rulings, as the verdict says.
- **The verdict's other notes:** `ROADMAP.md`'s T8 sentence (P7), proposed amendment A20 and
  the portfolio's write-up are the owner's and P3's, and nothing here changes them.
- **`diff.txt`** records batch 2's diff and is not regenerated. This step's commits are on the
  branch.

## 6. Every number unchanged

- **Object code.** Release (`-O3 -DNDEBUG`), g++ 15.2.0: the ten library object files built from
  this step's sources are byte-identical to those built from `fc1058b` (`build.txt` §6).
- **The WebAssembly artifact** is 214,865 bytes, main's size. Its two files' SHA-256 are main's
  (`build.txt` §6). Smoke test: 24 of 24.
- **Every line the existing tests print** is unchanged in text (§3 above).
