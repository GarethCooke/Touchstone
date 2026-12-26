# Housekeeping after v2, and milestone L11 with amendment A25 — brief

For Claude Code in `Touchstone`, Sonnet 5.6, effort low, ultracode off, one session. Written
2026-12-26 by the session that orchestrated v2 (claude-fable-5-2), after P3 was ticked.

## Why

v2 is complete. Three things the owner asked to have dealt with on 2026-12-26 are in this
repository, and each is a document:

1. `ARCHITECTURE.md` section 5 gives a formula for a slice that uses `x` and never says what
   `x` is. It is `k − m` (`src/svi.cpp`, `include/touchstone/svi.hpp`).
2. `docs/evidence/S14/summary.md` ends by saying its files are uncommitted and the tick is the
   owner's. They went in as `b065e59` on 2026-12-23. The pack gets a closing line; what was
   written that day stays.
3. The older checks of the tutorial are to be reworded, as L8's "Passed" paragraph says. The
   owner ruled by dialog on 2026-12-26 that this is a milestone of its own, L11; that every
   question with the fault is reworded, 116 in 28 checks; and that the rewordings on 4.2 and
   4.5, whose correct options he has ruled are not shown to him, are published before he sees
   them, by an amendment, A25. By I18 the roadmap and the constitution are his to edit, and he
   edits them by running this.

Nothing here is code. Four files change, by six exact replacements, in three commits.

## Before anything

1. `git status --short`. This brief is untracked. An untracked `Claude outputs/`, `.claude/`
   or `out/` is not yours: leave it alone, keep it out of the commits, and go on. If it lists
   anything else, stop and report. Keep this output for the report.
2. `git diff --cached --name-only` prints nothing. If anything is staged, stop and report.
3. `git fetch origin`. The folder is on `main`, and `git rev-parse HEAD` equals
   `git rev-parse origin/main`, which is `519b83549fc7d55a8733fe3a211931eb1a0aa7d5`. If the
   folder is behind `origin/main`, `git merge --ff-only origin/main` and go on. If `origin/main`
   is some other commit, go on only if the four hashes in step 4 are the ones expected, and
   report the commit.
4. `git hash-object` of each file is:

| File | Before | After its edits |
| --- | --- | --- |
| `ARCHITECTURE.md` | `d2faf0d00880ef1ae5cb2ce0763bcc1ffa59edd9` | `6dd828850681a074b23ae0f705954c08c6306e99` |
| `docs/evidence/S14/summary.md` | `623892ebdc294f4ce478bfdbf5b2fb72bbdbf501` | `a4485a4059b4f9d2b55d3685013a6069585f6665` |
| `CONSTITUTION.md` | `a546504e18e23809c259d101fb928ab9af1bee6a` | `cb4871b27e3ad9383e2b22f1d2dc4614692eba94` |
| `ROADMAP.md` | `138c486952e5da498baae238e09f92720873fca3` | `cb88422d669595ec2d44abe1ce17c5b33cb412a4` |

   If a "Before" hash differs, go on with that file only if each of its Replace blocks is still
   found exactly once, and report the hash.

Each Replace block must be found exactly once in its file; if one is not, stop and report.
Change nothing else: no rewrapping, no other line, each file's line endings as they are.

## Commit 1 — `ARCHITECTURE.md`

### ARCHITECTURE.md, edit 1

Replace:

```
`(a + b s) + b (rho h + x)² / (h + rho x + s)` with `h = sqrt(x² + sigma²)` and
`s = sigma sqrt(1 − rho²)`, whose two terms are each at least zero, so it cannot fall below
```

With:

```
`(a + b s) + b (rho h + x)² / (h + rho x + s)` with `x = k − m`, `h = sqrt(x² + sigma²)`
and `s = sigma sqrt(1 − rho²)`, whose two terms are each at least zero, so it cannot fall below
```

### ARCHITECTURE.md, edit 2

Replace:

```
| 2026-12-14 | §10.1: T9's row completed with its date and its release, once T9 had passed. |
```

With:

```
| 2026-12-14 | §10.1: T9's row completed with its date and its release, once T9 had passed. |
| 2026-12-26 | §5: `x` in the slice's rearrangement defined, `x = k − m`. |
```

Check: `git hash-object ARCHITECTURE.md` is the "After" hash above. Then:

1. `git add ARCHITECTURE.md docs/briefs/housekeeping-and-L11.md`. Stage nothing else; never
   `git add -A` or `git add .`.
2. Commit with this message:

```
ARCHITECTURE.md: x in the slice's rearrangement defined

Section 5's formula for a slice's total variance used x without saying what
it is. It is k - m, as src/svi.cpp and svi.hpp have it. Section 11 records
the change. No claim changes.
```

## Commit 2 — `docs/evidence/S14/summary.md`

### docs/evidence/S14/summary.md, edit 1

Replace:

```
  `experiments/4_4_no_free_butterflies.py`, `docs/evidence/S14/` and `ROADMAP.md` with
  `out/s14-commit-msg.txt`; push. Then tell the v2 session that S14 is closed.
```

With:

```
  `experiments/4_4_no_free_butterflies.py`, `docs/evidence/S14/` and `ROADMAP.md` with
  `out/s14-commit-msg.txt`; push. Then tell the v2 session that S14 is closed.

**Closed, added 2026-12-26.** The owner ticked S14 and committed these files in one commit,
`b065e59`, on 2026-12-23, and pushed it to `main`. "Not done" and "Exact next step" above are
left as they were written that day. Page 4.5 has since been drafted, ruled and published
(ROADMAP, L7 and L8).
```

