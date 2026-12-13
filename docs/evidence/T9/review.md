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

---

# Second review: `5177c3b..db33d5c`: a number in the surface's refusals, written without a stream

- **Reviewer:** an agent that did not write the change.
- **Reviewed:** `git diff 5177c3b db33d5c` on `m/T9`. Four commits: `8a7e67a` (tests), `da151f3`
  (`number()` in `src/svi_surface.cpp`), `9b8bb6c` and `db33d5c` (documents). The work order is
  `docs/briefs/T9-module-size.md`, section F.
- **Date:** 2026-12-13, on the owner's machine (AMD Ryzen 7 3800X, Windows 11 Pro 10.0.26300).

## Builds used

Every build was made from a `git archive` copy under
`C:\Users\garet\AppData\Local\Temp\claude\s\933627943860\scratchpad\review\`, never from the
repository's own build directories. All copies and build directories have since been deleted.

| Copy | Made by | Used for |
| --- | --- | --- |
| `review/src` | `git -C C:/Development/Projects/Touchstone archive db33d5c \| tar -x -C review/src` | the change: the native case, the module, the mutations |
| `review/at-8a7e67a` | `git archive 8a7e67a` | the new checks on the old `number()`, natively |
| `review/at-5177c3b` | `git archive 5177c3b` | the old module: its size, its link trace, the new smoke case on it |
| `review/at-11ae702` | `git archive 11ae702` | `main`'s module and objects |
| `review/at-tochars` | `git archive db33d5c`, then `number()` rewritten with `std::to_chars(first, last, value, std::chars_format::general, 17)` into the same 25-char array, `<cstdio>` swapped for `<charconv>` | the `std::to_chars` candidate's size |

Toolchains: g++ 15.2.0 (x86_64-posix-seh-rev0, MinGW-Builds), UCRT-based; clang 22.1.7 with
`--target=x86_64-w64-mingw32`, which on this machine uses the same libstdc++ 15.2.0 and
mingw-w64 headers and runtime (`clang++ -v` lists only `C:\ProgramData\mingw64\...` include
directories); Emscripten 6.0.13 (`emcc --version`), whose libc is musl and whose C++ library is
libc++; node v24.13.1.

Commands (PowerShell for the native builds, Git Bash for Emscripten):

```text
# g++
cmake -S <copy> -B <copy>\build-gcc -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_COMPILER=g++
cmake --build <copy>\build-gcc --target touchstone_tests
<copy>\build-gcc\tests\touchstone_tests.exe "--test-case=the numbers in the surface*"

# clang
cmake -S <copy> -B <copy>\build-clang -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_COMPILER=clang++ "-DCMAKE_CXX_FLAGS=--target=x86_64-w64-mingw32 -Wno-error=c2y-extensions -Wno-error=#warnings" -DCMAKE_EXE_LINKER_FLAGS=-pthread
cmake --build <copy>\build-clang --target touchstone_tests
<copy>\build-clang\tests\touchstone_tests.exe "--test-case=the numbers in the surface*"

# the module
source /c/local/emsdk/emsdk_env.sh
emcmake cmake -G Ninja -S <copy> -B <copy>/build-wasm -DCMAKE_BUILD_TYPE=Release -DTOUCHSTONE_WASM_EXCEPTIONS=ON && cmake --build <copy>/build-wasm
cd <copy> && TOUCHSTONE_WASM=<copy>/build-wasm/wasm/touchstone.mjs node --test --test-name-pattern="numbers in the surface" <copy>/wasm/smoke.test.mjs

# the link trace: the module's own link line (from `ninja -t commands wasm/touchstone.mjs`) with -Wl,--trace added
em++ -O3 -DNDEBUG -fwasm-exceptions -lembind -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createTouchstone -sENVIRONMENT=web,worker,node -sALLOW_MEMORY_GROWTH=1 -sFILESYSTEM=0 --post-js=<copy>/wasm/errors.post.js wasm/CMakeFiles/touchstone_wasm.dir/binding.cpp.o -o <tmp>.mjs libtouchstone.a -Wl,--trace

# the library's objects at the timing flags, from each copy's root, so the paths in the objects match
g++ -Iinclude -O3 -DNDEBUG -std=c++20 -c src/<name>.cpp -o objs-o3/<name>.obj      # for each of the ten

