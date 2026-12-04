# The random-number specification and the comments, after the TypeScript — brief

For Claude Code in `Touchstone`, Sonnet 5.5, effort low, ultracode off, one session. Written
2026-12-03 by the session running L6 (claude-fable-5-2), against `main` at `367fa48`.

## Why

L5 removed the tutorial's TypeScript numerics: since `v1.1.0` every demo runs on this
library's WebAssembly build (I15). That left `docs/rng.md`, which I16 freezes, saying three
things that are no longer true, and `golden/README.md` and several comments speaking in the
present tense of a TypeScript implementation that is gone.

The owner ruled on 2026-11-30, on the page "L6 entry rulings": `rng-spec: A`, the
specification is reworded as amendment A16, with the exact lines put to him first; and
`library-comments: A`, the present-tense comments are put in the past, with no change of
behaviour, no release, and `ARCHITECTURE.md` untouched. He ruled the lines on 2026-12-03, on
the page "L6 library wording": `spec-opening: A`, `spec-known-answers: A`,
`spec-tolerance: A`, `golden-readme: A`, `a16: A`. Edits 1 to 6 below are those lines, word
for word; only where a line breaks is the session's.

Nothing the library returns changes. No number, algorithm, constant or fixture changes.

## Before anything

This brief is `docs/briefs/rng-spec-after-typescript.md`, untracked in the folder. The folder
was on `fix/normal-known-answers`, a branch that is merged, with local `main` behind.

1. `git status`: nothing modified and nothing staged. This brief is the only untracked file.
   If not, stop and report.
2. `git fetch origin`, `git switch main`, `git merge --ff-only origin/main`. `git log -1` must
   be `367fa48` ("Merge pull request #11 from GarethCooke/fix/normal-known-answers"). If it is
   not, stop and report.
3. `git switch -c fix/rng-spec-after-typescript`.

## The sixteen edits

Each is an exact replacement. If a Replace block is not found exactly once in its file, stop
and report. The sixteen, applied to `main` at `367fa48`, are the tree the session built and
tested. Line numbers are at `367fa48`.

### 1. `docs/rng.md`, the opening, lines 3 to 5 (`spec-opening: A`)

Replace:

```
Frozen by constitution I16. This document is the specification; `src/demos/rng.ts` is
the TypeScript implementation and Touchstone's C++ port must reproduce it. Changing
anything here is an amendment, and it invalidates every fixture downstream.
```

With:

```
Frozen by constitution I16. This document is the specification, and Touchstone's C++,
`include/touchstone/rng.hpp`, is the implementation. The first implementation was the
tutorial's TypeScript module, `src/demos/rng.ts` in `touchstone-learn`: it wrote the
known-answer fixture at L0, and was retired when the tutorial's demos moved onto the
library's WebAssembly build at v1.1.0. Changing anything here is an amendment, and it
invalidates every fixture downstream.
```

### 2. `docs/rng.md`, section 5, "Known answers", lines 153 to 159 (`spec-known-answers: A`)

Replace:

```
`src/demos/__fixtures__/rng-known-answers.json` holds the first ten uniforms and the
first ten normals for seeds **1**, **42** and **2147483647** (2³¹ − 1). `npm test`
checks the TypeScript against it exactly; Touchstone copies the same file and its C++
tests check against it to tolerance.

Regenerate with `npm run fixture:rng`. Doing so is an amendment, not maintenance — the
fixture is what the two implementations agree *on*.
```

With:

```
`rng-known-answers.json` holds the first ten uniforms and the first ten normals for seeds
**1**, **42** and **2147483647** (2³¹ − 1). It is `golden/rng-known-answers.json` in
`touchstone` and, byte for byte, `src/demos/__fixtures__/rng-known-answers.json` in
`touchstone-learn`. Touchstone's C++ tests check against it to tolerance, and the
tutorial's `npm test` checks the library's WebAssembly build against it.

The fixture is not regenerated. The TypeScript implementation wrote it at L0, and no
script writes it now. Replacing it is an amendment, not maintenance — the fixture is what
every build of the generator agrees *on*.
```

### 3. `docs/rng.md`, section 6, "Tolerance", lines 169 to 171 (`spec-tolerance: A`)

Replace:

```
The tolerance for cross-language agreement on normals is **1e-12 absolute**. The
TypeScript implementation is checked against the fixture exactly, since it is the
implementation the fixture was generated from.
```

With:

```
The tolerance for cross-language agreement on normals is **1e-12 absolute**. The
TypeScript implementation was checked against the fixture exactly until it was retired,
since it is the implementation the fixture was generated from.
```