Check: `git hash-object docs/evidence/S14/summary.md` is the "After" hash above. Then
`git add docs/evidence/S14/summary.md` and commit with this message:

```
S14's pack: a closing line

The summary ended by saying its files were uncommitted and the tick was the
owner's. They went in as b065e59 on 2026-12-23. A dated line says so; what
was written that day is left as it was.
```

## Commit 3 — `CONSTITUTION.md` and `ROADMAP.md`

### CONSTITUTION.md, edit 1

Replace:

```
  for the Part 4 pages it names MAY be published before the owner rules it; it stays a
  proposal, recorded as not yet ruled, until he does.
```

With:

```
  for the Part 4 pages it names MAY be published before the owner rules it; it stays a
  proposal, recorded as not yet ruled, until he does. Under A25 the same holds for the
  rewordings L11 makes on the checks of 4.2 and 4.5.
```

### CONSTITUTION.md, edit 2

Replace:

```
  tollgate, each by a session's reading and none by a test or a list · authority: tollgate L8
  (`touchstone-learn/docs/evidence/L8/verdict.md`), ruled by the owner by dialog 2026-12-25.
```

With:

```
  tollgate, each by a session's reading and none by a test or a list · authority: tollgate L8
  (`touchstone-learn/docs/evidence/L8/verdict.md`), ruled by the owner by dialog 2026-12-25.
- **A25** · 2026-12-26 · I13, ROADMAP · a check's options are site copy, which the owner rules
  before it is published → for the rewordings that L11 makes on the checks of 4.2 and 4.5, a
  batch may be published from rewordings the owner has not seen: the drafting session records
  each one, with the words it replaces, in the drafts' checks files, marked as not yet ruled;
  a session that neither drafted nor built the batch audits it from its commits before the
  merge; the owner reviews the published checks and rules afterwards, and what he changes
  goes out as a batch of its own; production still changes only by his merge (P6); L11 does
  not pass while one is unruled; nothing a reader sees says a check is not yet reviewed.
  Every other rewording of L11 he rules before it is published. Nothing else changes: I1 and
  I5 hold for every batch · reason: the owner's standing ruling that the correct option of a
  check on 4.2, 4.4 or 4.5 is not put in front of him, so that he can answer those checks as
  a reader does; and L8's verdict, D3, with his ruling of 2026-12-25 that the older checks
  are reworded as later work · authority: owner, ruled by dialog 2026-12-26.
```

### ROADMAP.md, edit 1

Replace:

```
have not matched the site since L9 rebuilt the index.

## Later (enters only by amendment, constitution I21)
```

With:

```
have not matched the site since L9 rebuilt the index.

## The checks' options (A25)

Not new scope: L8's tollgate found a fault in how the options of a check were written (its
verdict, D3), the Part 4 checkpoint was reworded before L8 passed, and the owner ruled on
2026-12-25 that the older checks follow as later work. On 2026-12-26 he ruled that every
question with the fault is reworded, and not only enough of them to meet the test's rule.

### ☐ L11 — The older checks reworded
**Entry:** L8; A25.
**Deliverables:** the 116 questions that have the fault, in the 28 checks that
`touchstone-learn/tests/check-form.test.ts` lists as not yet held, each reworded as the Part 4
checkpoint's five were: the correct option and its feedback only; the question, the wrong
options and their misconceptions as they are; no fact and no number added or dropped; the
drafts' checks files and the pages' checks files changed together. The 28 and their counts are
in `touchstone-learn/docs/evidence/L8/defects/checks-later-work.md`.
**Exit:** the test's list of checks not yet held is empty, so its rule holds every check the
site registers; over the 28 checks together, how an option is written tells a reader nothing
about whether it is the correct one, in either direction, shown by counts in the pack; every
check is still answerable, with one correct option to a question, a misconception for every
wrong option and feedback for every option (I5); every number in a reworded option or its
feedback is on a published page of its part (I1); the owner has ruled every rewording, those
of 4.2 and 4.5 after publication (A25) and the rest before; production changes only by his
merge (P6).
**Tollgate:** V, with an audit of each batch from its commits by a session that neither drafted
nor built it. **Executor:** Fable drafts the rewordings; Opus builds each batch. **Size:** three
to five sessions, a part at a time.

## Later (enters only by amendment, constitution I21)
```

Check: `git hash-object CONSTITUTION.md ROADMAP.md` gives the two "After" hashes above. Then
`git add CONSTITUTION.md ROADMAP.md` and commit with this message:

```
Record amendment A25 and milestone L11: the older checks reworded

By the owner's rulings of 2026-12-26: the 116 questions of 28 older checks
that L8's verdict found at fault are reworded in a milestone of their own,
L11; the rewordings on 4.2 and 4.5, whose correct options are not shown to
him, may be published before he sees them, audited first by a session that
neither drafted nor built them. I13 says so.
```

## Push

After the three commits, `git status --short` is empty and `git log --oneline -3` shows them
in that order. Your session's `Co-Authored-By` line may follow each message, as the earlier
commits carry one. `git push origin main`. If the push is refused because `origin/main` has
moved, stop and report: do not pull, rebase or force.

## Report

`git status --short` before and after; each file's hash before and after; the three commits'
hashes; `git show --stat` of each; whether the push went through; CI's state on the last commit
if it has one yet; and which model ran this.
