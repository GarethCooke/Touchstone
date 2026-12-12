# T9 — the surface bound for the browser, and 1.2.0 — brief

For Claude Code in `Touchstone`, Opus 5.5, effort high, ultracode off, one session. Written
2026-12-12 by the session orchestrating v2 (claude-fable-5-2), against `main` at `11ae702`.

## Why

T9 is ROADMAP's "Bound and released": the WebAssembly binding that demos D12 and D13 need,
timings, and release 1.2.0. T8 put the slice, the fit and the surface in the library and they
passed their tollgate; none of it is in the browser module, and the version is still 1.1.0.
This session binds them, holds the module to the native library, records the timings, puts
right one fault in how the tests print, moves the version to 1.2.0 and opens the pull request.
It pushes no tag: the owner tags after he merges, and the release is checked then.

The owner answered "T9 entry rulings" on 2026-12-12, the recommendation on all six:
`exports: A`, `runtime-error: A`, `fit-settings: A`, `agreement: A`, `timings: A`,
`message-digits: A`. What each ruled is written where it is used below, in the words he was
shown. Where this brief goes further than a ruling it says so, and those parts are yours to
improve and report.

**No number the library returns changes.** Nothing under `include/` or `src/` changes but a
comment. If the binding seems to need something the library lacks, stop and report; do not
add it. `CONSTITUTION.md`, `ROADMAP.md` and the existing golden files' bytes do not change.

## Read first (P1)

`CONSTITUTION.md` (I3, I4, I6, I17, I19, I20, P2 to P7 as amended by A14); `ROADMAP.md`, T9 and
L7; `ARCHITECTURE.md`, whole; `README.md`, whole; `docs/briefs/T3a-design-rulings.md`,
"Standing rules"; `docs/evidence/T8/summary.md`, `tollgate.md` (its §4 above all) and
`verdict.md` (defect 3 and "Unlocks"); `docs/evidence/T6/summary.md`, `signatures.md` and
`timing.txt`, for how the last additions to the binding were made, held and timed;
`docs/evidence/T5/timing.txt`, for the native timing method; `docs/briefs/third-party-notices.md`;
`wasm/`, every file; `.github/workflows/`, every file; `bench/timing.cpp`;
`include/touchstone/svi.hpp`, `svi_fit.hpp`, `svi_surface.hpp`; `tests/test_svi.cpp`;
`golden/SVI-SCHEMA.md`, `verify_svi_fit.py`, `verifier_common.py`.

## Before anything

1. `git status --short` shows this brief, untracked, and nothing else. An untracked
   `Claude outputs/` is the desktop app's: leave it alone, keep it out of every commit, and go on.
   If anything else is modified or untracked, stop and report.
2. `git fetch origin`, `git switch main`, `git merge --ff-only origin/main`.
3. `main` is `11ae70285fc55f99168723c19f7a61f32ecad15e`, or a descendant of it. A study session
   may have committed to `main` since: if `main` is a descendant,
   `git diff --stat 11ae702 HEAD` must touch nothing but `experiments/`, `docs/evidence/S12/`,
   `ROADMAP.md` and `docs/briefs/`. If it touches anything else, stop and report.
4. `git switch -c m/T9`.
5. Build and run the whole native suite as it stands, on each compiler you have, and keep the
   whole binary's output. Build the WebAssembly artifact with `wasm/build.sh`, run the smoke
   test, and keep its size report. These are the baselines every later run is compared with.

## Standing rules

- **No repeated code,** in the binding, the tests and the smoke test as in the library. A
  formula, a rule, a list or a constant is written once. The binding already writes each value
  type's JavaScript fields once, as a table read in both directions: the new types join those
  tables. A review for repeated code by an agent that did not write the change is section I.
- **The binding is translation and nothing else.** No arithmetic on the way through: not a
  sum, not a square root, not a default. A number the tutorial shows is a number the library
  computed.
- **Comments give the reasoning, not the history.** A new or changed comment names no
  milestone, tollgate, ruling, brief or date.
