### 2026-12-10 · claude-opus-5-5 · T7 batch 2: the slice in the library, held to QuantLib, to differences and to prices; reviewed; the milestone closed and its pull request opened

## Work order (P3)

**Goal.** Batch 2 of T7, from `docs/briefs/T7-batch-2-slice.md` (SHA-256 `d1a14f42…f17f`,
checked before anything else, committed unedited). The orchestrating session wrote it from the
owner's T7 entry rulings of 2026-12-10, all ten at A. The batch adds the C++ for one expiry's
smile as a raw SVI slice: its value and first two derivatives, the butterfly test, and the bound
on the wings. It adds the tests that prove T7's exit and section G's two lines in `golden/`. A
review by an agent that did not write the change follows. The batch then closes T7's evidence
pack and opens the pull request `T7: the slice`, which is not merged.

**Unchanged.** Every existing behaviour and number, `wasm/`, `ARCHITECTURE.md`, `README.md`,
`CONSTITUTION.md`, `ROADMAP.md`, every golden file's bytes, and the version (1.1.0).

**Read first (P1):** `CONSTITUTION.md` (I4, I6, I19, I20, P2 to P7 as amended by A14);
`ROADMAP.md`, T7; `ARCHITECTURE.md` §4 and §6; `T3a-design-rulings.md`, "Standing rules";
batch 1's log; `golden/SVI-SCHEMA.md`; `black_scholes.hpp`, `implied_vol.hpp`,
`root_finding.hpp`, `detail/scales.hpp`; `black_scholes.cpp`'s `require_valid`;
`test_limits.cpp`, `test_associations.cpp`, `json_file.hpp`, `tests/CMakeLists.txt`.

**Steps.**

1. `m/T7` at `95a6f3c`, as the brief requires. The baseline is the whole native suite on g++ 15.2
   and clang 22.1: 18/18, 127 cases, 4,203,657 assertions on each.
2. Sections A to D: `svi.hpp`, `svi.cpp`, and the checks the forward shares with the closed
   form.
3. Section E: `tests/test_svi.cpp`, with three suites.
4. Section F: the build on both compilers and the WebAssembly artifact against `main`'s.
5. Section G: two lines in `golden/`.
6. Section H: the review, and its findings closed.
7. The evidence pack, the push, CI, and the pull request.

## Done

- **The library** (`d8f54fc`):
  - The new files are `svi.hpp` and `svi.cpp`, with section A's eight names and the types they
    need.
  - The total variance is evaluated in section C.1's rearranged form. `x` and `sigma` are scaled
    by `max(|x|, sigma)` before `h` is formed, so `h` survives any `x` a double can hold.
  - `g` is formed from finite `w`, `w′` and `w″`, and is returned only if it is finite.
  - The scan's stretch ends come from the library's `brent`.
  - The forward and the closed form now share each market field's check and message through
    `detail/checks.hpp`, in the closed form's order. The closed form's behaviour, messages and
    numbers are unchanged; every existing test passes unchanged.
  - The least total variance is formed once, in `detail/scales.hpp`, in the brief's association
    `a + (b sigma) sqrt(1 − rho²)`.
- **The tests** (`039430e`, closed by `2abd086`): `tests/test_svi.cpp`, in three suites:
  - `svi`, 8 cases;
  - `svi-butterfly`, 11 cases;
  - `svi-limits`, 7 cases.

  They read the 19 slices, the 41 strikes and the 507 rows from `golden/svi_slice.json`, and the
  market and forwards from `heston_quotes_quantlib_2026-12-10.json`. Both paths are compiled in
  and can be overridden from the environment. Every section E tolerance holds on both compilers
  with the same worst cases (`tests.txt` §3), and every known answer of the scan holds, the worst
  at 9.4e-16.
- **Section G** (`0ea71f7`): `golden/README.md` and `SVI-SCHEMA.md` name
  `tests/test_svi.cpp`, and `least-variance-1e-8` joins the slices that fail. The generator's
  comment was not changed, so nothing was regenerated, and no golden file's bytes changed.
- **The review** (`review.md`): 5 findings of repeated code, 8 of claims not tested and 3 on
  the library's correctness. All are closed in `2abd086` except four. R5 (optional), G6 and
  the `days_per_year` item of R4 were left with their reasons. Of the review's mutants, every
  one that had survived is now caught. The added Brent-convergence check survives its mutant,
  as expected.
- **The existing suites' output** (`9d1d436`). Every line the existing suites print was compared
  before and after, on both compilers. One line differed: test_tridiagonal's message printed a
  number to 17 digits rather than 3. A `setprecision` inside one of the new MESSAGEs had stayed
  set on doctest's shared stream. That message is now formatted in its own stream, and every line
  is identical again (`tests.txt` §2).
