# T9 — Bound and released · evidence pack

### 2026-12-13 · claude-opus-5-5 · a refusal's number written without a stream: the module from 420,974 bytes to 304,241, the timings taken again

**Work order (P3).** From `docs/briefs/T9-module-size.md`, written 2026-12-13 by the session
orchestrating v2 after the owner ruled that the module's doubled size is put right before
1.2.0 is merged and tagged; committed unedited in this pack's commit (sha256
`016513e8849cbee3622b1d0811c2cdfb4a5f6ab0c1a506d749c0cff6a8245f37`, checked before work
began). It lifts the bar on `src/` for one function, `number()` in `src/svi_surface.cpp`.

- **Goal:** `number()` writes its text without a stream; not a character of any message and
  no number the library returns changes; the module measured again; the timings taken again
  on the library as released.
- **Steps, one commit each:**
  1. Section A: the refusals' text held whole, natively and through the module, first.
  2. Section B: the function.
  3. The timings.
  4. The documents and the claims map.
  5. The review's closure, which changed the smoke test, `number()`, and so the timings and
     the documents: three commits.
  6. This pack.
- **Decisions:** listed under **Decisions** below.

**Done**

- **Section A** (`8a7e67a`). Thirteen surfaces and expiries the surface refuses, with the whole
  text of each refusal, in `golden/svi-known-answers.json` under `refusal_numbers`.
  - Eight are an expiry outside the surface, five slices that do not ascend.
  - Their numbers need all seventeen digits, or take an exponent either way, or sit either
    side of where `%g` turns to one; negatives, the largest double, the smallest subnormal
    and a negative zero are among them.
  - Python wrote each expected text with `"%.17g" % x`, not the library.
  - A native case and a smoke test read them and compare each message whole. Both passed on
    the library as it stood, on g++ 15.2, clang 22.1 and the module (`tests.txt` §8).
- **Section B** (`da151f3`, then `1803ba7`). `number()` writes C's `%.17g` with
  `std::snprintf`. At `da151f3` it wrote into a buffer of 25, the longest text with a one-byte
  decimal point and its null; since the review's closure it asks `snprintf` for the length
  first and writes into a string of that length.
  - Section A's checks pass unedited, on both compilers and the module, at both commits.
  - Each compiler's whole output is byte for byte section A's at both, with the same counts:
    208 cases, 4,210,323 assertions.
  - Nothing under `src/` or `include/` includes `<sstream>`, `<iomanip>`, `<iostream>`,
    `<ostream>`, `<istream>`, `<fstream>` or `<locale>`.
- **The module** (`build.txt` §4, §6). 304,241 bytes shipped, against 420,974 with the
  stream and 214,865 at `main`; 241,871 with catching off. `da151f3`'s buffer gave 304,215.
  - The link takes no member of libc++'s `ios`, `ios.instantiations` or `locale`; 136
    members against 215.
  - Against `main`'s link it takes five more: the surface's three objects, and libc's `hypot`
    and `sqrt`. `std::snprintf` adds none.
  - `std::to_chars`, also built, gave 410,923.
  - `THIRD-PARTY-NOTICES.md` does not change.
- **The timings** (`9b8bb6c`, then `78be53e`). The native table again, all nine entry points,
  on 2026-12-13, by T5's method; taken a second time on `1803ba7` after the closure changed
  `number()`, so that the library timed is the library released. Through that module, D12's
  redraw took 0.204 ms against 16 ms and D13's 15.593 ms against 200 ms.
  - Nine of the library's ten objects at `-O3` are `main`'s byte for byte.
  - `svi_surface.cpp.obj` differs in `number()` and in which stack slots `calendar_test`
    gives three doubles; its other sixteen functions are identical (`timing.txt` §3).
- **The documents** (`db33d5c`, then `78be53e`). `ARCHITECTURE.md` §7's date, table and
  object-file sentence; §8's decision with its figures; §11's row. Claims rows 295–304.
