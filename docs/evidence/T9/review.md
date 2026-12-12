# T9 review: the binding, its smoke test and the record

**Reviewer:** an agent that did not write the change.
**Reviewed:** commits `11ae702..695072c` (`m/T9`): `git diff 11ae702 695072c -- wasm tests golden`, with `docs/briefs/T9-binding.md` sections A–D, I and "Standing rules".
**Build:** the reviewer's own, inside the review worktree. The worktree opened at `11ae702`, so `695072c` was checked out detached for the review and the worktree was put back on its own branch afterwards.
- WebAssembly: `emcmake cmake -G Ninja -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DTOUCHSTONE_WASM_EXCEPTIONS=ON`, then `cmake --build build-wasm`, relinked after each edit.
- Native: g++, `-DCMAKE_BUILD_TYPE=RelWithDebInfo`, target `touchstone_tests`.

**Baseline, unmutated:** `node --test wasm/smoke.test.mjs` passed: `ℹ tests 34 / ℹ pass 34 / ℹ fail 0`. Its lines for the surface:

```
# svi cases: 451 rows in 11 calls, worst scaled error 2.220446049250313e-16 (tolerance 1e-12)
# svi edge_cases: 56 rows in 8 calls, worst scaled error 1.6653345369377348e-16 (tolerance 1e-12)
# sviFit: 81 quotes; against the record (g++ 13.3.0, Linux) worst 7.445144500906054e-11 and 4.595632208115319e-11 at 9 points between expiries, against 1e-8; against the quotes 0.0008210900339208904 (0.001); against QuantLib's fit 0.00000221859425350579 (0.0001); the five numbers, scaled, reported and not held: worst 1.3977191848368875e-8
# priceFromSurface: 81 quotes, worst difference in price 0.013489216484505295 against 0.02
# sviButterflyTest and sviSurfaceButterflyTest: 22 scans against the known answers, worst 3.229083667122268e-13 against 1e-9
# sviCalendarTest: 7 surfaces, 11 pairs against the known answers, worst 5.153932836066133e-13 against 1e-9
# the join: 9 points, four numbers each, worst scaled error 5.551115123125783e-17 against 1e-12
```

## Mutations

Each mutation was applied alone and reverted before the next. Every row is a run of the whole smoke-test file.

| # | Edit | Result | Caught by |
|---|---|---|---|
| a | `wasm/binding.cpp`, `Fields<SmileColumns>`: `Field{"slope", &SmileColumns::curvature}`, `Field{"curvature", &SmileColumns::slope}` | **killed** (33/34) | the join's known answers, through sviSurface |
| a′ (extra) | same table: `Field{"g", &SmileColumns::density}`, `Field{"density", &SmileColumns::g}` | **survived** (34/34) | nothing (finding 2) |
| b | `Fields<SviSlice>`: `Field{"rho", &SviSlice::sigma}`, `Field{"sigma", &SviSlice::rho}` | **killed** (26/34) | eight tests: every volatility in the slice file; the butterfly test's known answers; the calendar test's known answers; the join's known answers; at a slice's expiry the surface is the slice; settings in part; the surface's refusals; a slice of a larger array. The fit-against-the-record test passed (finding 4). |
| c | `butterfly_verdicts`: `"negativeDensity"` → `"negative_density"` | **killed** (33/34) | the butterfly test's known answers |
| c′ | `calendar_verdicts`: the names `"laterWingFlatter"` and `"slicesCross"` swapped | **killed** (33/34) | the calendar test's known answers |
| d | `svi_fit`: settings read and discarded, `fit_svi_slice(quotes, expiry, SviFitSettings{})` passed | **killed** (30/34) | settings in part; a result the library will not return is a plain Error; the surface's refusals (the `maxAbsRho: 2` case); the hundred thousand refusals (that case took 269 s, against about 30 s, because the cut-short fits now run in full) |
| d′ | `svi_butterfly_test`: settings read and discarded, `butterfly_test(slice_of(slice_object))` called | **killed** (32/34) | settings in part; the surface's refusals (`{ points: 1 }`) |
| e | `svi_surface`: `total_variance(surface, expiry, k)` in place of `(surface, k, expiry)` | **killed** (31/34) | the fit against the record (`RangeError: svi surface: expiry_years -0.29999999999999999 is outside the surface…`); the join's known answers; at a slice's expiry the surface is the slice |
| f | `golden/svi_fit_touchstone.json`: `tolerances.fitted_vol` `1e-08` → `1e-05`, and the first row of `fits` (91d, K=70) `vol` `0.2722872368410009` → `0.2722873368410009` | smoke test **survived** (34/34); native case **survived**; Python **killed** | Python only, and only by re-deriving the moved volatility (finding 1) |
| x1 (extra) | `Fields<ButterflyTestReport>`: the members of `leftWingSlope` and `rightWingSlope` swapped | **survived** (34/34) | nothing (finding 3) |
| x2 (extra) | `Fields<SviFitReport>`: the members of `maxError` and `rmsError` swapped | **survived** (34/34) | nothing (finding 3) |

