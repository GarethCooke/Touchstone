# T9: the tick — brief

For Claude Code in `Touchstone`, Sonnet 5.5, effort low, ultracode off, one session. Written
2026-12-14 by the session orchestrating v2 (claude-fable-5-2), after the owner merged pull
request #16, "T9: bound and released", and tagged `v1.2.0`.

## Why

T9's tollgate is V. The orchestrating session audited the work of both T9 briefs from their
commits. After the tag it downloaded the release's five files, checked their sums and ran the
tag's smoke test on them, 35 of 35: that is ROADMAP's first exit criterion for T9, which could
not be met before a release existed. Its record is `docs/evidence/T9/release.txt`, which
arrives untracked beside this brief. By I18 the tick is the owner's, and he makes it by
running this.

Nothing here is code. Five files change by exact edits, and one file is added as it stands.

## Before anything

1. `git status --short` shows two untracked files, this brief and
   `docs/evidence/T9/release.txt`, and nothing else. An untracked `Claude outputs/` or
   `.claude/` is the desktop app's: leave it alone, keep it out of the commit, and go on. If
   anything else is modified or untracked, stop and report.
2. `git fetch origin --tags`, `git switch main`, `git merge --ff-only origin/main`.
3. The merge and the tag are there, and `main` has nothing more:
   - `git rev-parse HEAD` is `536ca72543b0fe29099277cc6196e02969510787`;
   - `git rev-parse "v1.2.0^{commit}"` is the same commit.

   If either is anything else, stop and report both values.
4. `git hash-object` of each file to be edited:

| File | Before | After the edits |
|---|---|---|
| `ROADMAP.md` | `4a56e311ef4ad51d8b3011c032356620663df7bd` | `e2c1c0f4251862050d533d88ca2c00c259490086` |
| `README.md` | `36cdfed9413bf9811a1e7c08fb5dbfa0ef5f8722` | `e2ec3fb802a36fcd3003033a12850244c7023277` |
| `ARCHITECTURE.md` | `7f8fc6dc7aa7adbab4c9a671df18c52ff1ca7abe` | `d2faf0d00880ef1ae5cb2ce0763bcc1ffa59edd9` |
| `docs/evidence/T9/summary.md` | `2e17f7330a6476c6e51ac7234eb40487bbd2617a` | `994db4a121f7209cbf761da93c1f69abc08304a3` |
| `docs/evidence/T9/claims.md` | `9df74879e701447914c7876bf9ce17342f489ba4` | `623ea97eff2b452a46324a17bc7b23e80ec6f6b1` |

   If a "Before" is not what the table says, stop and report.
5. The SHA-256 of `docs/evidence/T9/release.txt` is
   `16e62432c33e369af4bf4267a09bcfcd96e7f4cb978d2292bbc169675941c860` (18,802 bytes). It is
   committed as it stands. If the hash is anything else, stop and report.

## The seven edits

Six are exact replacements and one adds lines at the end of a file. If a Replace block is not
found exactly once, stop and report. Change nothing else: no rewrapping, no other line, each
file's line endings as they are. Some of these lines are long; they are single lines.

### 1. `ROADMAP.md`: the heading

Replace:

```
### ☐ T9 — Bound and released
```

With:

```
### ☑ T9 — Bound and released
```

### 2. `ROADMAP.md`: the pointer, after T9's last line

Replace:

```
**Exit:** the release's files, downloaded, pass the smoke test; the bound surface agrees with
the native one within a stated tolerance on the generated market; the timings are recorded as
one machine's on one date.
**Tollgate:** V. **Executor:** Opus. **Size:** one session.
```

With:

```
**Exit:** the release's files, downloaded, pass the smoke test; the bound surface agrees with
the native one within a stated tolerance on the generated market; the timings are recorded as
one machine's on one date.
**Tollgate:** V. **Executor:** Opus. **Size:** one session.
**Passed** 2026-12-14 — evidence: `docs/evidence/T9/`, with the release's files as downloaded
and run in `release.txt`. The owner answered six entry rulings before anything was built; the
first brief records them. The five files of release `v1.2.0`, downloaded, match their sums and
pass the smoke test, 35 of 35. Through the module the fitted volatilities are within 7.5e-11 of
a committed record of the native library's own fit, against 1e-8, at the 81 quotes and at nine
points between expiries, and every native build is held to the same record. The module's slice
volatilities are within 2.2e-16 of QuantLib's on all 507 rows, against 1e-12; each of the 81
quotes is repriced within 0.0135 in price on a spot of 100, against 0.02; the known answers of
the butterfly and calendar tests are met within 5.2e-13, against 1e-9. The timings of nine
entry points are one machine's on 2026-12-13 (`ARCHITECTURE.md` §7). As first bound the module
was 420,974 bytes; the owner ruled that put right before the release, and the release's is
304,239, against a budget of 500,000. The owner merged `m/T9` (pull request #16) and tagged
`v1.2.0`.
```

### 3. `README.md`: the status table

Replace:

```
| T8 — the fit and the surface | passed — [evidence](docs/evidence/T8/) |
```

With:

```
| T8 — the fit and the surface | passed — [evidence](docs/evidence/T8/) |
| T9 — the volatility surface bound for the browser, `v1.2.0` | passed — [evidence](docs/evidence/T9/) |
```

### 4. `ARCHITECTURE.md`: §10.1, T9's row: its date and its release

