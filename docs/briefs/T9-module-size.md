# T9 — the module's size: a number in a refusal, written without a stream — brief

For Claude Code in `Touchstone`, Opus 5.5, effort high, ultracode off, one session. Written
2026-12-13 by the session orchestrating v2 (claude-fable-5-2), against `m/T9` at `5177c3b`.

## Why

T9's session bound the surface, and the module came out at 420,974 bytes against `main`'s
214,865. Its pack found the cause (`docs/evidence/T9/build.txt` §6): `number()` in
`src/svi_surface.cpp` writes a double into a refusal's message through a `std::ostringstream`,
the library's only one, and that brings libc++'s `ios` and `locale` and 71 more members of libc
into the link. `docs/briefs/T9-binding.md` forbade any change under `src/`, so the session
reported it and left it, which was right.

The audit of `5177c3b` found nothing else to change. The owner ruled on 2026-12-13, by dialog:
**this is put right before 1.2.0 is merged and tagged.** This brief lifts that bar for one
function, holds its text before changing it, measures the module again, and takes the timings
again so that the library timed is the library released. The pull request stays open. It is
not merged and nothing is tagged.

**What may change under `src/`:** `number()` in `src/svi_surface.cpp`, and the `#include`
lines that function alone needed or now needs. Nothing else under `include/` or `src/`.
**No number the library returns changes, and no character of any message changes.**
`CONSTITUTION.md`, `ROADMAP.md`, `release.yml`, the files a release attaches, the version, the
budget in `wasm/build.sh` and every golden file's bytes but `golden/svi-known-answers.json`
(new on this branch) do not change. `golden/svi_fit_touchstone.json`'s bytes do not change: the
fit is not touched.

## Read first (P1)

`docs/evidence/T9/summary.md`, `build.txt` (§4, §6), `timing.txt` (§1 to §3, §7), `claims.md`
and `review.md`; `docs/briefs/T9-binding.md`, "Standing rules" and sections E, G and I, which
still bind; `CONSTITUTION.md` (P3, P5, P7 as amended by A14); `src/svi_surface.cpp`;
the case of `tests/test_svi.cpp` that holds the surface's refusals; the smoke test's test of
the surface's refusals; `golden/svi-known-answers.json` and its section of `golden/SVI-SCHEMA.md`;
`ARCHITECTURE.md` §7, §8 and §11.

## Before anything

1. `git status --short` shows this brief, untracked, and nothing else. An untracked
   `Claude outputs/` or `.claude/` is the desktop app's: leave it alone, keep it out of every
   commit, and go on. If anything else is modified or untracked, stop and report.
2. `git fetch origin`. You are on `m/T9` at `5177c3ba9e4967038666d6e809a71f3b77ca9fe2`, and
   `origin/m/T9` is the same commit. If not, stop and report.
3. Build and run the whole native suite on each compiler you have, and keep the whole binary's
   output. Build the WebAssembly artifact with `wasm/build.sh`, keep its size report and both
   files' sums, run the smoke test and keep its output. Run the link again with the linker's
   trace, as `build.txt` §6 did, and keep the list of archive members. These are the baselines.

## Standing rules

`docs/briefs/T9-binding.md`'s three: no repeated code; the binding is translation and nothing
else; a comment gives the reasoning and names no milestone, tollgate, ruling, brief or date.

## A. The text is held first

`number()` is used by two refusals: an expiry outside the surface's range, which carries three
numbers, and slices whose expiries do not ascend, which carries two. What it returns today is
what a stream at `std::setprecision(17)` in its default format writes, which the standard
defines as C's `%.17g`. The tests hold it only at 0.5, 0.75 and 1, which any format writes
alike.

1. **Hold the whole text of both refusals at values that tell formats apart.** At least: a
   value that needs all seventeen digits (0.1 is written `0.10000000000000001`); one the
   format writes with an exponent; and a negative one, in the refusal that can carry one.
2. **Natively and through the module.** The module formats with another C library than any
   native build, so its text is held too, by the smoke test, at the same cases.
3. **The cases and the text they expect are written once.** Both suites already read
   `golden/svi-known-answers.json`; that is the natural home, and a better one is yours to
   choose and report. If the file gains them, its section of `golden/SVI-SCHEMA.md`, its row
   in `golden/README.md` and the claims row that describes it (294) follow.
4. **This is the first commit, and it changes no line of the library.** The checks pass on the
   library as it stands: on each native compiler, and through the module built from this
   commit. That is the proof the text does not change: the same checks, unedited, pass after
   section B.

For scale, on the orchestrating session's machine (g++ 13.3, glibc): a stream at
`std::setprecision(17)` and `std::snprintf` with `%.17g` wrote the same characters for
25 million doubles, 20 million of them random bit patterns, and for zero, both signs of the
largest, the smallest normal and the smallest subnormal. The longest text was 24 characters.

## B. The function

`number()` forms its text without a stream. Afterwards nothing under `src/` or `include/`
includes `<sstream>`, `<iomanip>`, `<iostream>`, `<ostream>`, `<istream>`, `<fstream>` or
`<locale>`; say what the search showed.

The code is yours. What is known:

- `std::to_string` of a double is already used across `src/`, so C's formatting of a double is
  in `main`'s module already. `std::snprintf` with `%.17g` should therefore add next to
  nothing. `std::to_chars` with a precision does not consult a locale, but libc++ carries
  large tables for it: measure before choosing it, and report what each candidate you built
  weighed.
- The stream wrote by the C++ global locale; `std::snprintf` writes by the C locale, as
  `std::to_string` elsewhere in `src/` already does. The library sets neither. If the text
  depends on something the caller can change, the function's comment says so.