- **Nothing is thrown across the WebAssembly boundary** (`ARCHITECTURE.md` §6, rule 7). Every
  new export is registered and guarded as the existing ones are.
- **Every claim a document makes has a row in a claims map,** and the row's test or file holds
  what the sentence says and no more. "Any", "every" and "exactly" are claims.

## A. What the module gains

**Ruled** (`exports: A`): nine exports, each a translation of one library function, with field
names the C++ names in camelCase.

| Export | Returns | Library function |
|---|---|---|
| `forward(market, expiryYears)` | a number | `forward` |
| `logStrikeOverForward(strikes, forward)` | `k` at each strike | `log_strike_over_forward` |
| `sviSlice(slice, ks)` | six arrays as long as `ks`: total variance, slope, curvature, volatility, `g`, density | `total_variance`, `vol`, `butterfly` |
| `sviButterflyTest(slice, settings?)` | the report: least `g` and where, each stretch below zero, both wing slopes, the verdict by name | `butterfly_test` |
| `sviFit(ks, vols, expiryYears, settings?)` | the slice and the report | `fit_svi_slice` |
| `sviSurface(surface, ks, expiryYears)` | the same six arrays, at one expiry | the surface's `total_variance`, `vol`, `butterfly` |
| `sviSurfaceButterflyTest(surface, expiryYears, settings?)` | the report | the surface's `butterfly_test` |
| `sviCalendarTest(surface, settings?)` | the report, pair by pair, and the verdict by name | `calendar_test` |
| `priceFromSurface(option, market, surface)` | a number | the surface's `price` |

Also ruled: `defaults()` gains the fit's settings and the scan's; one point the library
refuses refuses the whole call, with the library's reason, as `priceAndGreeksAt` does; a
surface is handed over as `{ slices: [...] }`, the library's own shape.

**Beyond the ruling, decided here, yours to improve and report:**

- **Where the loop over `ks` lives.** In `binding.cpp`, in C++, calling the library's one-point
  functions at each `k`. No new library entry point: the library's functions validate the
  slice or the surface on every call, and at a few hundred points that cost is small (section
  E measures it). The binding's opening comment says a loop over many points "is a library
  function": bring that sentence in line with what is now true of these.
- **The shapes.** A slice is `{ a, b, rho, m, sigma, expiryYears }`. `market` for `forward` and
  `priceFromSurface` is the market without a volatility (`QuotedMarket`): `spot`, `rate`,
  `dividendYield`; a `vol` field, if given, is not read, and say whether it is refused or
  ignored and why. The six arrays are `Float64Array`s under the names `totalVariance`, `slope`,
  `curvature`, `vol`, `g`, `density`. A stretch is `{ lower, upper, lowerIsRangeEnd,
  upperIsRangeEnd }`. Verdicts cross as names, through the binding's name tables:
  `'wingTooSteep'`, `'negativeDensity'`, `'noneFound'`; `'laterWingFlatter'`, `'slicesCross'`,
  `'noneFound'`. The fit's report carries every field `SviFitReport` has, its limits as an
  object of booleans.
- **Array arguments** are read as the existing ones are: a `Float64Array` or a plain array of
  numbers, a slice of a larger array costing its own length, and `ks` and `vols` of unequal
  length refused as the existing sweeps refuse theirs.
- **An argument of the wrong shape** is a `TypeError` naming the field, as today: a surface
  whose `slices` is not an array, a slice missing a field.

## B. What the module throws when the library will not return a result

**Ruled** (`runtime-error: A`): as it is, a plain `Error` with the library's reason. The comment
is corrected and a smoke test holds it. A caller can then tell "your input was refused"
(`RangeError`) from "the library would not return this" (`Error`).

1. The opening comment of `binding.cpp`, under "Errors", says the library refuses an input by
   throwing `std::invalid_argument`. Since T8 it also throws `std::runtime_error`, for a result
   it will not return (`ARCHITECTURE.md` §4 lists the six). Say both, and what each becomes.
   `README.md`'s and `ARCHITECTURE.md`'s sentences on the same follow (section H).
