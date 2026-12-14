# T9 — claims map for what 1.2.0 added to or changed in `ARCHITECTURE.md` and `README.md`

`docs/evidence/T5/claims.md` maps every claim of the 1.0.0 document, `docs/evidence/T6/claims.md`
those 1.1.0 added or changed, and `docs/evidence/T8/claims.md` those the volatility surface added
or changed. This file maps the claims that binding the surface, the record of the native fit and
the retaken timings added or changed, in the order they appear in the documents, numbered on from
T8's last (259). **Asserted**, **Reported** and **Source** mean what they mean there: a test fails
if the claim stops being true; a test or script prints the number and this pack quotes it; the
cited file is where the claim can be read. An earlier row that a row here replaces is named in the
last column, and that earlier row no longer holds as written. Paths are from the repository root.
"The smoke test" is `wasm/smoke.test.mjs`; native test names are in `tests/test_svi.cpp`.

The native figures quoted are g++ 15.2's on Windows; clang 22.1 prints the same (`tests.txt` in
this pack). The module's figures are the same locally and in CI's `wasm` job.

## Status, §1 What this is

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 260 | The document describes Touchstone 1.2.0: the library with its surface, and the WebAssembly module, which now carries the surface too. Its claims are mapped in T5's, T6's, T8's and this claims file. | `CMakeLists.txt` (`VERSION 1.2.0`); `wasm/binding.cpp` (includes `svi.hpp`, `svi_fit.hpp`, `svi_surface.hpp`; nine surface exports registered); the smoke test ("the module says which version of the library it is: the project's": 1.2.0); this file | Source; the version asserted. Replaces 185 |
| 261 | Through the module, a slice's volatilities agree with the slice's reference file within its tolerance, 1e-12. | The smoke test, "every volatility in the slice file, through logStrikeOverForward and sviSlice, to the file's own tolerance" (507 rows in 19 calls; worst 2.22e-16 in `cases` and 1.67e-16 in `edge_cases`, scaled as the file says) | Asserted |
| 262 | The module's fit of the generated market is within 1e-8 in volatility of a committed record of the native library's, at every quote and at nine points between expiries. | The smoke test, "the fit of each of the market's expiries: against the native library's record, the quotes and QuantLib's fit" (81 quotes, worst 7.45e-11; 9 points between expiries through `sviSurface`, worst 4.60e-11; the record written by g++ 13.3.0 on Linux). The same case holds the module's fit within 0.001 of every quote (worst 0.00082109) and 1e-4 of QuantLib's fit (worst 2.21859e-6), and its report to the record's: `maxError` and `rmsError` within 1e-8 (worst 5.29e-11), `onLimit` exactly at each expiry | Asserted |
| 263 | Every native build's fit is within 1e-8 of the same record. | "this build's fit of the market against the record of the library's own" (g++ 15.2 and clang 22.1 on Windows: worst 9.68e-11 at the quotes, 8.06e-11 between expiries, 5.29e-11 in the report's `max_error` and `rms_error`, `on_limit` the record's exactly; the case first checks that the record's three tolerances equal its own constants and holds the fit to the constant; CI's gcc, clang and asan + ubsan builds on Linux pass it, and ctest does not print the figure) | Asserted |
| 264 | The module reprices the 81 quotes within 0.02 in price. | The smoke test, "each of the market's quotes, repriced from the module's fitted surface" (worst 0.0134892 on a spot of 100; the tolerance read from the record's `repriced`, which `tests/test_svi.cpp` writes from the constant its own case uses and checks still equals it) | Asserted |
| 265 | The module's butterfly and calendar tests and its join return the native tests' known answers, within 1e-9 and 1e-12. | The smoke test, "the butterfly test's known answers, of slices and of a surface between expiries" (22 scans, worst 3.23e-13; the 19 slices' wing slopes, worst 0, and too-steep flags exactly), "the calendar test's known answers, on surfaces that pass and surfaces built to fail" (7 surfaces, 11 pairs, worst 5.15e-13; the fitted surface's three gaps to their stated 5e-6 and 5e-5; each pair's four wing slopes equal to `sviButterflyTest`'s of its slices), "the join's known answers, through sviSurface" (9 points of four numbers, worst 5.55e-17; `g` and the density at the same points, worst 6.54e-16). Each reads `golden/svi-known-answers.json`, which `tests/test_svi.cpp` reads too | Asserted |

## §2 System overview, §3 Repo layout

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 266 | The tests also read `golden/svi-known-answers.json`, and `golden/svi_fit_touchstone.json`, which is the tests' own record of the fit. There are still 26 ctest entries. | `tests/CMakeLists.txt` (`TOUCHSTONE_SVI_KNOWN_ANSWERS_PATH`, `TOUCHSTONE_SVI_FIT_RECORD_PATH`; 25 suites in the loop, plus `ts_all`); `tests/doctest_main.cpp` (`--write-fit-record=`) | Source. Extends 165 and 201 |
| 267 | `golden/` holds four known-answer fixtures — the generator's, the paths', the normal distribution's, and the surface's scans and join — and the record of the library's own fit, written by the test executable, which every native build and the module are held to. | `golden/README.md` (ten files; the rows for `svi-known-answers.json` and `svi_fit_touchstone.json`); `golden/SVI-SCHEMA.md` (the record's section); 262, 263 | Source. Replaces 204's last clause and 166's second half |

## §5 How each method is built

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 268 | The binding also exports `forward`, `logStrikeOverForward`, `sviSlice` (six `Float64Array`s: total variance, slope, curvature, volatility, `g`, density), `sviButterflyTest`, `sviFit`, `sviSurface` (the same six at one expiry), `sviSurfaceButterflyTest`, `sviCalendarTest` and `priceFromSurface`. A slice crosses as `{a, b, rho, m, sigma, expiryYears}`, a surface as `{slices}`, a verdict as one of five names. | `wasm/binding.cpp` (`forward_at`, `log_strikes_over_forward`, `svi_slice`, `svi_butterfly_test`, `svi_fit`, `svi_surface`, `svi_surface_butterfly_test`, `svi_calendar_test`, `price_from_surface` and their registration; `Fields<SviSlice>`, `Fields<SviSurface>`, `Fields<SmileColumns>`; `butterfly_verdicts`, `calendar_verdicts`); rows 261 to 265, whose cases call each | Asserted through the smoke test; the shapes Source. Extends 175 |
| 269 | `sviFit` takes every setting `SviFitSettings` has, its starting points and its search's four numbers among them, and fills those left out from the library's defaults; `defaults()` exports the fit's and the scan's defaults too. | `wasm/binding.cpp` (`Fields<SviFitSettings>`, `Fields<SimplexSearch>`, `Fields<ScanSettings>`, `defaults`: eight settings types); the smoke test, "the library's defaults are the module's" (eight keys; `sviFit` and `sviScan` deep-equal to the default member initialisers it reads from `svi_fit.hpp`, `svi.hpp` and `minimise.hpp`), "settings in part, and in whole: the rest are the library's defaults" (one start; a looser search taking fewer evaluations; `maxAbsRho` of 0.5 held and named; the whole defaults giving the default fit) | Asserted. Replaces 176 |
| 270 | Over many points the loop is a library function called once where the library has one, and otherwise the binding's, calling the library's one-point function at each point; a point the library refuses refuses the whole call; every number returned is one the library computed. | `wasm/binding.cpp` (`payoffs`, `gbm_sample`, `closed_form_at`: one library call each; `log_strikes_over_forward` and `smile_columns`: a loop over `log_strike_over_forward`, and over `total_variance`, `vol` and `butterfly`, with no arithmetic of their own); the smoke test, "the volatility surface's refusals: an input as a RangeError, a shape as a TypeError, each whole" (`sviSlice` with a NaN among three `k` and `logStrikeOverForward` with one strike of −1, each a `RangeError`) | Source; the refusals asserted. Replaces 178 |
| 271 | An input the library refuses reaches JavaScript as a `RangeError`, an argument of the wrong shape as a `TypeError` naming the field, and a result the library will not return as a plain `Error`, each with the library's reason. | The smoke test, "a result the library will not return is a plain Error with the library's reason" (a fit cut short at 3 evaluations; the nine quotes below a floor of zero on `a`, at −1, −0.05 and −0.001; each `error.constructor === Error`, so neither a `RangeError` nor a `TypeError`, its message the library's), and "the volatility surface's refusals: an input as a RangeError, a shape as a TypeError, each whole" | Asserted |
| 272 | `forward` and `priceFromSurface` do not read a market's `vol`, as the other functions that take the market without its volatility do not. | `wasm/binding.cpp` (`forward_at`, `price_from_surface`: `quoted_market`, which reads no `vol`); the smoke test (a `vol` of `'none'` and of NaN give the forward and the price of a market without one) | Asserted |

## §6 Invariants

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 273 | Rule 7: the error returned is `Error` for a result the library will not return, or anything else. | `wasm/binding.cpp` ("Errors"; `guarded`, which maps any exception but the two it names, `std::runtime_error` among them, to `Error`); 271 | Asserted. Extends 91 |
| 274 | The smoke test makes 600,000 refused calls — 100,000 a throwing getter, refused before the module is entered, and 100,000 a fit whose search runs out of evaluations — and then reproduces the RNG fixture, one golden row and the fit of one expiry exactly as before. | The smoke test, "the module survives a hundred thousand refusals of each kind, and then still agrees with the fixtures" (six kinds of 100,000; then the named golden row, the RNG fixture, and `sviFit` at 365 days deep-equal to its fit before) | Asserted. Replaces 179 |

## §7 Timings

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 275 | `bench/timing.cpp` times nine entry points at their defaults; the surface's four on a surface of four slices at 91, 182, 365 and 730 days, the generated market's fits rounded: the fit of 23 quotes that are the one-year slice exactly, at strikes 50 to 160 at that market's forward; the scan of the one-year slice; the calendar scan of the four; the option priced from the four at the one-year expiry. It reads no file. | `bench/timing.cpp` (opening comment; `surface`, `quotes`, the four `entry_point`s); `bench/CMakeLists.txt` (links the library alone) | Source. Replaces 94 |
| 276 | Taken 2026-12-12 on a Ryzen 7 3800X under Windows 11 Pro 10.0.26300, g++ 15.2.0 (MinGW-Builds), `-O3 -DNDEBUG -std=c++20`, the library as a static library; 25 rounds a process, pinned at high priority; the median of five batches a round, a batch at least 20 ms. | `docs/evidence/T9/timing.txt` §1 to §3 | Reported. Replaces 95; 96 still holds |
| 277 | The table, three processes' median rounds, lowest to highest: 68.6–68.8 ns, 304 ns, 1.29–1.30 µs, 1.69–1.71 ms, 4.52–4.55 ms, 1.97–1.98 ms, 49.8–50.0 µs, 243–245 µs, 182 ns. | `docs/evidence/T9/timing.txt` §4 and §6 (every round of the three runs) | Reported. Replaces 97 |
| 278 | Nothing was tuned: the library timed is main's, object file for object file. | `docs/evidence/T9/timing.txt` §3 (the ten objects of the library at `-O3`, built from `11ae702` and from this branch: byte-identical); `git diff 11ae702 -- src include` is empty | Reported. Replaces 98's second clause |
| 279 | The raw output, machine and method are in `docs/evidence/T9/timing.txt`; the first measurement, of the first five, in `docs/evidence/T5/timing.txt`. | Those two files | Source |

## §8 Decisions, §9 Out of scope

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 280 | The module is held to a record of the native library's own fit, at a tolerance and not to the bit: QuantLib's fit is within 1e-4 of the library's, too far to show two builds agree, and the module cannot run the native build. The test executable writes the record when asked; the bytes committed are CI's gcc build's on Linux; every native build and the module are held to it within 1e-8 at each quote and nine points between expiries. Two native builds, gcc 13.3 on Linux and gcc 15.2 on Windows, were 9.7e-11 apart in volatility and 1.4e-8 in the five numbers, so the volatilities are held and the five numbers printed. Python re-derives each recorded volatility from its slice and holds it to its quote and to QuantLib's fit. | `golden/SVI-SCHEMA.md` (the record's section); `tests/doctest_main.cpp`, `tests/test_svi.cpp` (`fit_record`); `.github/workflows/ci.yml` (gcc job, "Write the record of the library's fit" and its upload; golden job, `verify_svi_fit_touchstone.py`); 262, 263; `docs/evidence/T9/tests.txt` §3 (the CI runs whose artifacts are the committed bytes, and the Linux against Windows comparison) | Source; the comparison reported |
| 281 | Not claimed: any timing beyond §7. The closed form and the surface's two redraws were timed through the module in Node on one machine; `docs/evidence/T6/timing.txt` and `docs/evidence/T9/timing.txt` record them; nothing claims them. | `docs/evidence/T9/timing.txt` §7 | Source. Replaces 182's last sentence |

## §10 History, §11 Changes

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 282 | §10.1's T9 row, with no date: nine exports, the fit's settings whole, a result the library will not return as an `Error`; the module held to the slice's file, the record, the quotes' prices and the native tests' known answers, now in a file both read; §7 retaken with the surface's four; 1.2.0. | `ROADMAP.md` (T9); this pack | Source |
| 283 | §11: 2026-12-12, Touchstone 1.2.0. | This branch's history (`git log -- ARCHITECTURE.md`) | Source |

## `README.md`

`README.md` claims nothing that `ARCHITECTURE.md` does not; its new sentences are mapped to the
rows above.

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 284 | Version 1.2.0 carries the surface in the library and in the module, which refuses an input the library rejects as a `RangeError`, a wrong shape as a `TypeError`, and a result the library will not return as a plain `Error`. | 260, 271 | Source; the errors asserted. Replaces 245 |
| 285 | The module carries the surface too, held to the same reference file, to the record within 1e-8 in volatility at every quote, to the 81 quotes' prices within 0.02, and to the native tests' known answers for the two tests and the join. | 261 to 265 | Asserted. Replaces 247 |
| 286 | ARCHITECTURE gives one machine's timings of nine entry points; `touchstone_timing` times them. | 275, 277 | Source |
| 287 | The module's surface exports, by name, and the three kinds of refusal. | 268, 271 | Asserted |
| 288 | The smoke test holds the surface to the slice's reference file, the record, the quotes' prices and the native tests' known answers, and makes six hundred thousand refused calls. | 261 to 265, 274 | Asserted |
| 289 | `wasm/timing.mjs` times the closed form and the surface's redraws, one machine's numbers. | `wasm/timing.mjs` (opening comment; the D12 and D13 lines) | Source |

## `golden/README.md` and `golden/SVI-SCHEMA.md`

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 290 | `svi_fit_touchstone.json` holds, for each of the four expiries at the default settings, the five numbers, `max_error`, `rms_error` and the limits the fit sits on; the fitted volatility at each of the 81 quotes with its strike and `k`; and the joined surface's volatility at 136, 273 and 547 days and `k` of −0.3, 0 and 0.25. It names the compiler and the platform that wrote it. | `tests/test_svi.cpp` (`fit_record`); the file's `compiler`, `platform`, `fields` and `counts` | Source |
| 291 | The record's nine points between expiries are the points of the join's known answers. | `tests/test_svi.cpp` (`fit_record` reads `known_answers()["join"]["points"]`) | Source |
| 292 | Python holds the record consistent through `verify_svi_fit.py`'s own checks: each volatility re-derived from its slice within 1e-13, within 0.001 of its quote and 1e-4 of QuantLib's fit; each point between expiries re-derived from the join of the slices either side. CI's golden job runs it. | `golden/verify_svi_fit_touchstone.py` (imports `check_structure`, `check_values` and the rest from `verify_svi_fit.py`); `.github/workflows/ci.yml`, job `golden`; `docs/evidence/T9/tests.txt` §4 (its output: PASS) | Asserted in CI |
| 293 | `quoted_vol` and `repriced` in the record are the tolerances the native tests hold the fit to, written from their own constants for the smoke test. | `tests/test_svi.cpp` (`quoted_vol_tolerance`, `repriced_tolerance`: used by "the fitted volatility at each of the market's quotes, and the report's sums" and "each of the market's quotes, repriced from its fitted surface", written by `fit_record`, and checked against the committed record by "this build's fit of the market against the record of the library's own") | Asserted |
| 294 | `svi-known-answers.json` holds the known answers of the butterfly scan, the calendar scan and the join from transcriptions into Python independent of the library, with each scanned slice's wing slopes and, at each point of the join, `g` and the density formed at fifty digits from that point's total variance and derivatives, written from those `tests/test_svi.cpp` held in its source, with the surfaces built to fail and the two sets of quotes the fit refuses; both the native tests and the smoke test read it. | `golden/svi-known-answers.json` (`references`); `git show c735035:tests/test_svi.cpp` (`known_scans`, `known_calendars`, `calendar_surfaces`, the join's rows, the least `g` between expiries, the floor and cut-short cases); `tests/test_svi.cpp` (`known_answers()`, `known_scans`, the join's case); the smoke test; `docs/evidence/T9/review.md` (the closure: how the wing slopes, `g` and the density were formed) | Source |

## The module's size, and the timings taken again

Added after the first session's audit, when `number()` in `src/svi_surface.cpp` stopped writing
through a stream and the timings were taken again on the library as released
(`docs/briefs/T9-module-size.md`). In the order they appear in the documents. The rows were
first written in `db33d5c` and corrected in place by the review's closure, before any merge.

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 295 | §7: taken 2026-12-13 on a Ryzen 7 3800X under Windows 11 Pro 10.0.26300, g++ 15.2.0 (MinGW-Builds), `-O3 -DNDEBUG -std=c++20`, the library as a static library; 25 rounds a process, pinned at high priority; the median of five batches a round, a batch at least 20 ms. | `docs/evidence/T9/timing.txt` §1 to §3 | Reported. Replaces 276; 96 still holds |
| 296 | §7's table, three processes' median rounds, lowest to highest: 69.0–69.5 ns, 306–308 ns, 1.30–1.31 µs, 1.69–1.72 ms, 4.54–4.55 ms, 1.97–2.00 ms, 49.8–50.1 µs, 245–247 µs, 183–185 ns. | `docs/evidence/T9/timing.txt` §4 and §6 (every round of the three runs) | Reported. Replaces 277 |
| 297 | Nothing was tuned and there is no fast path; the library timed is the library released. Nine of its ten object files are byte for byte those built at the same flags from `main` at `11ae702`, where 1.2.0's work began; the tenth, `svi_surface.cpp`'s, differs where a refusal's message is written, which no timed call reaches, and in `calendar_test`, which is timed: the same instructions, with three doubles in each other's stack slots. | `docs/evidence/T9/timing.txt` §3 (the ten objects at `-O3` from `1803ba7` and from `git archive 11ae702`, compared byte for byte; `svi_surface.cpp.obj` disassembled function by function: `number()`, `calendar_test`'s 11 of 1,011 instructions, the other sixteen identical) and §1 (no timed input is refused); `git diff 11ae702 1803ba7 -- src include` (`number()` and its `#include` lines only); `git merge-base main m/T9` is `11ae702` | Reported. Replaces 278 |
| 298 | §8: the surface's refusals write their expiries as C's `%.17g`. | `src/svi_surface.cpp` (`number()`, the one place a refusal formats a double) | Source |
| 299 | A `std::ostringstream` did it and brought iostreams and locales into everything that links the library: the shipped module was 420,974 bytes with it and is 304,241 without, against 214,865 before the module carried the surface. | `docs/evidence/T9/build.txt` §4 (the builds' sizes) and §6 (the link's archive members at `5177c3b`, at this head and at `11ae702`: libc++'s `ios`, `ios.instantiations` and `locale` and libc's locale, wide-character and stdio members at `5177c3b` only) | Reported |
| 300 | `std::snprintf`, which `std::to_string` already links, writes the same text in a program that changes neither the C locale nor the C++ global locale, as the library changes neither; the known-answers file's refusals hold it natively and through the module. | `docs/evidence/T9/build.txt` §6 (this head links no archive member `11ae702` does not, but the surface's three objects and libc's `hypot` and `sqrt`); `tests/test_svi.cpp`, "the numbers in the surface's refusals, to their whole text"; the smoke test, the case of the same name; `golden/svi-known-answers.json` (`refusal_numbers`); `docs/evidence/T9/tests.txt` §8 (both pass before and after the change, on g++, clang and the module); `docs/evidence/T9/review.md` (the second review: the definitions, and a sweep of 31,970,076 doubles, the stream against `number()`, with no locale changed, 0 mismatches on g++, clang and Emscripten, run again on the closure's `number()`); `git grep -nE "setlocale|locale::global|std::locale" -- src include` prints nothing (the library sets neither locale) | Asserted at the cases; the sweep reported |
| 301 | `std::to_chars` would have left the module at 410,923 bytes. | `docs/evidence/T9/build.txt` §4 (the candidate built and measured, not committed); the second review measured the same | Reported |
| 302 | The text no longer follows the C++ global locale, its decimal point or its digit grouping; its decimal point is the C locale's, as in `std::to_string`'s text. `snprintf` measures the text before writing it, since C does not limit a locale's decimal point to one byte. | `src/svi_surface.cpp` (`number()`, its comment, and its two calls of `std::snprintf`); [facet.num.put.virtuals] stage 2 (a stream's decimal point and grouping are its locale's); C17 7.21.6.1 and 7.11.2.1 (`printf`'s point is `LC_NUMERIC`'s, `localeconv`'s `decimal_point` a string); `docs/evidence/T9/review.md` (the second review's probe: under a C++ global locale with ',' and grouping by threes, the stream wrote `0,10000000000000001` and `10.000.000.000.000.000`, `number()` `0.10000000000000001` and `10000000000000000`, on all three toolchains) | Source; the probe reported |
| 303 | §11: 2026-12-13, §7 taken again and §8's decision. | This branch's history (`git log -- ARCHITECTURE.md`) | Source |
| 304 | `golden/README.md`: `svi-known-answers.json` holds, besides what 294 lists, surfaces and expiries the surface refuses with the whole text of each refusal, its numbers written by Python as C's `%.17g` writes them; the native tests and the smoke test read it. | `golden/svi-known-answers.json` (`refusal_numbers`, thirteen cases; `references` and `tolerance_rule`); `tests/test_svi.cpp` (`read_known_surface`, the case above); the smoke test (`surfaceOf`, the case above); `docs/evidence/T9/tests.txt` §8 (13 texts each); `docs/evidence/T9/review.md` (the second review recomputed all thirteen from the file's expiries with Python's `%.17g`: 13 of 13) | Source; the reading asserted. Replaces 294 |

## After the release

Added with the tick, once the release's files had been downloaded and run
(`docs/briefs/T9-tick.md`).

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 305 | §10.1's T9 row: passed 2026-12-14; released as `v1.2.0`. | `ROADMAP.md` (T9's passed line); `docs/evidence/T9/release.txt` §1 (the tag, its commit and the published release) | Source. Completes 282 |
| 306 | §11: 2026-12-14, §10.1's T9 row completed with its date and its release. | This repository's history (`git log -- ARCHITECTURE.md`) | Source |
| 307 | `README.md`'s status table: T9 passed, released as `v1.2.0`. | `ROADMAP.md` (T9 ticked, with its passed line); `docs/evidence/T9/release.txt` | Source |