- If there is a buffer, its length is the longest text the format can write, shown and not
  guessed.
- The function's comment says why there is no stream, as reasoning.

Section A's checks pass, unedited. Every line an existing case prints is unchanged, on each
compiler, and the counts of cases and assertions are section A's.

## C. The module, measured again

1. `wasm/build.sh`, both ways. The smoke test passes whole.
2. The link's trace again. **libc++ contributes no `ios`, `ios.instantiations` or `locale`
   member.** If it still does, find what takes them, report it, and stop: do not go looking
   for a second change to make.
3. `THIRD-PARTY-NOTICES.md`, worked out again from this build by the same method. If the build
   links nothing the file does not name, the file does not change. Otherwise stop and report.
4. Report the sizes as a table: `main` (`11ae702`), `5177c3b` and this head; catching on and
   off; `.wasm`, `.mjs`, total, and the total at `gzip -9`.

## D. The timings, taken again

The library timed is to be the library released.

1. The native table, whole, by `timing.txt`'s own method: three processes, pinned, 25 rounds,
   nothing else building or testing on the machine. One sitting, one date.
2. The surface's two redraws through the new module with `wasm/timing.mjs`. The thresholds
   stand, on the medians: 16 ms for D12's redraw and 200 ms for D13's. Over either, stop and
   report.
3. `docs/evidence/T9/timing.txt` becomes the record of this taking. Its comparison of the
   library's object files with `main`'s is made again and says what it finds.
4. `ARCHITECTURE.md` §7: the date, the table, and a true sentence in place of "the library
   timed is main's, object file for object file".

## E. The documents and the pack

- **`ARCHITECTURE.md`.** §7 as above. §8 gains one decision with its reason and its measured
  figures: a number goes into a message without a stream, and what a stream cost the module.
  §11 gains a row. Anything else the change makes untrue follows; nothing else changes.
- **`README.md`.** Only what the change makes untrue.
- **`docs/evidence/T9/claims.md`.** Rows numbered on from 294 for every claim added or changed,
  each against the test or file that holds it, with the row it replaces named (276 to 278 at
  the least).
- **`docs/evidence/T9/summary.md`.** This session's entry at its top in P7's form, with the
  work order (P3) naming this brief and its SHA-256. The first session's entry is a record of
  that session and stays as written. The standing parts — the exit checklist, what changed,
  found and not fixed — say what is true at this head: the library is no longer unchanged from
  `main`, and the summary says exactly what differs and what holds it; the module's size is the
  new one; the doubled size leaves "found and not fixed".
- **`build.txt`, `tests.txt`, `diff.txt`** at the pack's root are the close's: brought to this
  head. `tests.txt` shows section A's checks passing before and after section B, on each
  compiler and through the module.
- **`review.md`.** Section F's review, added below the first.

## F. The review

By an agent that did not write the change, given the diff from `5177c3b` and these questions.
Is the text the same for every finite double, and not only the ones tested? It answers from
the two formats' definitions, and by a sweep on a build of its own that runs the old function
and the new side by side, not committed. Is the buffer long enough for every double? Is
anything here a second copy of something else? Does every sentence added to a document have a
row, and does the row's test hold it? It tests section A's checks by mutation: sixteen digits
in place of seventeen; `%.17f`; `%.17e`; each must fail natively and through the module. Its
findings and how each was closed go in `review.md`. Leave no worktree behind.

## The commits

These are the least, in this order. Put in what you found where a body would be untrue
otherwise.

1. Section A alone:

```
Tests: the numbers in the surface's refusals, held to their whole text
```

2. Section B alone:

```
Surface: a refusal's number written without a stream

A std::ostringstream in one message helper brought iostream and locale
into the WebAssembly module. The text is unchanged.
```

3. The timings:

```
Timings: taken again on the library as released
```

4. The documents:

```
Documents: the module's size, and the timings as retaken
```

5. The review's closure, if it changed anything, with a subject that says what.

6. The pack:

```
T9: the evidence pack, brought to the close
```

## Finish

Push `m/T9`. CI's six jobs on the last commit must all pass. CI's gcc job still writes
`golden/svi_fit_touchstone.json` byte for byte: say how you checked. Pull request 16 follows the
branch; bring its body's checklist up to date if a line of it changed. Do not merge it. Do not
tag.

Report, in this order:

1. The commit you started from, the branch's head, and each new commit's hash and subject.
2. Section A: the cases, where their expected text lives, and the runs that show the same
   checks passing before and after section B, on each compiler and through the module.
3. Section B: how the function forms its text now, each candidate you measured and its
   weight, and what the text depends on.
4. Section C: the table of sizes; the archive members, before and after; the notices.
5. Section D: the native table as it now stands, both redraws against their thresholds, and
   what the comparison of object files with `main`'s found.
6. The review's findings and how each was closed.
7. CI's run with each job's result.
8. Anything you decided that this brief did not, and anything found and not fixed.

## Stop and report, without working around it

- A character of any message changing: section A's checks failing after section B, or any line
  an existing case prints changing.
- Any line under `include/` or `src/` that would need to change, other than `number()` and its
  includes.
- libc++'s `ios` or `locale` still in the link after section B.
- Either threshold of section D exceeded.
- The build linking a library `THIRD-PARTY-NOTICES.md` does not name.
- Anything that would need a change to `CONSTITUTION.md`, `ROADMAP.md`, `release.yml`, the
  files a release attaches, the version, the budget, or a golden file's bytes other than
  `golden/svi-known-answers.json`'s.
- A sentence a document needs that you could only write by claiming more than a test holds.