- **The review** (`review.md`, the second), by an agent that did not write the change. The
  text is the same: from the two formats' definitions, and by a sweep of 31,970,076 doubles,
  the stream against the new function, 0 mismatches on g++, clang and Emscripten, with one
  digest of all texts across the three. Each of `%.16g`, `%.17f` and `%.17e` fails section
  A's checks natively and through the module. One defect and five notes, closed in
  `04a50de`, `1803ba7` and `78be53e`:
  - §8 claimed the same text without its condition: the old stream also followed the C++
    global locale's grouping. §8 and rows 300 and 302 now say what the text depends on.
  - `number()` used `snprintf`'s count unchecked as the length of its buffer; a decimal point
    longer than one byte would have read past it. It now measures first. The sweep run again
    on the new function: 0 mismatches on all three.
  - §7 now names the timed `calendar_test`; the smoke test's two refusal helpers are one; the
    count of cases left two documents.

**Decisions (with why)**

- **The cases live in `golden/svi-known-answers.json`,** which both suites already read, under
  `refusal_numbers`. Each slice there is the slice file's `skew-365d` at an expiry of the
  case's, through the readers both suites already have: `read_known_surface` and `surfaceOf`
  now read a surface's slices for the calendar surfaces and these alike.
- **`golden/SVI-SCHEMA.md` has no section for that file.** `golden/README.md` documents it by
  the file's own `references`, `conventions` and `tolerance_rule`, so those two fields and
  the README's row were extended instead.
- **The expected texts are Python's,** not the library's, so that the checks do not hold the
  library to its own output.
- **One entry point per refusal** in each suite: `total_variance` or `sviSurface` for an
  expiry outside, `require_valid` or `sviCalendarTest` for slices that do not ascend. Every
  entry point's path to the message is held by the existing refusal cases, which still match
  by `doctest::Contains` and `includes`.
- **`std::snprintf` over `std::to_chars`.** It weighs 106,682 bytes less in the module. The
  price is that the decimal point follows the C locale, as `std::to_string`'s already does in
  the library; the function's comment says so.
- **The review's note 2 fixed, not kept.** It was a note, and no locale on hand has a longer
  point, but it was a read past a buffer that this change had brought in. Fixing it changed
  the library after the timings, so they were taken again.
- **Claims rows 295–304 corrected in place** by the closure, not followed by new rows: they
  were this session's own, and nothing had been merged.
- **The brief committed with the pack,** unedited, since the brief did not say which commit
  carries it and section A's commit was to be section A alone.
- **`timing.txt` replaced, not appended:** the brief makes it the record of this taking. The
  first taking's record is in git at `5177c3b`, the superseded one of `da151f3` at `9b8bb6c`,
  and this one compares with the first.

**Not done**

- No tag, and the pull request not merged, as the brief orders.
- The release's files, downloaded after the tag, run through the smoke test: still the
  owner's (exit checklist, row 1).

**Exact next step:** the owner reviews pull request 16 at this head, merges it, tags `v1.2.0`
on the merge commit, and completes exit checklist row 1 as below. T9's tollgate (V) follows.

### 2026-12-12 · claude-opus-5-5 · the surface bound for the browser, held to the native library, timed, and 1.2.0

**Work order (P3).** From `docs/briefs/T9-binding.md`, written 2026-12-12 by the session
orchestrating v2 from the owner's six T9 entry rulings, and committed unedited in `5ba81a7`
(sha256 `b4a38358…f98f81e2db8`, checked before work began).

- **Goal:** ROADMAP's T9. The WebAssembly binding that demos D12 and D13 need, timings, and
  release 1.2.0, with no number the library returns changed and no line under `include/` or
  `src/` changed.
- **Steps, one commit each:**
  1. Section F: each test message formats its own figures.
  2. A committed record of the library's own fit of the generated market.
  3. The nine exports and their smoke tests.
  4. The timings, native and through the module.
  5. The version, the documents and their claims map.
  6. The review's closure.
  7. This pack.
- **Decisions:** the ones the brief left open are listed under **Decisions** below.

**Done**

- **Section F** (`c735035`). The fourteen messages that streamed `std::setprecision`,
  `std::scientific` or `std::fixed` into doctest's shared stream now each build their own text.
  - 34 printed lines changed, the same lines on both compilers. Counts did not change.
  - Every suite run alone now prints exactly the whole binary's lines. Before, 7 suites did not.
  - Eight rows of the T5 and T8 claims maps follow their figures (`tests.txt` §2).