### 4. `golden/README.md`, the table's row for `paths-known-answers.json`: its second and third cells (`golden-readme: A`)

Replace:

```
| `paths-known-answers.json` | Generated here by `generate_paths.py`: `docs/rng.md` and the site's `paths.ts`, transcribed into plain Python independently of the C++, checked against `rng-known-answers.json` before it writes | `tests/test_paths.cpp`; the site takes it at L5 |
```

With:

```
| `paths-known-answers.json` | Generated here by `generate_paths.py`: `docs/rng.md` and the path sampling of the tutorial's `paths.ts`, which was retired at v1.1.0, transcribed into plain Python independently of the C++, checked against `rng-known-answers.json` before it writes | `tests/test_paths.cpp`; the tutorial's tests, since L5 |
```

### 5. `golden/README.md`, the paragraph on regenerating, lines 47 to 51 (`golden-readme: A`)

Replace:

```
The fixture is not regenerated here and there is no generator for it in this repository.
Regenerating it is `npm run fixture:rng` in `touchstone-learn`, and `docs/rng.md` §5 is
explicit that doing so is an amendment rather than maintenance — the fixture is what the two
implementations agree *on*, so a fixture regenerated to match a changed implementation proves
nothing. `tests/test_rng.cpp` therefore reads this file and never writes it, and checks the
```

With:

```
The fixture is not regenerated, and no generator for it exists in either repository: the
TypeScript implementation that wrote it was retired at v1.1.0. `docs/rng.md` §5 is explicit
that replacing it is an amendment rather than maintenance — the fixture is what every build
of the generator agrees *on*, so a fixture regenerated to match a changed implementation proves
nothing. `tests/test_rng.cpp` therefore reads this file and never writes it, and checks the
```

### 6. `CONSTITUTION.md`, section 8, the amendment log: A16 added after A15 (`a16: A`)

Replace:

```
  supply briefs · reason: every batch of L5 ran from such a brief, and P3 named one
  exception, L0's · authority: tollgate L5, ruled by the owner 2026-11-28.
```

With:

```
  supply briefs · reason: every batch of L5 ran from such a brief, and P3 named one
  exception, L0's · authority: tollgate L5, ruled by the owner 2026-11-28.
- **A16** · 2026-11-30 · I16 · `docs/rng.md` named `src/demos/rng.ts` as the TypeScript
  implementation, said `npm test` checks the TypeScript against the fixture, and gave
  `npm run fixture:rng` to regenerate it → the specification names Touchstone's C++ as the
  implementation, records that the TypeScript module wrote the fixture at L0 and was retired
  at v1.1.0, and says the fixture is not regenerated; no algorithm, constant, number or
  fixture changes · reason: L5 removed the tutorial's TypeScript numerics (I15), which left
  three statements of a frozen document untrue · authority: owner, L6 entry rulings,
  2026-11-30.
```

### 7. `include/touchstone/rng.hpp`, the file comment, lines 6 to 8. Three lines for three, so no line below moves

Replace:

```cpp
// separate thing that happens to agree. `src/demos/rng.ts` in `touchstone-learn`
// is the other implementation; `golden/rng-known-answers.json` is what proves
// the two agree, and `docs/rng.md` is the specification both were written from.
```

With:

```cpp
// separate thing that happens to agree. `src/demos/rng.ts` in `touchstone-learn`
// was the other implementation until v1.1.0; it wrote the fixture this one is
// held to, `golden/rng-known-answers.json`. `docs/rng.md` specifies both.
```

### 8. `include/touchstone/rng.hpp`, the comment on the generator, line 53: one word

Replace:

```cpp
/// TypeScript has to reach for `Math.imul` to get.
```

With:

```cpp
/// TypeScript had to reach for `Math.imul` to get.
```

### 9. `include/touchstone/normal.hpp`, the comment on `as241_horner`, lines 43 and 44: two words

Replace:

```cpp
/// part of what makes the C++ and the TypeScript agree: a different association
/// of the same sum is a different rounding, and this is the one they share.
```

With:

```cpp
/// part of what made the C++ and the TypeScript agree: a different association
/// of the same sum is a different rounding, and this is the one they shared.
```

### 10. `include/touchstone/normal.hpp`, the comment on `norm_inv`, lines 60 and 61

Replace:

```cpp
/// only library functions it reaches for are `sqrt` and `log`; the C++, the
/// TypeScript and the Python then land on the same value to within a few ulps.
```

