# Amendment A23: publish first, review after, for the rest of Part 4 — brief

For Claude Code in `Touchstone`, Sonnet 5.6, effort low, ultracode off, one session. Written
2026-12-24 by the session orchestrating v2 (claude-fable-5-2).

## Why

On 2026-12-23 the owner told a drafting session to publish 4.1 and 4.3 without waiting for
him, and to do as much as it could to finish the site, which he would review once published,
"to see how well that works". For the pages still to come that goes against I2 ("never
published unreviewed"), I13 (copy is the owner's) and L7's entry and tollgate. Asked on
2026-12-24 which amendment he makes, he chose a trial for the rest of Part 4. By I18 the
amendment is his, and he makes it by running this.

Nothing here is code. Two files change, by seven exact replacements.

## Before anything

1. `git status --short`. This brief is untracked. An untracked `Claude outputs/`, `.claude/`
   or `out/` is not yours: leave it alone, keep it out of the commit, and go on. If it lists
   anything else, stop and report. Keep this output for the report.
2. `git diff --cached --name-only` prints nothing. If anything is staged, stop and report.
3. `git fetch origin`. The folder is on `main`, and `git rev-parse HEAD` equals
   `git rev-parse origin/main`, which is `b065e597633a8305e26365dbdf0309b0aa98d35a`. If the
   folder is behind `origin/main`, `git merge --ff-only origin/main` and go on. If `origin/main`
   is some other commit, go on only if both hashes in step 4 are the ones expected, and report
   the commit.
4. `git hash-object CONSTITUTION.md` is `d87e98416970daa36b96dba9222b10fd97326152` and
   `git hash-object ROADMAP.md` is `6fc58104bb455da843789053f9cdc934e2457a55`. If either is
   anything else, go on only if each Replace block for that file is still found exactly once,
   and report the hash.

Each Replace block must be found exactly once in its file; if one is not, stop and report.
Change nothing else: no rewrapping, no other line, each file's line endings as they are.

## `CONSTITUTION.md`: three edits

### 1

Replace:

```
  pages a study session is held for (4.2, 4.4 and 4.5) are drafted after it, from the result
  the owner worked there and its committed experiment.
```

With:

```
  pages a study session is held for (4.2, 4.4 and 4.5) are drafted after it, from the result
  the owner worked there and its committed experiment. The Part 4 pages not published by
  2026-12-24 (4.5, 4.6 and the checkpoint) MAY be published before the owner's review, as A23
  sets out; the mathematics of 4.5 is still set from his worked result.
```

### 2

Replace:

```
- **I13 — Copy is the owner's.** Sessions MUST NOT invent site copy. Placeholder text is
  labelled as placeholder and never reaches production.
```

With:

```
- **I13 — Copy is the owner's.** Sessions MUST NOT invent site copy. Placeholder text is
  labelled as placeholder and never reaches production. Under A23 a session's proposed copy
  for the Part 4 pages it names MAY be published before the owner rules it; it stays a
  proposal, recorded as not yet ruled, until he does.
```

### 3

Replace:

```
  authority: owner, rulings of 2026-12-22 ("Search entry rulings").
```

With:

```
  authority: owner, rulings of 2026-12-22 ("Search entry rulings").
- **A23** · 2026-12-24 · I2, I13, ROADMAP · a session's draft is "never published unreviewed",
  a batch of L7 "enters when the owner has ruled its Fable drafts", and he reads the preview
  before he merges → for the Part 4 pages not published by 2026-12-24 (4.5, 4.6 and the
  checkpoint, with D13), a batch may be published from drafts the owner has not ruled and
  without his read of the preview: the session takes its own recommendation on each choice
  and records every one, with the choices not taken, in `drafts/part-4-rulings.md`, marked as
  not yet ruled; a session that did not build the batch audits it from its commits before the
  merge; the owner reviews the published pages and rules afterwards, and what he changes goes
  out as a batch of its own; production still changes only by his merge (P6); L8 does not
  pass while a choice is unruled; nothing a reader sees says a page is not yet reviewed. The
  batch of 4.1 and 4.3, whose drafts he had ruled, was merged on 2026-12-24 without waiting
  for his read of the preview, on the same instruction. Nothing else changes: I1, I5, I6 and
  I9 hold for every batch, and 4.5's mathematics is his · reason: the owner's instruction to
  finish the site as fast as it can be finished and to review after publication, as a trial
  of that way of working · authority: owner, instruction of 2026-12-23, ruled by dialog
  2026-12-24.
```

## `ROADMAP.md`: four edits

### 1

Replace:

```
**Entry:** T9. A batch of pages enters when the owner has ruled its Fable drafts, and when S12,
S13 or S14 has closed for any of 4.2, 4.4 and 4.5 in it.
```

With:

```
**Entry:** T9. A batch of pages enters when the owner has ruled its Fable drafts, and when S12,
S13 or S14 has closed for any of 4.2, 4.4 and 4.5 in it. By A23, a batch of the pages not
published by 2026-12-24 enters on its Fable drafts with every choice recorded as not yet ruled.
```

### 2

Replace:

```
**Tollgate:** V for each batch, then the owner's read of the preview, before he merges it.
**Executor:** Opus. **Size:** one to two sessions a batch.
```

With:

```
**Tollgate:** V for each batch, then the owner's read of the preview, before he merges it. By
A23, from 2026-12-24: V for each batch and an audit from its commits by a session that did not
build it, before he merges it; his review follows publication.
**Executor:** Opus. **Size:** one to two sessions a batch.
```

### 3

Replace:

```
**Exit:** every Part 4 page `published`; every check answerable; no placeholder text anywhere;
no published page says the library lacks what it now has.
```

With:

```
**Exit:** every Part 4 page `published`; every check answerable; no placeholder text anywhere;
no published page says the library lacks what it now has; the owner has ruled every choice
that a batch published as not yet ruled (A23).
```

### 4

Replace:

```
3.4 that Part 4 makes untrue. Each batch: its pages as `draft` on the preview, then `published`
when the owner has read them there. D12, an SVI slice with the distribution it implies, with
```

With:

```
3.4 that Part 4 makes untrue. Each batch: its pages as `draft` on the preview, then `published`
when the owner has read them there (by A23, from 2026-12-24, without waiting for that read).
D12, an SVI slice with the distribution it implies, with
```

## Check

`git hash-object CONSTITUTION.md` gives `f2e73294e3bdcc41ecb12f281deb5012e65547a6` and
`git hash-object ROADMAP.md` gives `7ca4634264551be9a8f48c4dff33619397e4a223`, when the hashes before were
the ones expected. If they were and either is not, stop and report: do not commit.

`git diff --stat` shows those two files and nothing else.

## Commit and push

1. `git add CONSTITUTION.md ROADMAP.md docs/briefs/A23-publish-first.md`. Stage nothing else;
   never `git add -A` or `git add .`.
2. `git diff --cached --name-only` lists exactly those three files.
3. Commit what is staged, and only that, with this message:

```
Record amendment A23: Part 4's remaining pages may be published before the owner's review

A trial, by the owner's instruction of 2026-12-23 and his ruling of 2026-12-24:
4.5, 4.6 and the checkpoint may be published from drafts he has not ruled, each
choice recorded as not yet ruled, audited from the commits by a session that
did not build the batch; L8 does not pass while one is unruled. I2, I13, L7 and
L8 say so.
```

4. `git push origin main`. If the push is refused because `origin/main` has moved, stop and
   report: do not pull, rebase or force.

## Report

`git status --short` before and after; both files' hashes before and after; the commit's
hash; `git show --stat HEAD`; whether the push went through; CI's state on the new commit if
it has one yet; and which model ran this.