- **The record** (`5ba81a7`): `golden/svi_fit_touchstone.json`.
  - It holds the library's own fit of the generated market: per expiry, the five numbers, the
    errors and the limits; the fitted volatility at the 81 quotes; the joined surface at nine
    points between expiries.
  - `touchstone_tests --write-fit-record=<path>` writes it, and CI's gcc job uploads it on every
    push. The committed bytes are CI's (g++ 13.3.0, Linux).
  - It has a section in `SVI-SCHEMA.md` and a row in `golden/README.md`.
  - `verify_svi_fit_touchstone.py` holds it consistent through `verify_svi_fit.py`'s own checks.
  - A native case holds every build to it within 1e-8 (`tests.txt` §3).
- **The binding** (`b61bc0a`). Nine exports, as section A names them:
  - `forward`, `logStrikeOverForward`, `sviSlice`, `sviButterflyTest`, `sviFit`, `sviSurface`,
    `sviSurfaceButterflyTest`, `sviCalendarTest`, `priceFromSurface`.
  - `defaults()` gains `sviFit` and `sviScan`.
  - A result the library will not return reaches JavaScript as a plain `Error` (section B).
  - The smoke test grew from 24 tests to 34. It holds the module to the slice file, the record,
    the quotes' prices and the native tests' known answers.
  - The known answers moved from `tests/test_svi.cpp`'s source to
    `golden/svi-known-answers.json`, which both suites read.
- **The timings** (`14696dc`). `bench/timing.cpp` gains the fit, both tests and the price from a
  surface. All nine rows were taken in one sitting, 2026-12-12, on this machine.
  - D12's redraw: 0.235 ms, against 16 ms.
  - D13's redraw: 16.055 ms, against 200 ms.
  - Details: `timing.txt`.
- **1.2.0** (`695072c`).
  - `CMakeLists.txt` is at 1.2.0, and `ARCHITECTURE.md` and `README.md` are brought up to it.
  - Every added or changed claim is mapped in `claims.md`, rows 260–294.
  - The module reports 1.2.0, both locally and from CI's artifact.
- **The review** (`review.md`), by an agent that did not write the change. It found three
  defects and five notes; all three defects are closed in `50ba9cb`:
  - the record's tolerances are now held by a native test;
  - `g` and the density are held by known answers;
  - the wing slopes and the fit's report are held through the module.

  Each mutation that had survived is now caught.

**Decisions (with why)**

- **A `vol` in the market for `forward` and `priceFromSurface` is not read**, neither refused
  nor used. The binding's other functions that take a market without its volatility do the
  same, and refusing it would make one shape mean two things across the module.
- **The record carries the native tests' other two tolerances**, `quoted_vol` 0.001 and
  `repriced` 0.02, written from the tests' constants. The smoke test reads them there and does
  not write them a third time. Since the review, the native case also checks that the record
  still equals its constants.
- **More moved into the shared file than the brief named.** Besides the surfaces built to fail,
  their stretches and verdicts, and the join's nine points, the file holds:
  - the butterfly scans of the 19 slices;
  - the least `g` between expiries;
  - both sets of quotes the fit refuses, with the words of each refusal;
  - the location tolerance (1e-12) beside the known-answer tolerance (1e-9).

  Both suites need every one of these, and keeping them in one place means none is written
  twice.
- **The smoke test takes the defaults it checks from the headers**, parsing `SviFitSettings`'s,
  `ScanSettings`'s and `SimplexSearch`'s member initialisers rather than writing the numbers
  again. If a field is written in a form it does not read, `deepEqual` fails, so the check
  fails safe.