# the sweep (source and outputs kept in the scratch folder)
g++ -std=c++20 -O2 -Wall -Wextra sweep.cpp -o sweep-gcc.exe
clang++ --target=x86_64-w64-mingw32 -std=c++20 -O2 -Wall -Wextra sweep.cpp -o sweep-clang.exe -pthread
em++ -std=c++20 -O3 sweep.cpp -o sweep.js && node sweep.js 10000000
```

One probe ran outside these: the glibc locale check in section 2, under WSL's Ubuntu (glibc
2.31, g++ 9.4.0), which had been stopped and was started for it. My command to stop it again
was refused, so it is left to stop itself when idle.

What passed, unmutated: the new native case on g++ and clang at `db33d5c` (13 of 13
assertions each) and at `8a7e67a`, which still has the stream (13 of 13 each); the whole suite
`svi-surface-limits` at `db33d5c` on both (8 cases, 845 assertions each); the new smoke case
through the module built at `db33d5c` and through the module built at `5177c3b`; the whole
smoke test through the module at `db33d5c` (35 tests, 35 pass).

---

## 1. Is the text the same for every double?

**Yes, for every finite double, in a program that changes neither the C locale nor the C++
global locale; and the library changes neither.** Not otherwise: see (c).

### Which values reach `number()`

- `locate()`: `expiry_years` after `std::isfinite` has passed it, so any finite double: both
  zeros, negatives, subnormals, the largest. `first` and `last` are the first and last slices'
  `expiry_years`; every caller of `locate()` (`total_variance`, `butterfly_test`) has called
  `require_valid(surface)` first, which has run `require_valid(slice)` on each slice: finite and
  above zero.
- `require_valid(surface)`: both numbers in the ascending refusal are expiries of slices that
  `require_valid(slice)` has already accepted (slice `i` in the same iteration, before the
  check; slice `i - 1` in the one before): finite and above zero.
- So NaN and ±infinity never reach `number()`. −0 reaches it (the file holds it); +0 reaches it
  only as a refused `expiry_years`.

### (a) From the definitions

**The old function.** `out << value` on a `std::ostringstream` calls `num_put<char>::put`
([ostream.inserters.arithmetic]). By [facet.num.put.virtuals], stage 1: with `floatfield`
neither `fixed` nor `scientific`, the conversion is `%g`, with `str.precision()`, 17 here, as
its precision (no `#`, no `+`, no uppercase: the stream's flags are the default
`skipws | dec`); the characters are those `printf` writes for that conversion **in the "C"
locale**. Stage 2: the decimal point is replaced by the stream locale's
`numpunct::decimal_point()`, and `thousands_sep()` is inserted into the integral part as
`numpunct::grouping()` says. Stage 3: padding to `width()`, which is 0. The stream's locale is
the C++ global locale when the stream was made (`std::locale()`), which is the classic locale
unless the program called `std::locale::global`: `'.'` and no grouping. So in such a program
the old text is exactly C's `%.17g` in the "C" locale.

**The new function.** `std::snprintf(…, "%.17g", value)` is C's `%.17g` (C17 7.21.6.1) in the
**current C locale** (`LC_NUMERIC`), which is "C" at program start (7.11.1.1) unless the
program calls `setlocale`. `%g` at precision P = 17 with X the exponent `%e` would write: if
P > X ≥ −4, `%f` at precision P − 1 − X, else `%e` at precision P − 1; then trailing zeros of
the fraction are removed, and the point with them if no fraction is left. The exponent has at
least two digits. A negative zero keeps its sign. With neither locale changed, both functions
specify the same characters.

**Whether the two calls reach the same conversion.** The definitions specify the same text, but
the digits are only the same if both paths produce them alike. C recommends but does not
require correct rounding at up to `DECIMAL_DIG` digits (7.21.6.1p13, "should"), so two
different `printf`s could in principle differ in the last digit. Here each toolchain uses one
implementation for both:

- **g++ and clang (MinGW-w64, libstdc++).** libstdc++'s `os_defines.h` defines
  `__USE_MINGW_ANSI_STDIO 1`, so `std::snprintf` in `svi_surface.cpp` is mingw-w64's own
  (`nm svi_surface.cpp.obj` shows `U __mingw_snprintf` on both compilers), not UCRT's. The
  stream's `num_put` reaches mingw-w64's too: a probe streaming `0.1L` at precision 21 printed
  `0.100000000000000000001`, the 80-bit value, which UCRT's `printf` (64-bit `long double`)
  cannot write, and the same as `__mingw_snprintf("%.21Lg")`. So old and new share
  `__mingw_pformat`.