What each check printed under mutation f:

- Smoke test: `# sviFit: … against the record (g++ 13.3.0, Linux) worst 1.0002237943451675e-7 … against 0.00001`, and it passed.
- Native, `touchstone_tests.exe --test-case="this build's fit of the market against the record*"`:
  ```
  MESSAGE: fitted vol against the record at the market's quotes: worst 1e-07 against 1e-05 at [91d] K=70
  [doctest] test cases:   1 |   1 passed | 0 failed | 206 skipped
  [doctest] Status: SUCCESS!
  ```
- Python, `PYTHONIOENCODING=utf-8 uv run --frozen golden/verify_svi_fit_touchstone.py` (exit 1):
  ```
  FAIL — 3 problem(s):
    vol deviates by 1.000e-07 at K=70 T=91d
    max_error deviates by 1.000e-07 at 91d
    rms_error deviates by 1.599e-08 at 91d
  ```

## Findings

### 1. Defect: no check holds the record's tolerance; every consumer takes it from the file it is checking

- **Native:** `tests/test_svi.cpp:3859` defines `constexpr double record_tolerance = 1e-8;`. That constant is used only to *write* the record (`:3991`). The native case reads its tolerance from the record itself: `:4016`, `record.at("tolerances").at("fitted_vol")`.
- **Smoke test:** reads the same field, `wasm/smoke.test.mjs:463`.
- **Python:** `golden/verify_svi_fit_touchstone.py` never reads the record's `tolerances`. The only `fitted_vol` it reads is `svi_fit.json`'s, at `:68`.

So nothing compares the committed `fitted_vol` with `record_tolerance`, or with the 1e-8 the brief rules. Mutation f shows the consequence:
- Loosening it a thousandfold passed both the native case and the smoke test, with a volatility 1e-7 off the record.
- Python caught the moved volatility only because its 1e-13 re-derivation from the recorded slice disagreed. It did not catch the loosened tolerance.
- **A loosened `fitted_vol` with no other edit is caught by nothing.** No run was made of that edit alone; this is read from the code above.

The same holds for the record's `quoted_vol` and `repriced`:
- They copy `quoted_vol_tolerance` and `repriced_tolerance` (`tests/test_svi.cpp:1496–1497`).
- The smoke test reads them from the record (`wasm/smoke.test.mjs:463`, `:509`).
- Nothing checks that they still equal the native constants.

Each of the three figures is written twice: as a C++ constant and as committed JSON. Nothing ties the two together.

**Possible fix:** the native case asserts that `record.at("tolerances")` equals `{record_tolerance, quoted_vol_tolerance, repriced_tolerance}`, then uses the constants. The smoke test then follows a file that a native test holds.

### 2. Defect: the `g` and `density` arrays are held by no test

Brief section A defines `sviSlice` and `sviSurface` as returning six arrays. In the smoke test:
- `vol` is held by the slice file and the fit.
- `totalVariance`, `slope` and `curvature` are held by the join's known answers (`wasm/smoke.test.mjs`, "the join's known answers").
- `g` and `density` are never read. `grep` finds no `.g` and no `density` in the surface tests; the only `density` is the N(x) test at `:285`.

Mutation a′ (swap `g` and `density`, `wasm/binding.cpp:724–725`) survived. The `sviSurface`-equals-`sviSlice` check cannot catch it, because both exports go through the same `smile_columns` (`wasm/binding.cpp:1270–1283`) and `Fields<SmileColumns>`.

**Possible fix:** a native known answer for `g` and the density, at a few `k` of a named slice, read by both suites.

### 3. Defect (coverage, lower): several report fields cross the boundary with nothing to hold them

