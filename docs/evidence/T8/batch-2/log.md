### 2026-12-11 · claude-opus-5-5 · T8 batch 2: the surface, the calendar test and the price; the documents; reviewed, and the milestone closed

## Work order (P3)

**Goal.** Batch 2 of T8, from `docs/briefs/T8-batch-2-surface.md`. Its SHA-256,
`625ce43e…c9d6`, was checked before anything else, and the brief was committed unedited in the
first commit. The batch has six parts:

- slices joined across expiries into a surface (`svi_surface.hpp`, `svi_surface.cpp`), with the
  volatility and the butterfly test at any expiry the surface covers;
- the calendar test, one scan with the butterfly test (`detail/svi_scan.hpp`);
- a European vanilla priced from the surface;
- the tests: rows 4 to 6 of the tolerances, the known answers, the refusals and the NaN sweep;
- `ARCHITECTURE.md`, `README.md` and the claims map;
- a review by an agent that did not write the change.

It then closes the milestone: the evidence pack, the push, CI, and the pull request, which is
not merged.

**Unchanged.** Every existing behaviour, number and printed line, except the scan's refusal
messages (below). Also unchanged: `wasm/`, `CONSTITUTION.md`, `ROADMAP.md`, every golden file's
bytes, and the version (1.1.0).

**Read first (P1):**
- `CONSTITUTION.md` (I4, I6, I19, I20, I21, P2 to P7 as amended by A14);
- `ROADMAP.md`, T8 and T9;
- `ARCHITECTURE.md` and `README.md`, whole;
- `T3a-design-rulings.md`, "Standing rules";
- batch 1's `log.md` and `review.md`;
- T7's `summary.md`;
- T6's `claims.md`;
- `svi.hpp`, `svi_fit.hpp`, `black_scholes.hpp`, `root_finding.hpp`, `detail/scales.hpp`,
  `svi.cpp`, `test_svi.cpp`, `golden/SVI-SCHEMA.md`.

**Steps.**

1. Before anything: `git status --short` showed the brief alone; `m/T8` fast-forwarded to
   `307d417`, the brief's head. The baseline is the whole native suite on g++ 15.2 and
   clang 22.1: 23/23 under ctest, 183 cases and 4,206,998 assertions on each, every printed
   line kept.
2. Sections A to E, the library (`c48fd30`).
3. Section F, the tests (`4e56a8f`).
4. Section G: both compilers, warnings as errors; the WebAssembly artifact and its smoke test.
5. Section H: `ARCHITECTURE.md`, `README.md`, the claims map (`0124ec9`), and
   `verify_svi_fit.py` (`0bbb0ea`).
6. Section I: the review, and its closures (`feb3b16`).
7. This pack, the push, CI, and the pull request.

## Done

- **The surface** (`c48fd30`). `SviSurface` is a vector of slices in strictly ascending expiry.
  - **`require_valid(surface)`** refuses: no slice; a slice the slice's `require_valid` refuses,
    named by its place with the slice's reason; and expiries that do not strictly ascend, naming
    both. Nothing about arbitrage is refused.
  - **`total_variance`, `vol`, `butterfly`** at `(k, T)`. At a slice's expiry the result is the
    slice's own, with no line formed. Between two expiries, each of `w`, `w′` and `w″` is the
    straight line between the two slices' at the same `k`, through `detail::svi_join_weight`
    and `detail::svi_join` in `scales.hpp`. The volatility comes from
    `detail::vol_of_total_variance`, which the slice's `vol` now calls too. `butterfly` is
    `detail::svi_butterfly`, the slice's formulas, applied to the surface's three numbers.
  - **`butterfly_test`**: at a slice's expiry, the slice's report. Between expiries, the same
    scan over the joined smile's `g`, with the line between the two slices' wing slopes.
  - **`calendar_test`**: for each neighbouring pair, the scan of the gap (later less earlier),
    both wings' slopes compared, and a verdict in the order "a later wing is flatter", "the
    slices cross", "none found".
  - **`price(option, market, surface)`**: the forward at the option's expiry, `k`, the
    surface's volatility, and the closed form's `price` at `market.at(vol)`. European only.
- **One scan, one settings type.** `detail/svi_scan.hpp` holds:
  - `scan_below_zero`, T7's walk moved out of `butterfly_test` unchanged, over any function,
    returning the least value, where it was first found, and each stretch below zero;
  - `svi_butterfly_test`, which builds the report from a smile and two wing slopes.

  The slice's `butterfly_test` and the surface's both call `svi_butterfly_test`, and
  `calendar_test` calls `scan_below_zero`. `ButterflyTestSettings` is now `ScanSettings`, with
  no alias. Its `require_valid` serves both tests.
- **The tests** (`4e56a8f`, `feb3b16`). There are three new suites, `svi-surface`,
  `svi-calendar` and `svi-surface-limits`, with 21 cases appended to `tests/test_svi.cpp`
  after its last line, so no existing line moves. The tolerances:

  | # | Tolerance | Worst, g++ 15.2 and clang 22.1 |
  |---|---|---|
  | 4 | none differ | 0 of 20,010 compared, on 11 pairs; 2,001 left out |
  | 5 | 0.02 | 0.0123695, 0.0134892, 0.0082856, 0.000907412 by expiry |
  | 6 | 1e-14 | 0, at 23 slices of 9 surfaces |

  Every known answer holds: the join's to 1e-12 (worst 5.55e-17), the calendar scan's to 1e-9
  (worst 5.15e-13), the reference surface's butterfly scan to 1e-9 (worst 3.23e-13), and the
  fitted rows to their three digits.