- **Emscripten (libc++, musl).** libc++'s `num_put` formats with `snprintf_l` in the C locale,
  which is musl's `vfprintf`, the same as `std::snprintf`. musl writes `'.'` whatever
  `LC_NUMERIC` says.

### (b) By a sweep

`C:\Users\garet\AppData\Local\Temp\claude\s\933627943860\scratchpad\review\sweep.cpp` holds the old
function (5177c3b's three lines) and the new (da151f3's three lines) verbatim, as two static
functions, and for every value compares their strings, counts mismatches, prints the first 50
verbatim with the value's bits, records the longest new text and the largest
`snprintf(nullptr, 0, "%.17g", v)`, counts values whose text would not fit 25 bytes, and folds
every old and every new text, each followed by `'\n'`, into one FNV-1a digest each, so that
equal digests on two toolchains mean the same characters for every value. The values, every
one checked with both signs unless noted, infinities and NaNs skipped and not counted:

| Set | Values |
| --- | ---: |
| ±0, ±largest, ±smallest normal, ±smallest subnormal, ±largest subnormal, each of the last four with 1000 neighbours either side (`nextafter`) | 14,016 |
| every power of ten from `1e-324` to `1e308` as `strtod` reads it, with 200 neighbours either side | 506,864 |
| where `%g` turns to an exponent: 1e-5, 1e-4, 1e16, 1e17, and `99999.999999999999e-10`, `9.9999999999999995e-5`, `9.9999999999999995e16`, `9.9999999999999999e15` as the compiler reads them, each with 100,000 neighbours either side | 3,200,016 |
| integers 0 to 2,000,000 and each plus one half | 8,000,004 |
| integers within 50,000 of 2^53, 1e16, 1e17 and 123456789012345678 | 800,008 |
| `m · 2^e`, m odd from 1 to 1999, e from −1074 to 1023: exact binary values, many of whose decimal expansions end in a 5 exactly at the 18th significant digit (2^-25 = 2.98023223876953125e-08 is one), which tests the rounding of exact ties | 4,178,046 |
| `k · 10^e` as `strtod` reads it, k from 1 to 999, e from −330 to 308 | 1,271,122 |
| random 64-bit patterns (splitmix64, fixed seed), finite ones only, one sign each | 10,000,000 |
| random doubles with a binary exponent from −20 to 13 (about 1e-6 to 1.6e4, where an expiry lives) and 52 random fraction bits, formed from bits | 4,000,000 |
| **Total** | **31,970,076** |

Results (outputs in `sweep-gcc.txt`, `sweep-clang.txt`, `sweep-em.txt` beside the source):

| Toolchain | Values | Mismatches, old against new | Digest of old texts | Digest of new texts | Longest new text | Largest `snprintf(nullptr, 0, …)` | Would not fit 25 |
| --- | ---: | ---: | --- | --- | --- | ---: | ---: |
| g++ 15.2.0, `-O2` | 31,970,076 | 0 | `436c294192ad72a9` | `436c294192ad72a9` | 24: `-1.7976931348623157e+308` | 24 | 0 |
| clang 22.1.7, `-O2` | 31,970,076 | 0 | `436c294192ad72a9` | `436c294192ad72a9` | 24: `-1.7976931348623157e+308` | 24 | 0 |
| em++ 6.0.13, `-O3`, node v24.13.1 | 31,970,076 | 0 | `436c294192ad72a9` | `436c294192ad72a9` | 24: `-1.7976931348623157e+308` | 24 | 0 |