With:

```cpp
/// only library functions it reaches for are `sqrt` and `log`; the C++, the
/// Python and the fixture's TypeScript land on the same value within a few ulps.
```

### 11. `include/touchstone/normal.hpp`, the comment on `norm_inv`, lines 80 to 82. Three lines for three

Replace:

```cpp
///     not rejected, because the TypeScript does not reject it and a check the
///     two implementations did not share would be a divergence the fixture
///     cannot see. Both return a NaN: `1 - p` is zero or negative, so
```

With:

```cpp
///     not rejected, because the TypeScript did not reject it and a check the
///     two implementations did not share would have been a divergence the
///     fixture could not see. It returns a NaN: `1 - p` is zero or negative, so
```

### 12. `tests/test_rng.cpp`, the comment above the two `isnan` checks, lines 349 to 351

Replace:

```cpp
        // Above the domain, which is [0, 1). Not rejected: the TypeScript does
        // not reject it either, and a check the two implementations did not
        // share would be a divergence the fixture cannot see. What happens is
```

With:

```cpp
        // Above the domain, which is [0, 1). Not rejected: the TypeScript did
        // not reject it either, and a check the two implementations did not
        // share would have been a divergence the fixture could not see. What happens is
```

### 13. `tests/test_paths.cpp`, the file comment, line 5

Replace:

```cpp
// from `docs/rng.md` and the site's `paths.ts`, transcribed independently of
```

With:

```cpp
// from `docs/rng.md` and the tutorial's former `paths.ts`, transcribed independently of
```

### 14. `wasm/binding.cpp`, the comment on errors, line 35: one word

Replace:

```cpp
// rejects, which is what the tutorial's TypeScript throws for the same inputs; a
```

With:

```cpp
// rejects, which is what the tutorial's TypeScript threw for the same inputs; a
```

### 15. `golden/generate_paths.py`, the docstring, lines 3 to 8

Replace:

```python
The library's path API (``include/touchstone/paths.hpp``) replaces the TypeScript path
sampling the tutorial's demos run on today (``touchstone-learn/src/demos/paths.ts``), and the
two must draw the same paths from the same seed. This script is the fixture that says what
"the same" means: an independent transcription of ``docs/rng.md`` and of ``paths.ts``,
written in plain Python from those two documents and not from the C++, run over a fixed set
of cases.
```

With:

```python
The library's path API (``include/touchstone/paths.hpp``) replaced the TypeScript path
sampling the tutorial's demos ran on until v1.1.0 (``touchstone-learn/src/demos/paths.ts``,
since removed), and the two had to draw the same paths from the same seed. This script is
the fixture that says what "the same" means: an independent transcription of
``docs/rng.md`` and of ``paths.ts``, written in plain Python from those two documents and
not from the C++, run over a fixed set of cases.
```

### 16. `golden/generate_paths.py`, the docstring, lines 20 to 23

Replace:

```python
The samples -- many paths from one stream, path ``p`` stepped from the ``p``-th run of
``steps`` normals -- follow the site's ``sampleNormals`` (``touchstone-learn``
``src/demos/experiments/euler.ts``) the same way, and each sample's path 0 must be the single
path at its seed or nothing is written.
```

With:

```python
The samples -- many paths from one stream, path ``p`` stepped from the ``p``-th run of
``steps`` normals -- follow the ``sampleNormals`` the tutorial had until v1.1.0
(``touchstone-learn`` ``src/demos/experiments/euler.ts``) the same way, and each sample's
path 0 must be the single path at its seed or nothing is written.
```

## What not to change

- Any number, algorithm, constant or fixture. `golden/rng-known-answers.json` and
  `golden/paths-known-answers.json` are untouched.
- `golden/generate_paths.py` lines 301 and 302, the `spec` string that names
  `touchstone-learn src/demos/paths.ts`. It is data: the script writes it into the fixture.
- What is history and true, or still true: `docs/rng.md` section 7; `golden/README.md`'s row
  for `rng-known-answers.json`; `tests/test_rng.cpp` lines 4 to 7 and its message "agree bit
  for bit with the TypeScript"; `wasm/binding.cpp` line 968; `golden/SCHEMA.md` line 69;
  `golden/generate_paths.py` lines 13, 26 and 166.
- `ARCHITECTURE.md`, which names the TypeScript generator twice as what recorded the fixture.
- I16's own text in `CONSTITUTION.md`.
- Anything under `docs/evidence/`.
- No tag and no release. `v1.1.0` stays the newest, and the learn site stays pinned to it.