2. The smoke test holds the two that a caller can reach, each as an `Error` that is not a
   `RangeError`, with the library's message: a fit whose search is cut short by a small
   evaluation budget, and the nine quotes of the native case "below a floor of zero on a, a
   best fit without a least total variance above zero is refused" at a floor of −0.05.
3. The case that makes a hundred thousand refusals of each kind and then checks the module
   still agrees with the fixtures gains this kind.

## C. The fit's settings

**Ruled** (`fit-settings: A`): bound whole, and partial like every other settings object. A
refusal reaches the caller as section B has it.

Every field of `SviFitSettings` crosses, the two lists of starting points and the search's
four numbers included, and a caller that gives some is given the library's defaults for the
rest, by the mechanism the existing settings use. `ScanSettings` likewise. `defaults()` gains
both, under names that fit its existing keys; the smoke test's case on `defaults()` holds each
new value to the header's, through the module, without the header's numbers being written
again in JavaScript where a native test already holds them.

## D. What the module is held to

**Ruled** (`agreement: A`):

| # | What | Tolerance |
|---|---|---|
| 1 | The module's volatility at each of the 507 rows of `golden/svi_slice.json` | 1e-12, the file's own |
| 2 | The module's fitted volatility at each of the market's 81 quotes, against a committed record of the native library's | 1e-8 in volatility |
| 3 | Every native build's fitted volatility against the same record | 1e-8 in volatility |
| 4 | Each quote repriced from the module's surface | 0.02 in price on a spot of 100, as native |
| 5 | The butterfly and calendar verdicts, and each stretch's ends, through the module | the native tests' known answers, to 1e-9 |

The record is one committed file of the fitted volatilities as CI's Linux build returns them,
read by the native tests and by the smoke test.

**None of this has been measured through the module.** The session that wrote this brief
cannot build it. Between two native builds it measured the fitted volatilities apart by about
3e-11 on this market, which is where 1e-8 comes from.

**The record. Beyond the ruling, decided here, yours to improve and report:**

- **What it holds.** For each of the market's four expiries, at the default settings: the five
  numbers, the report's `max_error` and `rms_error`, the limits it names, and the fitted
  volatility at each quote, with the strike and `k` it was read at. And the joined surface's
  volatility between expiries, at 136, 273 and 547 days and `k` of −0.3, 0 and 0.25. Doubles
  written so that they read back as the same doubles.
- **Who writes it.** The test executable, on request and not in an ordinary run, so that the
  JSON reader stays where I19 keeps it. How it is asked is yours.
- **Whose bytes are committed.** CI's gcc job on Linux runs that request and uploads what it
  wrote as an artifact, on every push. Commit those bytes, as the Linux bytes of the reference
  files were committed. The file says which compiler wrote it. No step requires a later build
  to write the same bytes: the fit is a search's stopping point, and I6 asks for agreement to a
  stated tolerance, never to the bit.
- **Row 3.** A native case holds every build's fitted volatility at every quote, and the
  joined surface's nine, within 1e-8 of the record, and prints the largest difference in the
  five numbers without asserting it.
- **Its place in `golden/`.** A name in the manner of the files there; a section in
  `SVI-SCHEMA.md` that says plainly this file is the library's own answer and not an oracle's;
  a row in `golden/README.md`; and its consistency held by Python without QuantLib, through
  the checks `verify_svi_fit.py` already has and not a copy of them: each recorded volatility
  re-derived from its recorded slice, within 0.001 of its quote and within 1e-4 of QuantLib's
  fit. CI's golden job runs it.
- **The transcription's six-digit numbers** in `recorded_landings` stay: they are an
  independent calculation's, and the record is not.

**Rows 1, 2, 4 and 5 are the smoke test's,** through the new exports only: the forward from
`forward`, each `k` from `logStrikeOverForward`, each fit from `sviFit`, each volatility from
`sviSlice` or `sviSurface`, each price from `priceFromSurface`. Also through the module: the
fit within 0.001 of every quote and 1e-4 of QuantLib's fit, as the native fit is held.

