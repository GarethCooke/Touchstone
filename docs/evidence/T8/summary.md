# T8 — The fit and the surface · evidence pack

T8 is `ROADMAP.md`'s "The fit and the surface". It ran in two batches on `m/T8`, from `af1b934`
on `main`:

- **Batch 1** ([log](batch-1/log.md)) committed QuantLib's own SVI fit of the generated market as
  a reference file, with its generator and verifier; wrote Nelder and Mead's simplex
  (`minimise.hpp`) and the fit of one expiry's quotes to a slice (`svi_fit.hpp`, `svi_fit.cpp`);
  and was reviewed ([review](batch-1/review.md)).
- **Batch 2** ([log](batch-2/log.md)) joined slices into a surface, wrote the calendar test and
  the price from a surface (`svi_surface.hpp`, `svi_surface.cpp`, `detail/svi_scan.hpp`), brought
  `ARCHITECTURE.md` and `README.md` up to the slice, the fit and the surface, was reviewed
  ([review](review.md)), and closes the milestone.

Both batches worked from briefs written from the owner's T8 entry rulings of 2026-12-11:
`docs/briefs/T8-batch-1-fit.md` and `docs/briefs/T8-batch-2-surface.md`.

## Exit checklist

| ROADMAP T8 exit criterion | State | Where the proof is |
|---|---|---|
| Given quotes that are exactly an SVI slice, the fit returns its parameters within a stated tolerance | **Pass.** Each of the four `skew-*` slices sampled at the market's strikes, and at the 41 wide strikes: every one of the five numbers within 1e-9, scaled; worst 3.52e-12 (skew-730d, `rho`), and 4.37e-13 at the wide strikes. The same on g++ 15.2 and clang 22.1 | `tests.txt` §3, row 1; tests "an exact slice sampled at the market's strikes is recovered", "exact slices at the 41 wide strikes are recovered" |
| On the generated market the fitted volatilities are within a stated tolerance of the quotes and of QuantLib's own SVI fit | **Pass.** Against the quotes, 0.001: worst 0.00082109 (91 days). Against QuantLib's fit in `golden/svi_fit.json`, 1e-4: worst 2.21858e-6 (91 days) | `tests.txt` §3, rows 2 and 3 |
| The calendar test gives the same verdict from the surface and from closed-form prices (I20) | **Pass.** At every scanned `k` of all 11 neighbouring pairs of seven surfaces — two that pass, five built to fail or to sit on the edge — the sign of the gap in total variance is the sign of the calendar spread of closed-form out-of-the-money prices: 0 of 20,010 points differ. 2,001 points are left out, all on the surface whose two slices are the same five numbers, where the gap is exactly zero. "The slices cross" is reached exactly where a compared spread is below zero | `tests.txt` §3, row 4; test "the sign of each gap against the sign of a calendar spread of closed-form prices" |
| A vanilla priced from the surface at a quoted strike and expiry reprices the quote within a stated tolerance | **Pass.** All 81 of the generated market's quotes, priced as their own type from the four fitted slices, within 0.02 of the market file's price: worst 0.0123695, 0.0134892, 0.0082856 and 0.000907412 by expiry, at strikes 105, 105, 105 and 110 | `tests.txt` §3, row 5; test "each of the market's quotes, repriced from its fitted surface" |
| Every v1 test passes unchanged | **Pass.** On both compilers, the 183 cases and 4,206,998 assertions that passed at `307d417` pass, and every line they print is identical, line numbers included. In the existing tests, `test_svi.cpp`'s opening comment and includes changed, keeping its line count; the settings type is read under its new name; and T7's two derivative cases reach their checks through the shared functions the surface's tests use, each line edited in place | `tests.txt` §1, §2 |

Also held, beyond the five:

- **At a slice's expiry the surface returns the slice's own numbers**: all of them, at 23 slices of
  nine surfaces, against 1e-14, and identical (row 6, `tests.txt` §3).
- **The join's known answers** hold to 1e-12, worst 5.55e-17; **the calendar scan's** to 1e-9,
  worst 5.15e-13; **the reference surface's butterfly scan** between expiries to 1e-9, worst
  3.23e-13 (`tests.txt` §3).
- **No accepted input gives a NaN or a total variance at or below zero**: 2,535 surfaces
  accepted and 3,549 refused, 145,188 points, 7,140 butterfly scans and 1,500 calendar scans
  (`tests.txt` §3).
- **The WebAssembly artifact is byte-identical to main's**, 214,865 bytes, and its smoke test
  passes (`build.txt` §3).
- **CI** passed all six jobs on `feb3b16`, the last commit with code in it (run 48811145108,
  `build.txt` §4).
- **Reviews** by agents that did not write the change: batch 1's
  ([review](batch-1/review.md)) and batch 2's ([review](review.md)). Each finding is closed or
  answered with its reason.