- **The fit's timing input** is 23 quotes, an exact one-year slice sampled at strikes 50 to 160
  in steps of 5 at that expiry's forward. That is the brief's expectation, across the market's
  range. The other surface timings use a surface of four slices at the generated market's
  expiries, its fitted numbers rounded (`bench/timing.cpp`'s opening comment).
- **The review's `g` and density known answers** are formed at fifty digits from the join's own
  recorded total variance, slope and curvature, with Gatheral and Jacquier's 2.1. They are
  independent of the library's arithmetic, and need no second transcription of the join.
- **`SVI-SCHEMA.md`'s paragraph on the five numbers was corrected.** The largest difference
  between builds is in `rho` at 182 days, which the paragraph had placed at the 91-day `rho`
  limit.

**Not done**

- The release's files, downloaded after the tag, run through the smoke test. Only the owner can
  do this, after merging and tagging `v1.2.0` (exit checklist, row 1).
- No tag pushed and the pull request not merged, as the brief orders.

**Exact next step:** the owner reviews and merges "T9: bound and released", tags `v1.2.0` on the
merge commit, downloads the release's five files, runs
`TOUCHSTONE_WASM=<dir>/touchstone.mjs node --test wasm/smoke.test.mjs` against them, and
completes row 1 below. T9's tollgate (V) follows.

## Exit checklist

| ROADMAP T9 exit criterion | State | Where the proof is |
|---|---|---|
| The release's files, downloaded, pass the smoke test | **Open, for the owner's session after the tag.** There is no release until `v1.2.0` is tagged, so this cannot be proved here. Standing in until then: (a) CI's `downloaded` job, which fetches the artifact as the release job does and checks every attached file is present and the two built files match their sums, passed on every push; (b) the smoke test on CI's own build of `78be53e`, 35 of 35 in the wasm job of run 49127823523, and on this machine against that run's downloaded artifact, 35 of 35, every figure the same as the local build's; (c) at the first session's close, the same smoke test run on this machine against run 49033201307's downloaded artifact (sums checked, `TOUCHSTONE_WASM` pointing at it): 34 of 34, every figure the same as the local build's | `build.txt` §4, §5; `tests.txt` §5, §8 |
| The bound surface agrees with the native one within a stated tolerance on the generated market | **Pass.** Section D's five rows. (1) The slice file's 507 rows, 1e-12: module 2.22e-16. (2) The module's fit against the record of the native fit, 1e-8: 7.45e-11 at the 81 quotes, 4.60e-11 at the 9 points between expiries. (3) Every native build against the record, 1e-8: 9.68e-11 and 8.06e-11 on g++ 15.2 and clang 22.1, and CI's Linux gcc, clang and asan + ubsan builds pass. (4) Repricing the 81 quotes, 0.02: 0.0134892, module and native alike. (5) The butterfly and calendar known answers, 1e-9: module 3.23e-13 and 5.15e-13, every verdict exact. The five numbers, printed and not held, differ by at most 1.40e-8 between builds. At this head every one of these figures prints as it did, natively and through the module | `tests.txt` §6, §3, §8 |
| The timings are recorded as one machine's on one date | **Pass.** `ARCHITECTURE.md` §7: nine entry points, taken again 2026-12-13 on the library as released (`1803ba7`), on a Ryzen 7 3800X under Windows 11 Pro 10.0.26300 with g++ 15.2.0 at `-O3`, by T5's method: three processes of 25 rounds, pinned, at high priority. The module's two redraws, D12 0.204 ms and D13 15.593 ms, are recorded in the pack and not claimed in the document | `timing.txt` §1–§7; `ARCHITECTURE.md` §7 |

Also held:

- **Every v1 test passes, and from the second commit on no line an existing case prints
  changes.** That covers 206 cases at `11ae702`, on both compilers (`tests.txt` §1, §2). At
  this head the whole output of each compiler is section A's byte for byte, and section A's
  is `5177c3b`'s with one case added (`tests.txt` §8).
- **The library differs from `main` in one function.** `git diff 11ae702 1803ba7 -- include
  src` touches `src/svi_surface.cpp` alone: `number()`, which writes a double into two
  refusals' messages, and its `#include` lines. No number the library returns changes: every
  line the suites print is unchanged. No message changes: section A's thirteen refusals hold
  the whole text natively and through the module, and passed on the stream before the
  change; and a sweep of 31,970,076 doubles finds the stream and `number()` writing the same
  text on g++, clang and Emscripten (`review.md`, the second review and its closure). Nine
  of the ten library objects at `-O3` are `main`'s byte for byte (`build.txt` §3,
  `timing.txt` §3).
- **The notices are unchanged.** The shipped module links nothing `THIRD-PARTY-NOTICES.md` does
  not name, re-derived at this head by relinking with the linker's trace (`build.txt` §6).
- **The module is 304,241 bytes, against a budget of 500,000** (420,974 with the stream; main's
  214,865). With exception catching off it would be 241,871 (`build.txt` §4).
- **CI** passed all six jobs on every push. On `78be53e`, this session's last commit before
  the pack, that is runs 49127823523 (push) and 49127827350 (pull request); CI's gcc job
  there wrote `golden/svi_fit_touchstone.json` byte for byte, by `cmp` against its artifact
  (`build.txt` §5).

## What changed

`diff.txt` lists every file by commit. In short:

