# T9 — Bound and released · evidence pack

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
| The release's files, downloaded, pass the smoke test | **Open, for the owner's session after the tag.** There is no release until `v1.2.0` is tagged, so this cannot be proved here. Standing in until then: (a) CI's `downloaded` job, which fetches the artifact as the release job does and checks every attached file is present and the two built files match their sums, passed on every push; (b) the smoke test on CI's own build, 34 of 34 in the wasm job of run 49033201307; (c) the same smoke test run on this machine against that run's downloaded artifact (sums checked, `TOUCHSTONE_WASM` pointing at it): 34 of 34, every figure the same as the local build's | `build.txt` §4, §5; `tests.txt` §5 |
| The bound surface agrees with the native one within a stated tolerance on the generated market | **Pass.** Section D's five rows. (1) The slice file's 507 rows, 1e-12: module 2.22e-16. (2) The module's fit against the record of the native fit, 1e-8: 7.45e-11 at the 81 quotes, 4.60e-11 at the 9 points between expiries. (3) Every native build against the record, 1e-8: 9.68e-11 and 8.06e-11 on g++ 15.2 and clang 22.1, and CI's Linux gcc, clang and asan + ubsan builds pass. (4) Repricing the 81 quotes, 0.02: 0.0134892, module and native alike. (5) The butterfly and calendar known answers, 1e-9: module 3.23e-13 and 5.15e-13, every verdict exact. The five numbers, printed and not held, differ by at most 1.40e-8 between builds | `tests.txt` §6, §3 |
| The timings are recorded as one machine's on one date | **Pass.** `ARCHITECTURE.md` §7: nine entry points, taken 2026-12-12 on a Ryzen 7 3800X under Windows 11 Pro 10.0.26300 with g++ 15.2.0 at `-O3`, by T5's method: three processes of 25 rounds, pinned, at high priority. The module's two redraws are recorded in the pack and not claimed in the document | `timing.txt` §1–§7; `ARCHITECTURE.md` §7 |

Also held:

- **Every v1 test passes, and from the second commit on no line an existing case prints
  changes.** That covers 206 cases at `11ae702`, on both compilers (`tests.txt` §1, §2).
- **The library is unchanged.** `git diff 11ae702 50ba9cb -- include src` is empty, and the ten
  library objects are byte-identical at `-O3` (`build.txt` §3).
- **The notices are unchanged.** The shipped module links nothing `THIRD-PARTY-NOTICES.md` does
  not name, re-derived by relinking with the linker's trace (`build.txt` §6).
- **The module is 420,974 bytes, against a budget of 500,000** (main's was 214,865). With
  exception catching off it would be 351,577 (`build.txt` §4).
- **CI** passed all six jobs on every push. On `50ba9cb`, the last commit with code, that is
  run 49033201307 (`build.txt` §5).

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

## Found and not fixed

- **The module doubled in size**, from 214,865 to 420,974 bytes. By the archive members it now
  takes, the growth is iostream and locale, which `src/svi_surface.cpp`'s one
  `std::ostringstream` brings in (it writes a double into a refusal's message). It is within
  the budget, and changing the library was outside this milestone (`build.txt` §6).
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
  `af1b934`, T7) are on this machine. They are not this session's and were left alone. This
  session's review left nothing behind.

## Links

- [build.txt](build.txt): the builds, the module's size and sums, CI, what the module links
- [tests.txt](tests.txt): the native suite before and after, section F, the record, Python,
  the smoke test, section D's rows
- [timing.txt](timing.txt): the native table and the module's redraws
- [diff.txt](diff.txt): every file changed, by commit
- [review.md](review.md): the review and its closure
- [claims.md](claims.md): every claim 1.2.0 added to or changed in the documents
- `docs/briefs/T9-binding.md`: the brief