**Row 5's known answers are in `tests/test_svi.cpp` today.** The smoke test must not write them
a second time. Whatever both need moves to one committed file that both read; say what you
moved and where. The surfaces built to fail, their expected stretches and verdicts, and the
join's nine known answers are the ones meant.

**More that the smoke test holds:** `sviSurface` at a slice's expiry is `sviSlice` of that slice,
exactly; a surface of one slice; an expiry outside the surface refused as a `RangeError` naming
the range; `sviSlice` with one `k` the library refuses, refused whole; partial settings; a
slice of a larger array handed over as itself; a getter that throws on a new argument reaching
the caller as itself.

## E. Timings

**Ruled** (`timings: A`): `ARCHITECTURE.md` §7's whole table is taken again on one new date on
the owner's machine, with rows added for the fit, the two tests and the price from a surface.
The module's timings stay in the pack: a D12 redraw (one slice at 401 points and its test) and
a D13 redraw (four fits, four butterfly tests, the calendar test). Stop and report if the D12
redraw is over 16 ms or the D13 redraw over 200 ms in Node.

1. **`bench/timing.cpp`** gains `fit_svi_slice`, `butterfly_test` of a slice, `calendar_test` of
   a surface of four slices, and the surface's `price`, each at its defaults. `bench` links the
   library and nothing else, so it reads no file: it forms its own inputs and its opening
   comment says what they are. For the fit, quotes that are an exact slice sampled across the
   market's range is what the session expects; say what you chose.
2. **The table.** All rows, old and new, in one sitting, by the method
   `docs/evidence/T5/timing.txt` records, on this machine. §7's text gives the new date, the
   compiler and the method as it gives them now. If another session is working on this machine
   while you measure, say so beside the numbers.
3. **`wasm/timing.mjs`** gains the two redraws, each as the calls a demo would make: D12,
   `sviSlice` of one slice at 401 values of `k` and `sviButterflyTest` of it; D13, `sviFit` of
   each of the market's four expiries, `sviSurfaceButterflyTest` at each, and `sviCalendarTest`.
   Median of nine after one untimed run, as its other figures are.
4. **The thresholds are on the medians, in Node, on this machine.** Over either, stop and
   report the figures: do not tune, and do not change what is timed.
5. `docs/evidence/T9/timing.txt` has both programs' whole output, the machine, Node's version
   and the date. `ARCHITECTURE.md` goes on claiming none of the module's numbers.

For scale only, natively on the session's cloud machine, `-O3`: the fit 1.3 to 2.9 ms an
expiry; `butterfly_test` of a slice 0.05 ms; `calendar_test` of four slices 0.20 ms.

## F. Test messages whose digits depend on what ran before

**Ruled** (`message-digits: A`): put right, in a commit of its own. Each message formats its own
figures, so a line prints the same whichever cases ran before it. The pack records the lines
before and after. No assertion and no library code changes.

`docs/evidence/T8/tollgate.md` §4 has the finding: doctest builds every `MESSAGE` in one stream
it never resets; fourteen messages in seven test files stream `std::setprecision` straight into
it, which stays set, and `std::scientific` or `std::fixed`, which doctest prints as `{?}`.

1. Each of the fourteen builds its text in a stream of its own, as most messages in the suite
   already do, and hands `MESSAGE` the finished text. Look for any other manipulator streamed
   straight into a `MESSAGE`, `INFO` or `CAPTURE`, in every test file, and treat it the same.
2. **This is the first commit,** before anything else changes, so that it can be compared alone.
   Before and after: the whole binary's output, and each suite run by itself. After, every line
   a suite prints alone is the line the whole binary prints. The pack lists every line that
   changed, old and new, on each compiler.
3. Every assertion that passed still passes, and the counts of cases and assertions do not
   change.
4. **Figures quoted elsewhere.** `ARCHITECTURE.md`, the claims maps and the README quote some
   printed figures ("1.12 ulps" is one the finding names). Where a quoted figure's digits
   change, the quoting sentence or row follows, in this commit, and the pack says which.
   Evidence packs of earlier milestones are records of what was printed then: do not edit them.

