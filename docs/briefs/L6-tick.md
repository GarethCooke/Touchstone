# L6: the amendments A17 and A18, the tick, and three lines of the register — brief

For Claude Code in `Touchstone`, Sonnet 5.5, effort low, ultracode off, one session. Written
2026-12-08 by the session orchestrating L6 (claude-fable-5-2), against `main` at
`7576469`.

## Why

L6, the launch of v1, passed its tollgate on 2026-12-05 (PASS WITH DEFECTS, four) and the owner
merged it on 2026-12-07. Three things are owed here, each from a ruling of the owner's:

- **A17** (`a17: A`, "L6 verdict rulings", 2026-12-05): I1 gains one sentence, as the tollgate
  worded it.
- **A18** (`repo: private` and `a18: A`, "L6 repository private", 2026-12-07): `touchstone-learn`
  stays private. I12's last sentence and two phrases of ROADMAP's L6 say so.
- **The tick**: ROADMAP's L6 is ticked, with its pointer.

And three lines of `docs/tech-decisions-v1.md` that L6's rulings replaced (`checkpoint-kind: A`,
`umami: A` with `umami-website: A`, `licences: A`).

Nothing here is code. No test, header, fixture or build file changes, and `ARCHITECTURE.md` does
not change.

## Before anything

1. `git status --short` shows this brief, untracked, and nothing else. If anything else is
   modified or untracked, stop and report.
2. `git fetch origin`, `git switch main`, `git merge --ff-only origin/main`. `git rev-parse HEAD`
   is `757646983b8014b6789de34e7e9a22b991e17625`. If it is anything else, stop and report.
3. Commit this brief unedited, in the first commit.

## The nine edits

Each is an exact replacement. If a Replace block is not found exactly once, stop and report.
Change nothing else: no rewrapping, no other line, and each file's line endings as they are.

### 1. `CONSTITUTION.md`, section 2, I1: one sentence added (A17, `a17: A`)

Replace:

```
- **I1 — Nothing published that isn't demonstrated.** Every quantitative claim on a page
  MUST map to a test, a committed experiment result, or a cited source.
```

With:

```
- **I1 — Nothing published that isn't demonstrated.** Every quantitative claim on a page
  MUST map to a test, a committed experiment result, or a cited source. A claim that rests on
  a source someone else can withdraw or revise (a regulation, supervisory guidance, a
  published statistic) is listed in the page's claim map with the date the source was last
  read, and a tollgate re-reads the ones its milestone publishes.
```

### 2. `CONSTITUTION.md`, section 3, I12: its last sentence (A18, `a18: A`)

Replace:

```
  `touchstone-learn` is private until L6: a tutorial in progress is not a normal public
  state. At L6 it goes public under CC BY 4.0 for prose and MIT for code, unless amended.
```

With:

```
  `touchstone-learn` is private until L6: a tutorial in progress is not a normal public
  state. It stays private after L6: what is published is the site, whose text is under
  CC BY 4.0 and whose code is under MIT.
```

### 3. `CONSTITUTION.md`, section 8, the amendment log: A17 and A18 added after A16, at the end of the file

Replace:

```
  three statements of a frozen document untrue · authority: owner, L6 entry rulings,
  2026-11-30.
```

With:

```
  three statements of a frozen document untrue · authority: owner, L6 entry rulings,
  2026-11-30.
- **A17** · 2026-12-05 · I1 · every quantitative claim on a page maps to a test, a committed
  experiment result, or a cited source → the same, and a claim that rests on a source someone
  else can withdraw or revise (a regulation, supervisory guidance, a published statistic) is
  listed in the page's claim map with the date the source was last read, and a tollgate
  re-reads the ones its milestone publishes · reason: 3.6 was drafted seven months after the
  Federal Reserve's SR 26-2 replaced SR 11-7, cited SR 11-7 in the present tense, and passed
  the owner's review and the L5 tollgate (L6 verdict, D1) · authority: tollgate L6, ruled by
  the owner 2026-12-05.
- **A18** · 2026-12-07 · I12, ROADMAP L6 · at L6 `touchstone-learn` goes public under
  CC BY 4.0 for prose and MIT for code, with L6's deliverable "`touchstone-learn` public" and
  its exit "`touchstone-learn` public with its licences" → it stays private after L6: what is
  published is the site, whose text is under CC BY 4.0 and whose code is under MIT, with the
  deliverable "the site's licences stated on the site" and the exit "the site carries its
  licences" · reason: the owner's choice, 7 December 2026 · authority: owner, 2026-12-07.
```

### 4. `ROADMAP.md`, L6: one deliverable and one exit criterion (A18, `a18: A`)

Replace:

```
**Deliverables:** end-of-part checkpoints; progress reset and export; Umami wired; licences
committed; `touchstone-learn` public; README current.
**Exit:** every v1 page `published`; every check answerable; no placeholder text anywhere;
`touchstone-learn` public with its licences; the portal's link and card live.
```

With:

```
**Deliverables:** end-of-part checkpoints; progress reset and export; Umami wired; licences
committed; the site's licences stated on the site; README current.
**Exit:** every v1 page `published`; every check answerable; no placeholder text anywhere;
the site carries its licences; the portal's link and card live.
```

### 5. `ROADMAP.md`, L6: the heading ticked

Replace:

```
### ☐ L6 — Launch v1
```

With:

```
### ☑ L6 — Launch v1
```

### 6. `ROADMAP.md`, L6: the pointer, after its last line

Replace:

```
**Tollgate:** F — final claims review of the whole site, plus owner. **Executor:** Opus.
**Size:** one session.
```