## What changed, and why

**Batch 1, the fit** ([log](batch-1/log.md)):

- **`golden/svi_fit.json`**, QuantLib's `SviInterpolatedSmileSection` fit of each expiry of the
  generated market, vega weighting off. It comes with its generator, an independent verifier
  that imports no QuantLib, its schema in `golden/SVI-SCHEMA.md`, and CI steps that regenerate
  it on Linux and require the committed bytes.
- **`minimise.hpp`**: `nelder_mead`, Nelder and Mead's simplex in the Lagarias form, with
  `require_valid(SimplexSearch)`.
- **`svi_fit.hpp`, `svi_fit.cpp`**: `fit_svi_slice`. The inner problem, for each `(m, sigma)`,
  is a least-squares problem in three unknowns inside straight-line limits, solved exactly. The
  outer search is over `(m, ln sigma)` by `nelder_mead`, from twelve fixed starts. It minimises
  the squared error in volatility, every quote counted equally, through a first-order weight.
  The report names the limits the slice sits on.
- **The wing slopes** are formed once, in `scales.hpp`, for the fit and the test alike.
- **ROADMAP's T8 sentence:** the surface answers from its first expiry to its last.

**Batch 2, the surface** ([log](batch-2/log.md)):

- **`svi_surface.hpp`, `svi_surface.cpp`.**
  - `SviSurface` and its `require_valid`.
  - `total_variance`, `vol`, `butterfly` and `butterfly_test` at any `k` and any expiry from
    the first slice's to the last's: the slice itself at a slice's expiry, and a straight line
    in total variance at the same `k` between two.
  - `calendar_test`, over each neighbouring pair.
  - `price(option, market, surface)` for a European vanilla.
- **`detail/svi_scan.hpp`.** One scan serves the slice's butterfly test, the surface's and the
  calendar test, with one settings type, `ScanSettings`, which replaces
  `ButterflyTestSettings`.
- **No NaN from an accepted surface.** A join that would be one is refused, as is a join that
  underflows to a total variance of zero.
- **`ARCHITECTURE.md` and `README.md`** brought up to the slice, the fit and the surface, with
  every claim added or changed mapped in [claims.md](claims.md).
- **`verify_svi_fit.py`** reports a `slices` row at no market expiry as a named failure, not a
  `KeyError`.

`wasm/`, `CONSTITUTION.md` and every golden file's bytes are unchanged by batch 2, and the
version stays 1.1.0. The binding and the release are T9's.

## Found and not fixed

From batch 1 ([review](batch-1/review.md)):

- **`defaults_relied_on.day_count`** in `svi_fit.json` repeats the `oracle` block's. They
  record different things, and only Linux can write the file's bytes (finding 5).
- **The rank tolerance's value against zero** is justified in its comment, not by a test: no
  case was found that tells 0 from `64 ε` (finding 13).
- **The fit's last checks can't be reached** while the rest is right: its wing check and
  `require_valid(slice)` at the end.
- **`std::sort` for `std::stable_sort`** in the simplex is an equivalent mutant on ranges this
  short (finding 18).

From batch 2 ([review](review.md)):

- **Two repeats of T7's test code:** the sweep's soundness checks, and `check_scan`'s stretch
  loop. Sharing them would edit T7's tests, which must pass unchanged (finding 9).
- **The root search's budget** in either scan is held by no test. No bracket found exhausts
  it, as at T7 (finding 14).
- **The scan's last point** formed as a sum rather than as `upper` is an equivalent mutant on
  every range tested.

## Links

- Batch logs: [batch 1](batch-1/log.md), [batch 2](batch-2/log.md)
- Reviews: [batch 1](batch-1/review.md), [batch 2](review.md)
- [claims.md](claims.md), [build.txt](build.txt), [tests.txt](tests.txt), [diff.txt](diff.txt),
  [batch 1's outputs](batch-1/outputs.txt)
- Briefs: [`T8-batch-1-fit.md`](../../briefs/T8-batch-1-fit.md),
  [`T8-batch-2-surface.md`](../../briefs/T8-batch-2-surface.md)
- Reference file: [`golden/svi_fit.json`](../../../golden/svi_fit.json), with
  [`golden/SVI-SCHEMA.md`](../../../golden/SVI-SCHEMA.md)
- The code: [`svi_surface.hpp`](../../../include/touchstone/svi_surface.hpp),
  [`svi_surface.cpp`](../../../src/svi_surface.cpp),
  [`svi_scan.hpp`](../../../include/touchstone/detail/svi_scan.hpp),
  [`svi_fit.hpp`](../../../include/touchstone/svi_fit.hpp),
  [`minimise.hpp`](../../../include/touchstone/minimise.hpp),
  [`test_svi.cpp`](../../../tests/test_svi.cpp)