From the second commit on, every line an existing case prints is unchanged, and the audit will
compare the whole binary's output to hold that.

## G. The version, the notices and the release's files

1. `CMakeLists.txt`: 1.2.0. The module's `version` and the smoke test's check follow by
   themselves; confirm they do.
2. **`THIRD-PARTY-NOTICES.md`.** New code can link parts of the toolchain's libraries the old
   build did not. Work out again, from this session's own build and not from memory, which of
   Emscripten's runtime and system libraries the shipped module links, by the method
   `docs/briefs/third-party-notices.md` used, and record what you ran and what it showed. If
   the list is the file's, the file does not change. If the build links anything the file does
   not name, stop and report: a licence is read at source by the owner's session, not added
   here.
3. **The release attaches what it attaches today,** five files. `release.yml` and the list in
   `wasm.yml` do not change. The generated market reaches the tutorial by its copy from the
   tagged commit, not from the release.
4. **The size.** Report the artifact's size beside `main`'s (214,865 bytes) and against the
   budget of 500,000, with and without exception catching.
5. **No tag.** The owner tags `v1.2.0` on the merge commit after he merges.

## H. The documents

Write in each document's own manner; the content is below, the sentences are yours.

**`ARCHITECTURE.md`:**

- **Status and §1.** The document describes Touchstone 1.2.0. The sentences T8 wrote about a
  surface "in the repository and not in a release" go. The surface's claims stay mapped in
  `docs/evidence/T8/claims.md`; what this milestone adds or changes is mapped in
  `docs/evidence/T9/claims.md`.
- **§2, §3.** The counts and the layout, recounted from the tree: `golden/`'s files, ctest
  entries, the smoke test's cases.
- **§4 and §5.** The binding's new exports, with what each returns; that the loop over many `k`
  is the binding's and the arithmetic the library's; the errors, both kinds.
- **§6.** Rule 7's "Held by" follows the smoke test as it now is.
- **§7.** Section E.
- **§8.** One decision with its reason: the module is held to a record of the native library's
  own fit, at a tolerance and not to the bit, and why a record is needed at all.
- **§9.** Whatever T8 wrote there about the module not carrying the surface goes. It still
  claims none of the module's timings.
- **§10.1.** T9's row, with what it added and no date: the date is written when T9 passes,
  which is after the release.
- **§11.** One row, with the day you write it.

**`README.md`:** "The surface is not yet in the WebAssembly module" goes; the opening
description and "The WebAssembly side" say what the module now carries and how it refuses; the
commands still run as written. T9's row in the status table is written when T9 passes, not here.

**`wasm/binding.cpp`'s opening comment:** what the module carries beyond the tutorial's
interface now includes the surface; the two sentences sections A and B name.

**`docs/evidence/T9/claims.md`:** in the form of T8's, numbered on from T8's last row (259),
every claim added or changed, each against the test or file that holds it, and each earlier row
it replaces named.

## I. The review

When everything is written and green: a review by an agent that did not write the change, given
the diff and these questions. Is anything here a second copy of something else, in the binding,
the smoke test, the native tests, the Python or the documents' numbers? Does the binding do any
arithmetic, supply any default of its own, or refuse anything the library does not? Does every
new export refuse a wrong shape as a `TypeError` and a wrong value as the library's own
`RangeError`? Does every sentence added to a document have a row, and does the row's test hold
it? It tests the binding by mutation against the smoke test, on a build of its own, with at
least: two of the six arrays swapped; `rho` and `sigma` read in each other's place; a verdict's
name wrong; a setting read and not passed on; the surface's expiry passed to the wrong argument;
the record's tolerance loosened a thousandfold with one fitted volatility moved by 1e-7. Its
findings and how each was closed go in `docs/evidence/T9/review.md`. Leave no worktree behind.

## The evidence pack

`docs/evidence/T9/` (P5, P7, A14):

- `summary.md`, with the work order at its top (P3) and the log in P7's form: ROADMAP's three
  exit criteria as a checklist. "The release's files, downloaded, pass the smoke test" cannot
  be proved before there is a release: say so in its row, give what stands in for it until then
  (CI's `downloaded` job, and the smoke test on CI's own build), and leave the row for the
  owner's session to complete after the tag.