Mutation x1 (swap `leftWingSlope` and `rightWingSlope`) and mutation x2 (swap `maxError` and `rmsError`) both survived. The smoke test compares none of these:

- `ButterflyTestReport`: `leftWingSlope`, `rightWingSlope`, `leftWingTooSteep`, `rightWingTooSteep`. Only the verdict, `leastG`, `leastGAt` and the stretches are held.
- `CalendarPair`: the four `…WingSlope` fields. Only the two `…Flatter` booleans are held.
- `SviFitReport`: `maxError`, `rmsError`, `objective` and `onLimit`. Only `starts`, `evaluations` and `onLimit.rho` are touched, the last in the `maxAbsRho: 0.5` case. The record carries `max_error`, `rms_error` and `on_limit` for every expiry, and the smoke test does not compare them.

`deepEqual` between two outputs of the module (`wasm/smoke.test.mjs`, "settings in part"; the round trips in the refusal cases) cannot catch a table swap, because both sides go through the same table.

### 4. Note: with `rho` and `sigma` swapped, the fit-against-the-record test passes

`Fields<SviSlice>` is read in both directions. The fit's slice is written out with the swap and read back in with the swap, so `sviSlice(found.slice, ks)` gives the right volatilities. The test's check of the five numbers against the record (`wasm/smoke.test.mjs:486`) is "reported and not held", as the brief designs it. Under mutation b the fit test passed and eight other tests caught the swap, so this is not a gap in the file. It does mean the fit test alone cannot see a mislabelled slice field.

### 5. Note: two new refusal checks match any message

`wasm/smoke.test.mjs:649` (`sviFit` with `maxAbsRho: 2`) and `:651` (`forward` with `rate: Infinity`) pass `''` as the words, so they hold the kind (`RangeError`) but not the library's reason. Existing checks at `:724–743` do the same.

### 6. Note: translation only, as far as read

- No arithmetic or default of the binding's own was found in the new exports (`wasm/binding.cpp:1221–1370`).
- `svi_fit` pairs `ks[i]` and `vols[i]` into `SviQuote`, whose fields are `k` then `vol` (`svi_fit.hpp:44–47`).
- `log_strikes_over_forward` calls the library at each strike.
- `defaults()` writes `SviFitSettings{}` and `ScanSettings{}` (`:1383–1384`).
- The binding refuses one thing of its own: `ks` and `vols` of unequal length, as `std::invalid_argument` (`:1314`). Brief section A asks for that.
- `require_valid(slice)` and `require_valid(surface)` (`:1292`, `:1334`) are the library's functions, called before the loop so that an empty `ks` still validates.
- Every field in the new `Fields<>` tables was checked against the header structs: all present, all under their C++ names in camelCase.

### 7. Note: comments

`git diff 11ae702 695072c -- wasm tests golden`, searched for milestone, brief, tollgate, ruling and date words, found none in an added comment. The matches were:
- a row of `golden/SVI-SCHEMA.md`'s existing table of milestones and the files they added, "T9 — bound and released";
- the market file's name, which carries a date.

Neither is a comment. The new comment in `.github/workflows/ci.yml` gives reasons, not history.

### 8. Note: repeated code

No second copy of the binding's tables or name lists was found. The known answers moved to `golden/svi-known-answers.json`, which both `tests/test_svi.cpp` (`known_answers()`, `:335`) and the smoke test read.

The smoke test takes the defaults it checks by parsing the headers (`headerDefaults` and `headerValue`), not by writing the numbers again. If a field is added in a form the regex does not match, `deepEqual` fails, so the check fails safe.

The one repetition found is finding 1's tolerances.

**Cleanup, as the reviewer reported it:** `git status --short` printed nothing; `build-wasm` and `build-gcc` were removed (`Test-Path` False for both); the worktree is back on branch `worktree-agent-a4136c7663b115b17` at `11ae702`.

---

## Closure

