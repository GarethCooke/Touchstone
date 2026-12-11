# T7 — The slice · evidence pack

T7 is `ROADMAP.md`'s "The slice". It ran in two batches on `m/T7`, from `46183c7` on `main`:

- **Batch 1** ([log](batch-1/log.md)) committed the generated Heston market and the slice's
  reference file from QuantLib's `SviSmileSection`, each with its generator, verifier and
  schema, and CI's checks of both.
- **Batch 2** ([log](batch-2/log.md)) wrote the slice in C++ (`include/touchstone/svi.hpp`,
  `src/svi.cpp`) and its tests (`tests/test_svi.cpp`). It was reviewed, and it closes the
  milestone.

Both batches worked from briefs written from the owner's T7 entry rulings of 2026-12-10:
`docs/briefs/T7-batch-1-golden.md` and `docs/briefs/T7-batch-2-slice.md`.

## Exit checklist

| ROADMAP T7 exit criterion | State | Where the proof is |
|---|---|---|
| Slice volatilities match the golden file within a stated tolerance | **Pass.** All 507 rows of `golden/svi_slice.json`, at the file's own 1e-12 in both blocks: worst 2.2e-16, on g++ 15.2 and clang 22.1 here and on CI's Linux compilers | `tests.txt` §3, row 1; test "every volatility in the slice file, to the file's tolerance" |
| The derivatives match finite differences of the value within a stated tolerance | **Pass.** All 19 slices at 502 `k` each. Slope against a central difference, step `sigma / 10,000`: worst 3.6e-9, tolerance 1e-7. Curvature against a second difference, step `sigma / 1,000`: worst 6.5e-6, tolerance 1e-4 | `tests.txt` §3, rows 2 and 3 |
| The butterfly test gives the same verdict from the parametrisation and from butterflies of closed-form prices, on slices that pass and on slices built to fail (I20) | **Pass.** All 19 slices, 41 strikes each. The density `p/K` against `e^{rT}` times the second difference of closed-form calls: worst 6.3e-5 of the slice's peak, tolerance 1e-4. The sign of `g` against the sign of each butterfly: 0 of 643 strikes differ, 64 of them with `g < 0`, across the 13 slices that pass and the six that fail (`vogt`, `fails-near-the-money`, `least-variance-1e-8` and the three `wing-slope` slices) | `tests.txt` §3, rows 4 and 5 |
| The generator reproduces the committed fixture (I6) | **Pass.** Batch 1: each generator run twice gives the same SHA-256, and on CI's Linux bytes the brief's three digests match exactly. CI's `golden` job regenerates both files on every push and fails if a byte differs; it passed on every commit of batch 2 | [batch-1/log.md](batch-1/log.md) "Done", F; CI's `golden` job, `build.txt` §4 |

Also held, beyond the four:

- **Nothing existing changed.** On both compilers, the 127 existing cases and their 4,203,657
  assertions pass unchanged, and every line they print is identical before and after
  (`tests.txt` §1, §2).
- **The scan's known answers** hold to 1e-9, worst 9.4e-16 (§3).
- **The density integrates to one** on the 13 slices whose scan finds nothing, worst 1.3e-13 (§3).
- **No accepted input gives a NaN or a total variance at or below zero** anywhere in the swept
  domain: 24,901 slices accepted and 13,075 refused (§3).
- **The WebAssembly artifact is byte-identical to `main`'s**, 214,865 bytes (`build.txt` §3).
- **A review by an agent that did not write the change** found 16 things. Each is closed or
  answered with its reason (`review.md`).

## What changed, and why

- **`svi.hpp`, `svi.cpp`.**
  - `SviSlice`, Gatheral and Jacquier's raw parameters and an expiry.
  - `total_variance`, giving `w`, `w′` and `w″` against `k = ln(K/F)` from one evaluation.
  - `vol` and `butterfly` (`g` and the density).
  - `butterfly_test`, a scan with a bounded claim, reporting the least `g`, each negative
    stretch, both wing slopes and a verdict. The wing bound is Lee's 2; QuantLib's 4 is not
    used.
  - `forward`, `log_strike_over_forward`, and the `require_valid` of a slice and of the scan's
    settings.
- **No NaN and no `w ≤ 0` from an accepted input** (section C of the brief):
  - The total variance is evaluated in an exact rearrangement that cannot fall below the least
    variance. Equation 3.1 as written rounds to zero on an accepted slice, which is now a
    regression test.
  - `h` is formed by scaling, so `x²` never overflows.
  - `g` is formed only from finite inputs and is returned only if finite.
  - Refusals were added only where a double cannot hold what is needed, and each names it
    (batch 2's log, "Decisions").
- **`detail/checks.hpp`, `detail/scales.hpp`.** The forward shares the closed form's market
  checks and their messages, and the least variance is formed once. The closed form's
  behaviour, order and messages are unchanged.
- **`black_scholes.hpp`.** One sentence: `forward_log_moneyness` is `ln(F/K)`, the opposite
  sign of `log_strike_over_forward`.
- **`tests/test_svi.cpp`.** Three suites and 26 cases, reading every slice, strike and row
  from the golden files rather than retyping them.
- **`golden/README.md`, `SVI-SCHEMA.md`.** These name the test file, and add
  `least-variance-1e-8` among the slices that fail. No golden file's bytes changed.

`wasm/`, `ARCHITECTURE.md`, `README.md`, `CONSTITUTION.md` and `ROADMAP.md` are unchanged, and
the version stays 1.1.0.

## Found and not fixed

- The claim "`vol` is +inf only where the volatility itself is too large" is true by reading
  `sqrt(w) / sqrt(T)`, but no test reaches that limit.
- The `h` and `g` overflow refusals are straddled by orders of magnitude, not at a last value
  and a first (the review's G6). Their boundary is where an expression first rounds to +inf,
  which is not a constant.
- `days_per_year` (365) is written in `test_svi.cpp` and in `test_american.cpp` (the review's R4).
  Sharing it would edit an existing suite.
- Refusal messages carry two prefixes: `touchstone:` for the checks shared with the closed form,
  kept as they were, and `svi:` for the slice's own (the review's R5).
- The check that a Brent search converged cannot be reached by any test: no bracket found
  exhausts it (`review.md`, mutant 7).

## Links

- Batch logs: [batch 1](batch-1/log.md), [batch 2](batch-2/log.md)
- [review.md](review.md), [build.txt](build.txt), [tests.txt](tests.txt), [diff.txt](diff.txt)
- Briefs: [`T7-batch-1-golden.md`](../../briefs/T7-batch-1-golden.md),
  [`T7-batch-2-slice.md`](../../briefs/T7-batch-2-slice.md)
- Reference files: [`golden/svi_slice.json`](../../../golden/svi_slice.json),
  [`golden/heston_quotes_quantlib_2026-12-10.json`](../../../golden/heston_quotes_quantlib_2026-12-10.json),
  [`golden/SVI-SCHEMA.md`](../../../golden/SVI-SCHEMA.md)
- The code: [`svi.hpp`](../../../include/touchstone/svi.hpp), [`svi.cpp`](../../../src/svi.cpp),
  [`test_svi.cpp`](../../../tests/test_svi.cpp)