- `build.txt`, `tests.txt` (the native suite before and after on each compiler; section F's
  comparison; the smoke test before and after; each of section D's five rows with its measured
  worst case), `timing.txt`, `diff.txt` against the commit you branched from, `review.md`,
  `claims.md`.

## The commits

Commit as the work divides; these are the least, in this order, with their messages. Put in
what you found where a body would be untrue otherwise.

1. Section F alone:

```
Tests: each message formats its own figures

doctest builds every MESSAGE in one stream it never resets. Fourteen
messages streamed std::setprecision into it, which stayed set for every
later message, and std::scientific or std::fixed, which it printed as
{?}. Each now builds its text in a stream of its own, so a line prints
the same whichever cases ran before it. No assertion changes.
```

2. The record, with this brief, unedited, as `docs/briefs/T9-binding.md`:

```
SVI fit: a record of the library's own fit of the generated market

The fitted volatilities at the market's 81 quotes and the joined
surface's between expiries, as CI's Linux build returns them, committed.
Every native build is held to it within 1e-8 in volatility, and the
WebAssembly module will be. It is the library's own answer and not an
oracle's; its consistency is held in Python against the quotes and
QuantLib's fit.

docs/briefs/T9-binding.md is the brief.
```

3. The binding and its smoke tests:

```
WebAssembly: the volatility surface, bound

Nine exports: the forward and k; a slice's six arrays at many k; its
butterfly test; the fit, with its settings whole; a surface's six arrays
at one expiry, its butterfly test and its calendar test; a vanilla's
price from a surface. Translation only. A result the library will not
return reaches the caller as an Error, an input it will not accept as a
RangeError. The smoke test holds the module to the slice's reference
file, to the record of the native fit within 1e-8, to the quotes'
prices, and to the native tests' known answers.
```

4. The timings:

```
Timings: the surface's entry points, natively and through the module
```

5. The version and the documents:

```
Touchstone 1.2.0: the volatility surface, in the library and the module

CMakeLists.txt, ARCHITECTURE and README brought to 1.2.0, with every
added or changed claim mapped in docs/evidence/T9/claims.md.
```

6. The review's closure, if it changed anything, with a subject that says what.

7. The pack:

```
T9: the evidence pack
```

## Finish

Push `m/T9`. CI's six jobs on the last commit must all pass. Open a pull request from `m/T9`
into `main`, titled `T9: bound and released`, its body the exit checklist from `summary.md` and
a link to it. Do not merge it. Do not tag.

Report, in this order:

1. The commit you branched from, the branch's head, each new commit's hash and subject, and the
   pull request's address.
2. Section D's five rows with your measured worst case, on each native compiler and through the
   module, and the largest difference in the five numbers between builds.
3. Section E: both redraws' medians against their thresholds, and §7's table as it now stands.
4. Section F: how many lines changed, and three of them, old and new.
5. Each export's signature as you built it, where it differs from section A, and every name
   you chose.
6. The record: its name, how the test executable is asked for it, the CI run its bytes came
   from, and what moved into a file the smoke test and the native tests share.
7. Section G: what you ran to work out what the build links and what it showed; the artifact's
   size both ways.
8. The review's findings and how each was closed.
9. CI's run with each job's result.
10. Anything else you decided that this brief did not, and anything found and not fixed.

## Stop and report, without working around it

- A tolerance of section D that fails after you are sure the code is right. Report the
  measured number; do not loosen it.
- Either threshold of section E exceeded.
- Anything that would change a number the library returns, or a line under `include/` or
  `src/` other than a comment.
- From the second commit on, any line an existing case prints that changes.
- The build linking a library `THIRD-PARTY-NOTICES.md` does not name.
- Anything that would need a change to `CONSTITUTION.md`, `ROADMAP.md`, `release.yml`, the
  files a release attaches, or an existing golden file's bytes.
- A sentence a document needs that you could only write by claiming more than a test holds.