## Checks

1. After the sixteen edits, `git hash-object <path>` for each of the nine files:

   | File | Blob |
   |---|---|
   | `docs/rng.md` | `a23398b3c44c1e075975b9d80ad05fe409c1bfc9` |
   | `golden/README.md` | `e1d47fd24c0ecfa37293477689867f7770761114` |
   | `CONSTITUTION.md` | `162427c409262aece773304d582981f261b359a4` |
   | `include/touchstone/rng.hpp` | `ae233751afc5dd783907776a6ae2f560d7fed73e` |
   | `include/touchstone/normal.hpp` | `bee46cde2680124897b5c17ed229d9f5de085f95` |
   | `tests/test_rng.cpp` | `ddfc3a6d963a0b2adfecaff133318444814b11d5` |
   | `tests/test_paths.cpp` | `93cd5c268fe26dc76634cd64d232fd6473f048ce` |
   | `wasm/binding.cpp` | `c359986c7964241a304a8656e731f9803815eb11` |
   | `golden/generate_paths.py` | `2f48cf848c895c8434c173125d815784560a436e` |

   If one differs, stop and report it with `git diff` for that file.
2. `git diff --stat main` names those nine files and no other: 51 insertions, 38 deletions.
   `include/touchstone/rng.hpp` is still 131 lines and `normal.hpp` 145.
3. Build and run the whole suite the way this repository's instructions say. The session ran
   `cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo`, `cmake --build build`, then
   `ctest --test-dir build` with g++ 13.3 on Linux: no warning, 18 of 18. On the owner's
   machine an earlier session needed the mingw `bin` directory first on `PATH`.
4. `uv run --frozen golden/generate_paths.py`, then
   `git diff --exit-code -- golden/paths-known-answers.json`: no difference. That is CI's own
   check, and the session's run gave the committed bytes.

## Commits and pull request

On `fix/rng-spec-after-typescript`, two commits, and a pull request for the owner to merge.

The first adds `CONSTITUTION.md` and no other path. Its message, in full:

```
Record amendment A16 (the owner's ruling of 2026-11-30)

I16 freezes docs/rng.md. L5 removed the tutorial's TypeScript numerics
(I15), which left three statements of that document untrue: that
src/demos/rng.ts is the TypeScript implementation, that npm test checks
the TypeScript against the fixture, and that npm run fixture:rng
regenerates it. A16 records the rewording: the specification names
Touchstone's C++ as the implementation, records that the TypeScript
module wrote the fixture at L0 and was retired at v1.1.0, and says the
fixture is not regenerated. No algorithm, constant, number or fixture
changes.

The owner's rulings: rng-spec: A on "L6 entry rulings", 2026-11-30, and
a16: A on "L6 library wording", 2026-12-03.

Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>
```

The second adds the other eight files and `docs/briefs/rng-spec-after-typescript.md`, nine
paths and no others. Its message, in full:

```
docs/rng.md and the comments: the TypeScript implementation is retired

Since v1.1.0 the tutorial's demos run on this library's WebAssembly
build, and touchstone-learn has no rng.ts, no paths.ts and no
fixture:rng script. docs/rng.md, golden/README.md and ten comments in
six files still spoke of them in the present tense.

docs/rng.md (amendment A16): its opening, section 5 and one sentence of
section 6 name the C++ as the implementation, say where the fixture is
in both repositories and what checks it, and say it is not regenerated.
golden/README.md: the row for paths-known-answers.json and the
paragraph on regenerating. Comments in rng.hpp, normal.hpp,
tests/test_rng.cpp, tests/test_paths.cpp, wasm/binding.cpp and
golden/generate_paths.py are put in the past tense; the two headers
keep their line counts.

Nothing the library returns changes: no number, algorithm, constant or
fixture, no tag and no release. The path generator still writes
golden/paths-known-answers.json byte for byte. ARCHITECTURE.md is
untouched.

The owner's rulings: rng-spec: A and library-comments: A on "L6 entry
rulings", 2026-11-30; the five items of "L6 library wording",
2026-12-03. The brief is docs/briefs/rng-spec-after-typescript.md.

Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>
```

`git push -u origin fix/rng-spec-after-typescript`, then a pull request to `main` titled
"docs/rng.md and the comments: the TypeScript implementation is retired (A16)". Do not merge
it. Leave the folder on the branch.

## Report

The two commits' hashes, the pull request's number, the nine blobs, the suite's count, and
whether the path generator left its file unchanged.