- **The build.** Warnings are errors on both compilers and none of ours appeared. The
  WebAssembly artifact is byte-identical to `main`'s: 214,865 bytes (69,556 gzipped), and the
  smoke test passes 24/24 (`build.txt`).

## Decisions (with why)

- **Section C.1: the brief's rearrangement, checked and used.** The identity
  `(h + rho x)² − s² = (rho h + x)²` was checked by expansion. The denominator `h + rho x + s` is
  above zero because `h ≥ |x|` and `s > 0`. The regression slice is accepted (its least variance
  is 5.6e-17) and is a test. Its `w` is at least that least variance, and its `vol`, `g` and scan
  are finite. Against QuantLib the worst difference over 507 rows is 2.2e-16.
- **The least variance's association.** I use `a + (b sigma) sqrt(1 − rho²)`, as the brief
  states. The alternative `(1 − rho)(1 + rho)` under the root makes the regression slice's least
  variance 0, and the slice would be refused. Its true value is 3.4e-17.
- **Section C.2: which extremes are survived, and which are refused.**
  - Survived: `x²` and `sigma²` (by scaling); `b |x|` (it saturates to +inf, which compares
    correctly); `K/F` (where the ratio overflows or leaves the normal range, `k` is
    `ln K − ln F`, so any two finite positive doubles have a finite `k`).
  - Refused, each naming what could not be held:
    - a `k` that is not finite;
    - `k − m` that overflows;
    - `h` that overflows;
    - a least variance that overflows;
    - a carry `(r − q)T` that a double cannot hold;
    - a forward that overflows, or that underflows to zero from a positive spot.

  The `k − m` and `h` refusals need `|k|`, `|m|` or `sigma` within a factor of three of the
  largest double. The domain was not narrowed at ordinary values.
- **Section C.3: `butterfly` returns a number or refuses.** `g` is formed only from a finite `w`,
  `w′` and `w″`, and a `g` that is not finite is refused. `butterfly_test` evaluates through
  `butterfly`, so a scan refuses rather than reach a verdict through a value it could not
  compare. The sweep holds this over 24,901 accepted slices: no NaN, and no `w` at or below zero.
- **`vol` is `sqrt(w) / sqrt(T)`, not section A's `sqrt(w / T)`.** It is the same number to a
  rounding. `w / T` can overflow, or underflow to zero, for a volatility a double holds; this
  form cannot.
- **`forward` of a zero spot is zero.** The closed form accepts a zero spot. The forward of a
  zero spot is exactly zero and is not an underflow, so it is not refused.
- **The forward from logarithms** (the review's C2). Where `e^{(r−q)T}` is not a normal double,
  the forward is `e^{ln S + (r−q)T}`. A forward that a double holds is then formed even where the
  growth factor overflows or is subnormal. Every market with a normal growth factor gets the same
  product as before.
- **A root search that runs out is refused with `std::runtime_error`** (the review's C3), not
  `invalid_argument`. The input is valid, and the failure would be the method's. Brent has no
  proven bound as small as 4,000 steps, so a search that runs out is not reported as a root.
- **Names beyond section A's table.** The brief left these to me:
  - `TotalVariance`, `Butterfly`, `ButterflyTestSettings`, `ButterflyVerdict`,
    `NegativeStretch` and `ButterflyTestReport`;
  - `wing_slope_bound` (2.0);
  - `require_valid(const ButterflyTestSettings&)`;
  - in `detail`, the market field checks and `svi_rotation` with `svi_least_total_variance`.

  No section A name collided, and none was changed.
- **The market file's rows in `golden/` name `tests/test_svi.cpp` too.** That goes one line
  beyond section G. The tests read the market and its forwards from it, and the rows said only
  T8 would.
- **The integral of the density** (the review's G4) uses the trapezoid rule on [−50, 50]. The
  step is a hundredth of `min(sqrt(least w), sigma)`, applied to the 13 slices whose scan finds
  nothing. The tolerance is 1e-9 and the worst difference 1.3e-13. The brief's Python integrated
  six slices to twelve digits.
- **The regression test's equation 3.1 is rounded one operation to a statement.** Clang folds the
  written-out expression at compile time, now that the slice is a named constant, and fuses its
  multiply and add. That gives 5.1e-17 rather than the premise's exact zero. The library is not
  affected: it does not evaluate equation 3.1 as written.

## Not done

- `days_per_year` is not shared with `test_american.cpp` (R4). That would edit an existing suite for
  a convention constant.
- G6's loose straddles were left loose (`review.md`).
- The claim that "`vol` is +inf only where the volatility itself is too large" is true by
  reading and is not tested at the limit.
- R5 is optional and was not done.
- No tag, and the pull request is not merged: both are the owner's.

## Exact next step

The owner reviews and merges the pull request `T7: the slice` (P5). T8, the fit and the
surface, starts from `main` after the merge.