- **Tests:**
  - `test_svi.cpp` reads the shared known answers and the record, writes the record on request,
    and holds every build to it.
  - Seven test files format their own messages.
  - `doctest_main.cpp` takes `--write-fit-record=<path>`.
  - `json_file.cpp`, which already read the committed JSON files, gains the writer the record is written with, one row a line.
- **`golden/`:** the record and its verifier; the shared known answers; `verify_svi_fit.py`'s
  checks made importable; `SVI-SCHEMA.md` and `README.md`.
- **`wasm/`:** `binding.cpp`'s nine exports and the plain `Error`; `smoke.test.mjs`'s ten new
  tests; `timing.mjs`'s D12 and D13.
- **`bench/timing.cpp`:** four entry points more.
- **CI:** the gcc job writes the record and uploads it.
- **Documents:** `CMakeLists.txt` 1.2.0; `ARCHITECTURE.md`, `README.md`; the T5 and T8 claims
  maps' eight rows that quote reprinted figures.
- **Since the first session's close:**
  - `src/svi_surface.cpp`'s `number()`: `std::snprintf` and `%.17g`, the text measured before
    it is written, in place of a `std::ostringstream`.
  - `golden/svi-known-answers.json`'s `refusal_numbers` and the README's row; a native case
    and a smoke test that hold them, with a surface reader each now shares; the smoke test's
    `refuses()` compares a message whole or in part.
  - `ARCHITECTURE.md` §7, §8 and §11; claims rows 295–304; `timing.txt` taken again.

## Found and not fixed

- **A refusal's decimal point follows the C locale natively.** A program that sets
  `LC_NUMERIC` to a locale whose decimal point is not '.' gets that point in the surface's
  two refusals, as it already did in every message `std::to_string` writes. The stream
  followed the C++ global locale's decimal point and digit grouping instead. `number()`'s
  comment and `ARCHITECTURE.md` §8 say so; nothing tests it.
- **No generator for `refusal_numbers` is committed** (second review, note 6). The texts were
  written once by a script in this session's scratch; the review recomputed all thirteen from
  the file's own expiries.
- **"Thirteen" is still written in the claims map and this pack** (second review, note 5),
  as records of what was checked; the documents no longer give the count.
- **`wasm/errors.post.js` is checked out here with CRLF line ends** (`text=auto`). The local
  `.mjs` is therefore 2 bytes longer than CI's; the `.wasm` is identical. This predates T9;
  pinning `*.js` to LF in `.gitattributes` would make the two the same (`build.txt` §4).
- **A refusal from one point of a many-point call does not say which point.** The library's
  message names the value and not its index, and the binding adds nothing, being translation
  only.
- **The fit report's `objective` is compared by nothing through the module.** The record does
  not carry it, and adding it would change the record's bytes.
- **The verdict names are written twice:** in the binding's name tables, and in
  `tests/test_svi.cpp`'s readers of the known-answers file, which use the module's names. The
  two are in different binaries, the module and the native tests, and neither can include the
  other. The smoke test catches a binding name that drifts from the file (review mutation c).
- **0.001 is still written in `verify_svi_fit.py`'s own constant** as well as in the record's
  `quoted_vol`. The Python checks predate the record and are imported unchanged.
- **The smoke test's 600,000 refused calls take about 30 s**, where the 500,000 took 17 s. The
  extra 100,000 are fits cut short after three evaluations.
- **CI's ctest does not print the native figures**, so Linux's measured differences against the
  record are not in CI's log. Linux passes, and Linux wrote the record.
- **Two refusal checks match only the kind of error** (review note 5), as several existing ones
  do.
- **A stale worktree folder and branch from an earlier session** (empty
  `.claude/worktrees/agent-a5697fb2d5e1353d6`; branch `worktree-agent-a5697fb2d5e1353d6` at
  `af1b934`, T7) are on this machine. They are not this session's and were left alone, by
  both sessions. Neither session's review left anything behind.

## Links

- [build.txt](build.txt): the builds, the module's size and sums, CI, what the module links
- [tests.txt](tests.txt): the native suite before and after, section F, the record, Python,
  the smoke test, section D's rows, the refusals' text before and after `number()` changed
- [timing.txt](timing.txt): the native table and the module's redraws
- [diff.txt](diff.txt): every file changed, by commit
- [review.md](review.md): both reviews and their closures
- [claims.md](claims.md): every claim 1.2.0 added to or changed in the documents
- `docs/briefs/T9-binding.md` and `docs/briefs/T9-module-size.md`: the two briefs