- **The derivatives between expiries** go through T7's own checks: its steps, its tolerances
  and its difference formulas, now `slope_check()` and `curvature_check()`. T7's two test cases
  call the same functions, edited in place on the lines they were on, and print what they
  printed. Worst: 5.26e-11 against 1e-7, and 6.85e-8 against 1e-4.
- **Section G.**
  - Both compilers build with warnings as errors. The only warnings are clang's two demoted
    kinds, which are this machine's.
  - The header self-check compiles `svi_surface.hpp` and `detail/svi_scan.hpp` alone.
  - The WebAssembly artifact is 214,865 bytes (69,556 gzipped), main's size. Its smoke test
    passes 24 of 24.
- **Section H** (`0124ec9`). Changes to `ARCHITECTURE.md`:
  - the status;
  - §1 to §6, §8, §9 and §10.1 for the slice, the fit and the surface;
  - §11's row.

  `README.md` gets its opening, the I20 sentence, T7's status, the layout, and the eight new
  suites. `docs/evidence/T8/claims.md` maps every claim added or changed (rows 185 to 252).
  `verify_svi_fit.py` (`0bbb0ea`) now reports a `slices` row at no market expiry as a named
  failure. A planted file gives "no row of slices has the expiry 182d…" and exits 1; the real
  file passes.
- **Section I** (`review.md`). The review found 14 things and ran 51 mutants, of which 10
  survived. All are closed in `feb3b16` except three:
  - two repeats of T7's test code;
  - the root search's budget;
  - one equivalent mutant.

  Each is left with its reason. Against the closed tests, every survivor and the session's two
  further mutants are caught.

## Decisions (with why)

- **Section C's NaN: refuse.** The line is formed, and a NaN anywhere in it is refused, naming
  what could not be joined. Where an infinity has a sign, the join keeps it: two `+inf`, or an
  infinity beside a finite number. A NaN arises only from two cases:
  - opposite infinities, whose line has no sign;
  - an infinity whose weight has rounded to zero, where `0 × ∞` has no value.

  Saturating would have picked a sign the inputs do not give. The weight `t` is always formed:
  the expiries are above zero and strictly ascending, so neither difference in it overflows or
  is zero, and `t` is in `[0, 1]` (a test holds it at the smallest doubles).
- **The equality lookup.** An expiry is at a slice's when the two doubles are equal, found by
  `lower_bound`. A caller that forms `days / 365` the same way both times gets the slice.
- **Refusals added beyond the rulings:**
  - a surface's expiry that is not finite;
  - a line that would be a NaN (above);
  - a joined total variance that rounds to zero (the review's finding 5);
  - a calendar gap formed from a total variance that is not finite, rather than an `inf − inf`
    or a meaningless difference;
  - a root search that runs out of steps, a `runtime_error` in either test, as before.
- **Names.**
  - `ScanSettings`, for the settings of either scan.
  - `SviSurface`, `CalendarVerdict` with `LaterWingFlatter`, `SlicesCross` and `NoneFound`,
    `CalendarPair` and `CalendarTestReport`.
  - The pair's fields: `least_gap`, `least_gap_at`, `negative_stretches`, the four
    `*_wing_slope` and the two `later_*_wing_flatter`.
  - In the detail headers: `detail::scan_below_zero`, `ScanFindings`, `scan_point`,
    `scan_root_budget`, `svi_butterfly_test`, `svi_butterfly`, `svi_butterfly_function`,
    `vol_of_total_variance`, `svi_join_weight` and `svi_join`.
- **The scan's refusal messages now begin "scan:"** where they began "butterfly test:", since
  they serve both tests. "a scan needs at least two points" is now "there must be at least two
  points". T7's tests match the reason's words and pass unchanged; no existing printed line
  changes.
- **Row 4 is held per pair.** The brief asks that "the slices cross" be reached exactly when a
  compared spread is below zero. The verdict alone cannot say that, because "a later wing is
  flatter" outranks it. So the test holds that a pair has a stretch below zero exactly where a
  compared spread is below zero, and that the verdict follows the stated order.
- **Row 6 asserts identity as well as 1e-14.** The header's claim is that the surface is the
  slice there, so the test also asserts a worst difference of exactly zero (the review's
  finding 11).
- **The tests went into `tests/test_svi.cpp`**, for batch 1's reason: they need its loaders and
  helpers. The two derivative checks T7 wrote inline became `slope_check()` and
  `curvature_check()`, defined after the last existing line and declared where T7's code was.
  Nothing existing moved: the file's first 426 lines kept their count, and from line 427 only
  lines 462–466, 473–477, 1116, 1120, 1270 and 1273 differ, each in place.
- **The first commit builds alone.** It changes the name of the settings type, so it carries
  `tests/test_svi.cpp` with that rename and nothing else; the tests are the second commit. Built
  at `c48fd30`, the older SVI and `minimise` suites pass (56 cases).
- **The claims map numbers on from 185.** The brief says T6's last row is 182; it is 184.
- **The American contract is refused by `static_assert`s** on a concept, in `tests/test_svi.cpp`.
  `test_contract.cpp` holds the closed form's refusal the same way, and that file is not edited.

## Not done

- **Two of the review's repeats** (finding 9c, 9d) are left: sharing them would edit T7's
  tests (`review.md`).
- **The root search's budget** in either test is held by no test: no bracket found exhausts it,
  as at T7.
- **Line numbers in clang's output** differ from g++'s for a `MESSAGE` that spans lines. Each
  compiler prints the same lines before and after this batch.
- **The pull request is not merged,** as the brief says.

## Exact next step

T8's Fable tollgate, on the pull request `T8: the fit and the surface`. Then T9: the
WebAssembly binding for D12 and D13, timings, and release 1.2.0, which changes `ARCHITECTURE.md`'s
status sentence.