Replace:

```
| T9 | — | The volatility surface bound for the browser: nine exports, the fit's settings whole, and a result the library will not return reaching JavaScript as an `Error`; the module held to the slice's reference file, to a committed record of the native library's own fit, to the quotes' prices, and to the native tests' known answers, now in a file both read; §7 taken again with the surface's four entry points; version 1.2.0. |
```

With:

```
| T9 | 2026-12-14 | The volatility surface bound for the browser: nine exports, the fit's settings whole, and a result the library will not return reaching JavaScript as an `Error`; the module held to the slice's reference file, to a committed record of the native library's own fit, to the quotes' prices, and to the native tests' known answers, now in a file both read; §7 taken again with the surface's four entry points; version 1.2.0; released as `v1.2.0`. |
```

### 5. `ARCHITECTURE.md`: §11: a row

Replace:

```
| 2026-12-13 | §7 taken again on the library as released, with what its object files share with `main`'s; §8: a number goes into a message without a stream, and what the stream cost the module. |
```

With:

```
| 2026-12-13 | §7 taken again on the library as released, with what its object files share with `main`'s; §8: a number goes into a message without a stream, and what the stream cost the module. |
| 2026-12-14 | §10.1: T9's row completed with its date and its release, once T9 had passed. |
```

### 6. `docs/evidence/T9/summary.md`: the exit checklist's first row

Replace:

```
| The release's files, downloaded, pass the smoke test | **Open, for the owner's session after the tag.** There is no release until `v1.2.0` is tagged, so this cannot be proved here. Standing in until then: (a) CI's `downloaded` job, which fetches the artifact as the release job does and checks every attached file is present and the two built files match their sums, passed on every push; (b) the smoke test on CI's own build of `78be53e`, 35 of 35 in the wasm job of run 49127823523, and on this machine against that run's downloaded artifact, 35 of 35, every figure the same as the local build's; (c) at the first session's close, the same smoke test run on this machine against run 49033201307's downloaded artifact (sums checked, `TOUCHSTONE_WASM` pointing at it): 34 of 34, every figure the same as the local build's | `build.txt` §4, §5; `tests.txt` §5, §8 |
```

With:

```
| The release's files, downloaded, pass the smoke test | **Pass.** Release `v1.2.0`, tagged by the owner on the merge commit `536ca72` and published 2026-12-14. Its five files, downloaded: the two built files match `SHA256SUMS` and are byte for byte those CI built in run 49127823523, 304,239 bytes together; `THIRD-PARTY-NOTICES.md` is the tag's. The tag's smoke test on them, on Node 22.23.5 on Linux: 35 of 35, each of its 22 lines of figures a line `tests.txt` records for this branch's head. A second script, not the smoke test's code, found the fitted volatilities within 7.45e-11 of the record, the quotes repriced within 0.0134892, and the refusals as the pack describes them | `release.txt` |
```

### 7. `docs/evidence/T9/claims.md`: three rows, at the end of the file

Append to the end of the file, after its last line (row 304). The file ends in one newline
before and after; the block below begins with an empty line, which is part of it:

```

## After the release

Added with the tick, once the release's files had been downloaded and run
(`docs/briefs/T9-tick.md`).

| # | Claim | Held by | How |
| --- | --- | --- | --- |
| 305 | §10.1's T9 row: passed 2026-12-14; released as `v1.2.0`. | `ROADMAP.md` (T9's passed line); `docs/evidence/T9/release.txt` §1 (the tag, its commit and the published release) | Source. Completes 282 |
| 306 | §11: 2026-12-14, §10.1's T9 row completed with its date and its release. | This repository's history (`git log -- ARCHITECTURE.md`) | Source |
| 307 | `README.md`'s status table: T9 passed, released as `v1.2.0`. | `ROADMAP.md` (T9 ticked, with its passed line); `docs/evidence/T9/release.txt` | Source |
```

## One commit, on `main`

`git hash-object` of each of the five files is now the table's "After the edits". If any is
not, stop and report: do not commit.

Commit the five files, `docs/evidence/T9/release.txt` as it stands, and this brief, unedited,
as `docs/briefs/T9-tick.md`. The message, in full; add your own attribution lines after it, as
your instructions give them, and nothing else:

```
ticked milestone: T9 — Bound and released

T9's tollgate is self-verified (V). The orchestrating session audited
the work of both T9 briefs from their commits. After the owner merged
pull request #16 and tagged v1.2.0, it downloaded the release's five
files, checked their sums and ran the tag's smoke test on them: 35 of
35. docs/evidence/T9/release.txt is that record, committed as written.

The evidence pack proves the three exit criteria: the release's files,
downloaded, pass the smoke test; the bound surface agrees with the
native one on the generated market, through a committed record of the
native library's own fit; and the timings are one machine's on one
date.

ROADMAP.md: T9 ticked, with its evidence. README.md: T9's status row.
ARCHITECTURE.md: section 10.1's T9 row completed with its date and its
release, and section 11's row for that. docs/evidence/T9: the exit
checklist's first row, and claims 305 to 307.

docs/briefs/T9-tick.md is the brief.
```

Push `main`. Do not move, delete or make any tag.

## Report

1. The commit's hash, and `git hash-object` of each of the five files.
2. `git rev-parse "v1.2.0^{commit}"`, to show the tag has not moved.
3. CI's run on the new commit, with each job's result.