Closed by the author in one commit after `695072c`, which changes only `tests/test_svi.cpp`, `wasm/smoke.test.mjs`, `golden/svi-known-answers.json` (new at T9, so no committed golden file's bytes change) and `golden/README.md`'s row for that file. No library line changes, and no line the native suite printed before changes: each new figure is a line of its own.

| Finding | Closed by | Shown by |
|---|---|---|
| 1. The record's tolerances held by nothing | The native case checks that the record's `fitted_vol`, `quoted_vol` and `repriced` equal `record_tolerance`, `quoted_vol_tolerance` and `repriced_tolerance`, and holds the fit to the constant, not to the file. The smoke test still reads the record's figures, which a native test now holds. It also compares each expiry's `max_error` and `rms_error` with the record's, to `fitted_vol`, and `on_limit` exactly; the native case does the same. | Mutation f again, and its first edit alone (below) |
| 2. `g` and `density` held by nothing | Each of the join's nine points in the known-answers file gains `g` and `density`, formed at fifty digits, by Python's `decimal`, from that point's recorded total variance, slope and curvature with Gatheral and Jacquier's 2.1 and `g exp(-d_-^2/2) / sqrt(2 pi w)`. The native join case and the smoke test's both hold them to the join's 1e-12: native worst 6.54e-16, module worst 6.54e-16. | Mutation a′ again: killed |
| 3. Report fields held by nothing | Each butterfly scan of a slice in the known-answers file gains `left_wing_slope`, `right_wing_slope` (`b (1 - rho)`, `b (1 + rho)` of the slice file's numbers) and the two too-steep flags; both suites hold them, the slopes to 1e-9 (worst 0 in both) and the flags exactly. In the smoke test each calendar pair's four wing slopes must equal `sviButterflyTest`'s of the slice either side, which the known answers hold. `maxError`, `rmsError` and `onLimit` are held to the record as under finding 1. | Mutations x1, x2 and x3: killed |
| 4. Note | No change: eight other tests catch the swap, as the reviewer found. | — |
| 5. Note | No change. The two checks hold the kind of error. The library's words for those settings are held by the native suite's refusal tests, and other refusal cases in the smoke test, the fit's two from the known-answers file among them, match the library's words through the module. | — |
| 6–8. Notes | No change needed. | — |

`objective` is still compared by nothing in the smoke test. The record does not carry it, and adding it would change the record's bytes, which are CI's; it is a sum the search minimised, not a figure a caller reads off a fit.

### The mutations, run again on the closure

Each alone on the closure's code, the module relinked, the whole smoke-test file run, and the edit undone (`git status` clean of it after each).

| # | Edit | Result | Caught by |
|---|---|---|---|
| a′ | `Fields<SmileColumns>`: the members of `g` and `density` swapped | **killed** (33/34) | the join's known answers: `g and the density: worst 3.1676017178565385 against 1e-12` |
| x1 | `Fields<ButterflyTestReport>`: the members of `leftWingSlope` and `rightWingSlope` swapped | **killed** (32/34) | the butterfly test's known answers (`a wing's slope 3 from its known answer, against 1e-9`); the calendar test's (`reference, pair 0: the earlier left wing`, 0.034 against 0.006) |
| x2 | `Fields<SviFitReport>`: the members of `maxError` and `rmsError` swapped | **killed** (33/34) | the fit against the record: `the report's errors 0.0003543936637308474 from the record's, against 1e-8` |
| x3 (new) | `Fields<CalendarPair>`: the members of `earlierLeftWingSlope` and `laterLeftWingSlope` swapped | **killed** (33/34) | the calendar test's known answers: `reference, pair 0: the earlier left wing`, 0.06125 against 0.034 |
| f, alone (new) | `golden/svi_fit_touchstone.json`: `tolerances.fitted_vol` `1e-08` → `1e-05`, nothing else | native case **killed**; smoke test survived (34/34); Python passed | native: `CHECK( tolerances.at("fitted_vol").get<double>() == record_tolerance )`, `values: CHECK( 1e-05 == 1e-08 )` |
| f | as the review's: that edit, and the first row of `fits` (91d, K=70) `vol` `0.2722872368410009` → `0.2722873368410009` | native case **killed**; Python **killed**; smoke test survived (34/34) | native: the same check, and `CHECK( at_quotes.value() <= tolerance )`, `values: CHECK( 1.00007e-07 <= 1e-08 )`; Python as in the review (`vol deviates by 1.000e-07 at K=70 T=91d`, exit 1) |

The smoke test reads its tolerance from the record, so it passes both, by design: the record is now held by a native test, which CI's gcc, clang and asan jobs run, so neither edit can pass CI. Writing 1e-8 a third time, into the smoke test, would be the repetition finding 1 is about.

The native runs above are g++ 15.2's, `build-t9f-gcc`, run through PowerShell; the smoke test's and Python's are in `docs/evidence/T9/tests.txt`'s section on the closure.