With:

```
**Tollgate:** F — final claims review of the whole site, plus owner. **Executor:** Opus.
**Size:** one session.
**Passed** 2026-12-05 — evidence: `touchstone-learn/docs/evidence/L6/`, with the verdict in
`verdict.md`. PASS WITH DEFECTS: four, one medium and three low, none blocking the merge. The
owner merged `m/L6` (pull request #14) on 2026-12-07, and production shows all 28 pages and
the four checkpoints. The repository stays private (A18), and the portal's card is current
since 2026-12-07.
```

### 7. `docs/tech-decisions-v1.md`, A7: its last sentence (`checkpoint-kind: A`)

Replace:

```
no backend; reset and export buttons. Checkpoint pages compose questions by tag.
```

With:

```
no backend; reset and export buttons. Each part ends with a checkpoint page of questions of
its own, each needing two or more of the part's pages.
```

### 8. `docs/tech-decisions-v1.md`, C3 (`umami: A`, `umami-website: A`)

Replace:

```
**C3. Analytics.** Umami, as on the portfolio. Optional quiz-completion events, no PII.
```

With:

```
**C3. Analytics.** Umami, as on the portfolio, counting into the portfolio's website. Page
views only: no events, no PII.
```

### 9. `docs/tech-decisions-v1.md`, C4 (`licences: A`)

Replace:

```
**C4. Licences.** Placeholders until decided: MIT for code, CC BY 4.0 for prose. TBC.
```

With:

```
**C4. Licences.** MIT for code, CC BY 4.0 for prose.
```

## Three commits, on `main`

Make the edits of each commit, check its blobs with `git hash-object <file>`, then commit. If a
blob differs, stop and report: do not commit.

| Commit | Edits | Files | Blob after |
|---|---|---|---|
| 1 | 1 to 4 | `CONSTITUTION.md` | `7e864dc2ab96eef04a00df6f60ac03b611b2e2b9` |
| 1 | | `ROADMAP.md` | `dc9a5fd677bae7933eba40ad5e69acde391b629b` |
| 1 | | `docs/briefs/L6-tick.md` | this brief, unedited |
| 2 | 5 and 6 | `ROADMAP.md` | `4df66b7535d0ad69345c4a7e456a3aa5e9936a39` |
| 3 | 7 to 9 | `docs/tech-decisions-v1.md` | `524d467a4b2ee12825cb861c85264476b3f8a627` |

The messages, in full. Add your own attribution lines after each, as your instructions give them,
and nothing else.

Commit 1:

```
Record amendments A17 and A18 (tollgate L6, the owner's rulings of 2026-12-05 and 2026-12-07)

A17: I1 asked that every quantitative claim map to a test, a committed
experiment result or a cited source. Page 3.6 was drafted seven months
after the Federal Reserve's SR 26-2 replaced SR 11-7, cited SR 11-7 in
the present tense, and passed the owner's review and the L5 tollgate
(the L6 verdict's D1). I1 now has a claim that rests on a source
someone else can withdraw or revise listed in the page's claim map with
the date the source was last read, and a tollgate re-reads the ones its
milestone publishes.

A18: I12 had touchstone-learn go public at L6. The owner chose on
2026-12-07 to keep the repository private: what is published is the
site, whose text is under CC BY 4.0 and whose code is under MIT. I12
says so, and ROADMAP's L6 deliverable and exit criterion name the
site's licences where they named the repository going public.

The owner's rulings: a17: A on "L6 verdict rulings", 2026-12-05;
repo: private and a18: A on "L6 repository private", 2026-12-07.

docs/briefs/L6-tick.md is the brief this commit and the next two follow.
```

Commit 2:

```
ticked milestone: L6 — Launch v1

L6's tollgate is a Fable review (F). Its verdict of 2026-12-05 is PASS
WITH DEFECTS: four, one medium and three low, none blocking the merge.
The verdict is touchstone-learn/docs/evidence/L6/verdict.md. The three
defects in the site were fixed before the merge, and the fourth, the
portal's card, by pull request #10 of garethcooke-portfolio. The owner
merged pull request #14 of touchstone-learn on 2026-12-07, and
production shows all 28 pages and the four checkpoints.

ROADMAP.md: L6 ticked, with its evidence, the verdict and the merge.
L6 is the last milestone of v1.
```

Commit 3:

```
tech-decisions: A7, C3 and C4 as L6 decided them

A7 said checkpoint pages compose questions by tag. The owner ruled new
questions, each needing two or more of the part's pages
(checkpoint-kind: A, "L6 entry rulings", 2026-11-30). C3 left
quiz-completion events open: Umami counts page views only (umami: A),
into the portfolio's website (umami-website: A, 2026-12-07). C4 held
the licences as placeholders: they are MIT for code and CC BY 4.0 for
prose (licences: A).
```

Then `git push origin main`. No branch, no pull request, no tag, no release: the owner's ticks
and amendment records are commits on `main`, as `1ce945c` and `83e677a` were.

## What not to change

- `ARCHITECTURE.md`, `README.md`, `docs/rng.md`, `docs/quant-learn-index-v1.md`, and every file
  of code, test, fixture and build.
- Any other line of the three files. I12's first two sentences stay as they are. ROADMAP's
  "Suggested order", "Dependency map" and every other milestone stay as they are.

## Report

- `git log --oneline -4` after the push, and `git status -sb`.
- The four blobs, each beside the table's.
- `git diff --stat 7576469 HEAD`: four files, the brief among them.
- Anything you found and did not change.