No mismatch in any set on any toolchain, so there is no mismatch to quote. The six digests are
one. Old and new agree on each toolchain, and the three C libraries (mingw-w64's `printf`
twice, musl's once) wrote the same characters as each other for all 31,970,076 values. So the
module's text equals the native text beyond the thirteen cases too. An earlier run of the same
sweep, whose last set used `std::pow` to spread values log-uniformly over [1e-6, 1e4] (dropped
because `pow` could hand each toolchain different values and spoil the digest), also found 0
mismatches of 31,970,076 on each of the three.

The longest text is 24 characters, `-1.7976931348623157e+308` (the first 24-character value the
sweep met; `-4.9406564584124654e-324`, in the file, is another). No value's text needs more than
24 bytes.

### (c) What the caller can change, measured

The same program, after the sweep, sets an unnamed C++ global locale (classic, with a
`numpunct` whose point is `','`, whose separator is `'.'` and whose grouping is `"\3"`), so
that `setlocale` is not called. On all three toolchains:

```text
C++ global locale with ',' and grouping: old(0.1)="0,10000000000000001" new(0.1)="0.10000000000000001" old(1e16)="10.000.000.000.000.000" new(1e16)="10000000000000000"
```

So the old text followed the C++ global locale's decimal point **and its digit grouping**; the
new follows neither, and follows instead the C locale's decimal point, as `std::to_string`'s
text does. A named `std::locale::global(std::locale("de_DE"))` also calls `setlocale(LC_ALL,
…)` ([locale.statics]), so there both would carry `','`, but only the old would group. In the
module neither can arise: the binding sets no locale, and musl's `printf` writes `'.'`
whatever `LC_NUMERIC` is.

## 2. Is the buffer long enough?

**Yes, for every double, while the C locale's decimal point is one byte.**

Derivation of the longest `%.17g` text. In `%e` form: a sign, one digit, the point, sixteen
digits, `e`, the exponent's sign, and the exponent, which for a double rounded to 17 digits
runs from −324 (4.9406564584124654e-324) to 308 (1.7976931348623157e+308), so at most three
digits: 1 + 1 + 1 + 16 + 1 + 1 + 3 = **24**. In `%f` form (−4 ≤ X ≤ 16): at X = −4, a sign,
`0.000` and seventeen digits, 1 + 5 + 17 = 23; for −1 ≥ X ≥ −3, fewer; for 0 ≤ X ≤ 16, a sign,
seventeen digits and a point, 19 at most. Trailing-zero removal only shortens. So 24 bytes of
text and one for the terminator: 25, as the comment says, and its derivation is right.

Against the sweep: the longest text on each of the three toolchains was 24 characters, the
largest `snprintf(nullptr, 0, …)` was 24, and no value of the 31,970,076 would have been cut.

The bound assumes a one-byte decimal point; C does not bound `localeconv()->decimal_point`'s
length, and the comment itself says the point is `LC_NUMERIC`'s. If `snprintf` ever returned
25 or more, `std::string(text.data(), length)` would read past the array. No locale I could
inspect has a longer point: glibc 2.31's locale sources (Ubuntu under WSL on this machine)
define every `LC_NUMERIC` `decimal_point` as `.`, `,` or `<U002E>`; `fa_IR`'s `<U066B>` is its
`mon_decimal_point`, and a probe there (`localedef -i fa_IR -f UTF-8`, `LOCPATH`) wrote
`-1.7976931348623157e+308` in 24 bytes with a `.`. UCRT's locales were not inspected. Mutation
m2 shows what an unchecked length does when the text is longer: see the table. Finding 2.

## 3. Is anything a second copy?

- **`read_known_surface` / `surfaceOf`.** Each replaces the loop that `calendar_surfaces()` and
  `knownSurface` each had inline, and both are then used twice: the change removes a copy.
- **The cases and their texts** are written once, in `golden/svi-known-answers.json`, and read by
  both suites; neither suite writes a message or a number. The count is computed and printed
  by both, not written.
- **The format** `%.17g` is written once in code. The comment's figure 24 and the array's 25
  are one constant with its derivation beside it.
- **`refusedWith` in the smoke test** is a second form of the module-level `refuses(call, Kind,
  words)` beside it: both check that `call()` throws an instance of an error kind and then
  test its message, `refuses` by `includes`, `refusedWith` by strict equality with a diff on
  failure. Finding 4.
- **"Thirteen"** is written in `ARCHITECTURE.md` §8, `golden/README.md` and claims 300 and
  304: a count of the file's cases written in three documents. Finding 5.
- **The module sizes** (420,974; 304,215; 214,865; 410,923) are in `ARCHITECTURE.md` §8 and
  in the pack's `build.txt`, as the project's documents always pair a claim with its evidence.
  I measured all four myself (section 4). Not a finding.
- **§7's table** is the rounded form of `timing.txt` §4's medians; I checked each of the nine
  ranges against §4's three medians: all nine are right.

## 4. Does every added sentence have a row that holds it, and no more?

| Sentence | Row | Checked against | Verdict |
| --- | --- | --- | --- |
| §7 "Taken on 2026-12-13 …" | 295 | `timing.txt` header, §2, §3 | Held |
| §7 the table | 296 | `timing.txt` §4: the nine ranges are the three runs' medians, rounded | Held |
| §7 "Nothing was tuned …, and there is no fast path: the library timed is the library released." | 297 | `git diff da151f3 db33d5c -- src include` is empty, so the head's library is the one timed | Held |
| §7 "Nine of its ten object files are byte for byte those built at the same flags from `main` at `11ae702`" | 297 | Rebuilt here: the ten objects at `-O3 -DNDEBUG -std=c++20` from `git archive db33d5c` and `git archive 11ae702`; nine identical by SHA-256, `svi_surface` differs | Held |
| §7 "…, where 1.2.0's work began" | none | `git merge-base main db33d5c` is `11ae702` | True, but row 297's text leaves the clause out. Finding 3 |
| §7 "the tenth … differs where a refusal's message is written, which no timed call reaches, and in where the compiler placed the code and the stack slots around it" | 297 | Disassembled here (`objdump -d -C`, self-relative addresses stripped): `number()` differs; `calendar_test`, which is timed, has the same length (1,010 instructions as I count) with 12 differing; four string helpers (`operator+`, `append(const char*)`, `insert`, `to_string(unsigned long long)`) differ in 1 or 2 instructions each; `std::string(const char*)`'s clone 45 → 29 instructions; one new function, `_M_construct<const char*>`; the other ten identical | The facts are `timing.txt` §3's (it counts five helpers where I count four), but the sentence puts the timed `calendar_test`'s change under "the stack slots around it". Finding 3 |
| §8 "The surface's refusals write their expiries as C's `%.17g`." | 298 | `src/svi_surface.cpp` | Held |
| §8 "A `std::ostringstream` did it, and brought iostreams and locales into everything that links the library: with it the shipped module was 420,974 bytes, and it is 304,215 without, against 214,865 before the module carried the surface." | 299 | Built here: 389,889 + 31,085 = **420,974** at `5177c3b`; 275,024 + 29,191 = **304,215** at `db33d5c`; 185,674 + 29,191 = **214,865** at `11ae702`. Link traces: at `5177c3b` 79 archive members that the head does not link, among them libc++'s `ios.o`, `ios.instantiations.o`, `locale.o` and libc's `setlocale.o`, `newlocale.o`, `localeconv.o`, `locale_map.o`, `freelocale.o` (9 from libc++, 69 from libc, 1 from libnoexit); the head links none that `5177c3b` does not | Held (`build.txt` §4/§6 themselves not read: being rewritten) |
| §8 "`std::snprintf`, which `std::to_string` already links, writes the same text, and the known-answers file's thirteen refusals hold it natively and through the module" | 300 | Link trace: the head links no member `11ae702` does not, but `svi.cpp.o`, `svi_fit.cpp.o`, `svi_surface.cpp.o`, `hypot.o`, `sqrt.o`. The checks: pass at `8a7e67a` (g++, clang) and through the `5177c3b` module; pass at `db33d5c` on all three. The sweep, above | "Links" and "the thirteen hold it" held. "Writes the same text" is unconditional, and holds only while neither locale is changed. Finding 1 |
| §8 "`std::to_chars` would have left the module at 410,923." | 301 | Built here: 381,732 + 29,191 = **410,923**, the same to the byte | Held |
| §8 "The decimal point is now the C locale's, as it is in `std::to_string`'s text, rather than the C++ global locale's." | 302 | The definitions (section 1) and the measured probe | True, but not the whole difference: the C++ global locale's grouping went too. Finding 1 |
| §11 row 2026-12-13 | 303 | `git log -- ARCHITECTURE.md` | Held |
| `golden/README.md`: "… and thirteen surfaces and expiries the surface refuses with the whole text of each refusal, its numbers written by Python as C's `%.17g` writes them" | 304 | Recomputed here: each of the 13 messages rebuilt from the file's own expiries with Python's `'%.17g' %` and the two templates: 13 of 13 equal | Held (no generator is committed; finding 6) |
| json `references`: "So are the surface's refusals under refusal_numbers: …, each number in it written as C's %.17g writes it, here by Python's own formatting and not by the library." | 304 | As above | Held |
| json `tolerance_rule`: "Each refusal's text, character for character." | 304 | `CHECK_THROWS_WITH_AS` with a plain string compares whole (doctest uses `Contains` only when asked); the smoke test uses `assert.equal` | Held |

`docs/evidence/T9/tests.txt` §8 and `build.txt` §4 and §6 were not read for their content:
another process is rewriting them (the working tree shows them modified). In their place I
measured the module sizes, the link members and the before/after passes myself, as above.
`golden/SVI-SCHEMA.md` has no section for `svi-known-answers.json` (its four sections are the
slice file, the market, QuantLib's fit and the record), so the brief's "its section of
`golden/SVI-SCHEMA.md`" has nothing to update; the change rightly leaves it alone.

## 5. Mutation testing of section A's checks

Each edit was made to the format string in `number()` alone in the `review/src` copy; g++,
clang and the module were rebuilt and the one native case and the one smoke case run; then
the file was restored from a copy and found identical to `git show db33d5c:src/svi_surface.cpp`
by `diff`, and all three rebuilt and passed again.

| # | Edit | g++ | clang | module | Caught by |
| --- | --- | --- | --- | --- | --- |
| m1 | `"%.16g"` | killed: 12 of 13 fail | killed: 12 of 13 fail | killed | every case but `-0 … 0.5 to 1`; first failure below |
| m2 | `"%.17f"` | killed: 11 of 13 fail | killed: 11 of 13 fail | killed | every case but the two whose numbers are all in [0.1, 1), where `%.17f` and `%.17g` write alike (`0.10000000000000001 … 0.29999999999999999 to 0.33333333333333331` and the `0.30000000000000004` ascending case) |
| m3 | `"%.17e"` | killed: 13 of 13 fail | killed: 13 of 13 fail | killed | every case |

The first failing assertion, verbatim (the clang text is the same but for the line number,
3495 against 3494):

- m1, g++: `test_svi.cpp:3494: ERROR: CHECK_THROWS_WITH_AS( call(read_known_surface(j)), "svi surface: expiry_years 0.10000000000000001 is outside the surface, whose expiries run from 0.29999999999999999 to 0.33333333333333331", std::invalid_argument ) threw a DIFFERENT exception! (contents: "svi surface: expiry_years 0.1 is outside the surface, whose expiries run from 0.3 to 0.3333333333333333")`
- m1, module: `AssertionError [ERR_ASSERTION]: Expected values to be strictly equal:` `+ 'svi surface: expiry_years 0.1 is outside the surface, whose expiries run from 0.3 to 0.3333333333333333'` `- 'svi surface: expiry_years 0.10000000000000001 is outside the surface, whose expiries run from 0.29999999999999999 to 0.33333333333333331'`
- m2, g++: `test_svi.cpp:3494: ERROR: CHECK_THROWS_WITH_AS( call(read_known_surface(j)), "svi surface: expiry_years 1e+21 is outside the surface, whose expiries run from 1.0000000000000001e-05 to 1e+20", std::invalid_argument ) threw a DIFFERENT exception! (contents: "svi surface: expiry_years 1000000000000000000000.0")`
- m2, module: `+ 'svi surface: expiry_years 1000000000000000000000.0'` `- 'svi surface: expiry_years 1e+21 is outside the surface, whose expiries run from 1.0000000000000001e-05 to 1e+20'`
- m3, g++: `test_svi.cpp:3494: ERROR: CHECK_THROWS_WITH_AS( call(read_known_surface(j)), "svi surface: expiry_years 0.10000000000000001 is outside the surface, whose expiries run from 0.29999999999999999 to 0.33333333333333331", std::invalid_argument ) threw a DIFFERENT exception! (contents: "svi surface: expiry_years 1.00000000000000006e-01 is outside the surface, whose expiries run from 2.99999999999999989e-01 to 3.33333333333333315e-01")`
- m3, module: `+ 'svi surface: expiry_years 1.00000000000000006e-01 is outside the surface, whose expiries run from 2.99999999999999989e-01 to 3.33333333333333315e-01'` `- 'svi surface: expiry_years 0.10000000000000001 is outside the surface, whose expiries run from 0.29999999999999999 to 0.33333333333333331'`

The smoke test stops at its first failing `assert.equal`, so it reports one case per mutation;
the native case reports every case.

Under m2 the message stops at `1000000000000000000000.0`: `%.17f` of 1e21 is 39 characters, the
array holds 24 and a terminator, and `std::string(text.data(), 39)` read 14 bytes past the array,
the first of them the terminator, which ends the text as printed. The kill is real, but it came
through an out-of-bounds read. This is the hazard finding 2 is about.

## Findings

1. **Defect (document).** `ARCHITECTURE.md` §8 says `std::snprintf` "writes the same text" without
   condition, and then gives the decimal point as the only thing that now follows another
   locale. Measured on all three toolchains: under a C++ global locale with a `','` point and
   grouping by threes, the old function wrote `0,10000000000000001` and
   `10.000.000.000.000.000`, the new `0.10000000000000001` and `10000000000000000`. The old
   text followed the C++ global locale's point **and its digit grouping**. The rows behind
   "writes the same text" (300: thirteen cases and a sweep) hold it only with both locales at
   their defaults, so the sentence claims more than its row holds. Row 302 is true but not
   the whole of it. *Fix:* in §8, "writes the same text in a program that changes neither
   locale, as the library does not", and "The text no longer follows the C++ global locale,
   its decimal point or its digit grouping; its decimal point is the C locale's, as in
   `std::to_string`'s text". Rows 300 and 302 follow, 302 citing [facet.num.put.virtuals]
   stage 2 for the grouping. If wanted, `number()`'s first line ("which is also what a stream
   at a precision of 17 writes") can gain "in the classic locale".
2. **Note (code).** `number()` takes `snprintf`'s return value as the length without checking
   it against the array. The comment's bound of 24 is right for every double with a one-byte
   decimal point (derived above; the sweep's longest on all three toolchains was 24), but the
   same comment says the point is `LC_NUMERIC`'s, and C does not bound its length. If a C
   locale ever had a longer point, the 24-character texts would need 25 or more bytes, and
   `std::string(text.data(), length)` would read past the array. m2 shows that read happening.
   No glibc 2.31 locale on this machine has such a point (`fa_IR`'s U+066B is monetary only);
   UCRT's were not inspected. *Suggested:* cap or check (`if (length < 0 ||
   length >= static_cast<int>(text.size())) …`), or drop the array and size the string from
   `std::snprintf(nullptr, 0, "%.17g", value)`, which removes the derivation as well.
3. **Note (document).** `ARCHITECTURE.md` §7's last sentence puts the change in the timed
   `calendar_test` (12 instructions of about 1,010, three doubles in each other's stack slots,
   which I reproduced) under "where the compiler placed the code and the stack slots around
   it", which reads as if no timed function's code changed. `timing.txt` §3 says plainly that
   it did. "where 1.2.0's work began" has no row (it is true: `git merge-base main db33d5c` is
   `11ae702`). My disassembly finds four string helpers with one or two differing instructions
   where `timing.txt` §3 counts five (and row 297 "six helpers' addresses or a clone's
   length"); the rest of §3 reproduces (19 shared functions and one more, `number()`,
   `calendar_test`'s 12, the clone's 45 to fewer, the others identical). *Suggested:* name
   `calendar_test` in §7 ("and in `calendar_test`, which is timed, in which stack slots three
   doubles take"), add the merge base to row 297, and recount §3's helpers.
4. **Note (code).** The smoke test's local `refusedWith` restates the module-level `refuses`
   (an error kind, then the message), with strict equality in place of `includes`. Under the
   standing rule of no repeated code, one helper with the comparison as a parameter would do:
   for example `refuses` taking a predicate, or `assert.throws(call, (error) => { assert.ok(error
   instanceof RangeError); assert.equal(error.message, message); return true })`, which keeps
   the diff on failure.
5. **Note (document).** "Thirteen" is written in `ARCHITECTURE.md` §8, `golden/README.md` and
   claims 300 and 304. It counts the file's cases, which both suites count and print for
   themselves. A case added to the file makes three documents stale, and no check notices.
   Acceptable as the project's practice ("23 further rows" in the same README), but worth
   knowing.
6. **Note (fixture).** No generator for `refusal_numbers` is committed, so "written by Python as
   C's `%.17g` writes them" can only be checked by recomputing. I recomputed it: Python's
   `'%.17g' %` of each case's own expiries, in the two message templates, gives all 13
   messages exactly. The values cover what the brief asked for (all seventeen digits, the
   exponent both ways and either side of 1e-4/1e-5 and 1e16/1e17, negatives in the refusal that
   can carry one, −0, the largest, the smallest normal and subnormal).

No defect was found in the code: the text is the same for every finite double on all three C
libraries with the locales at their defaults; the buffer fits every such text; each of the
three mutations is killed on g++, on clang and through the module.

---

## Closure of the second review

Closed by the author in three commits after `db33d5c`: `04a50de` (the smoke test), `1803ba7`
(`number()`) and `78be53e` (the timings taken again, and the documents). No number the library
returns changes and no character of any message: every line the native suites and the smoke
test print is the same at `1803ba7` as at `da151f3` (`tests.txt` §8).

| Finding | Closed by | Shown by |
|---|---|---|
| 1. Defect: §8's "writes the same text" without its condition | `78be53e`. §8: "writes the same text in a program that changes neither the C locale nor the C++ global locale, as the library changes neither", and "The text no longer follows the C++ global locale, its decimal point or its digit grouping; its decimal point is the C locale's, as in `std::to_string`'s text." Rows 300 and 302 follow, 302 citing [facet.num.put.virtuals] stage 2 and this review's probe; 300 cites `git grep -nE "setlocale\|locale::global\|std::locale" -- src include`, which prints nothing. `number()`'s first line gains "in the classic locale" | `ARCHITECTURE.md` §8; `claims.md` rows 300, 302 |
| 2. Note: `snprintf`'s count used unchecked as the length of a 25-byte buffer | `1803ba7`. `number()` asks `snprintf` for the text's length with a null buffer, makes a string of that length, and writes into it; the null `snprintf` writes after the text lands on the string's own terminator. No fixed buffer is left, and its comment says why: the point is the locale's, and C does not limit it to one byte. The module grew by 26 bytes, to 304,241 | This review's sweep, its function swapped for `1803ba7`'s and run again on all three toolchains: 31,970,076 values each, 0 mismatches, both digests `436c294192ad72a9`, longest text 24, on g++, clang and em++ under node. The three mutations again on `1803ba7`: each fails natively and through the module, and m2 now fails with its whole 39-character text, `1000000000000000000000.00000000000000000`, where at `da151f3` the over-read cut it short (`tests.txt` §8) |
| 3. Note: §7 hides the timed `calendar_test`'s change; "where 1.2.0's work began" without a row; the helpers counted five | `78be53e`. §7 names `calendar_test`, "which is timed: the same instructions, with three doubles in each other's stack slots". Row 297 cites `git merge-base main m/T9`, `11ae702`. The count is moot: `1803ba7` changed `svi_surface.cpp.obj` again, and the disassembly was made again on it, with addresses relative to the instruction stripped as this review stripped them: 18 functions in each object, `number()` (77 instructions against 32) and `calendar_test` (11 of 1,011) differ, the other sixteen are identical. The five counted before were the four string helpers this review found and the butterfly scan's lambda, each differing only in such an address | `timing.txt` §3; `claims.md` row 297 |
| 4. Note: `refusedWith` restates `refuses` | `04a50de`. `refuses(call, Kind, words, { whole })`: with `whole`, the message must equal `words`, checked by `assert.equal` so a failure shows the diff; without it, contain them, as before. The new test calls it; `refusedWith` is gone | The smoke test passes 35 of 35 on `da151f3`'s module with every line as before; one expected text changed by one character fails with the diff (`tests.txt` §8) |
| 5. Note: "thirteen" written in three documents | `78be53e`. The count goes from `ARCHITECTURE.md` §8 and `golden/README.md`. The claims map and the pack, which are records of what was checked, keep it | — |
| 6. Note: no generator for `refusal_numbers` committed | No change. The file's other sections were written the same way, from what the tests held, and the review recomputed all thirteen texts from the file's own expiries. The script that wrote them is in this session's scratch and was not committed | — |

Because `1803ba7` changed the library after the timings of `9b8bb6c`, the timings were taken
again on it, by the same method, so that the library timed is the library released
(`timing.txt`).
