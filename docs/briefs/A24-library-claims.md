# Amendment A24: what the library has, listed with its release — brief

For Claude Code in `Touchstone`, Sonnet 5.6, effort low, ultracode off, one session. Written
2026-12-25 by the session orchestrating v2 (claude-fable-5-2).

## Why

L8's tollgate (PASS WITH DEFECTS, 2026-12-25) found a sentence on page 3.7 that release 1.2.0
had made untrue, the sixth of its kind in v2, and proposed A24 so that such sentences are
listed and re-read when a later release is vendored. Asked by dialog on 2026-12-25, the owner
adopted it. By I18 the amendment is his, and he makes it by running this.

Nothing here is code. One file changes, by two exact replacements.

## Before anything

1. `git status --short`. This brief is untracked. An untracked `Claude outputs/`, `.claude/`
   or `out/` is not yours: leave it alone, keep it out of the commit, and go on. If it lists
   anything else, stop and report. Keep this output for the report.
2. `git diff --cached --name-only` prints nothing. If anything is staged, stop and report.
3. `git fetch origin`. The folder is on `main`, and `git rev-parse HEAD` equals
   `git rev-parse origin/main`, which is `eaa1ac4b7596e612ed9a397edff396b89e82d753`. If the
   folder is behind `origin/main`, `git merge --ff-only origin/main` and go on. If `origin/main`
   is some other commit, go on only if the hash in step 4 is the one expected, and report the
   commit.
4. `git hash-object CONSTITUTION.md` is `f2e73294e3bdcc41ecb12f281deb5012e65547a6`. If it is
   anything else, go on only if each Replace block below is still found exactly once, and
   report the hash.

Each Replace block must be found exactly once; if one is not, stop and report. Change nothing
else: no rewrapping, no other line, the file's line endings as they are.

## `CONSTITUTION.md`: two edits

### 1

Replace:

```
  published statistic) is listed in the page's claim map with the date the source was last
  read, and a tollgate re-reads the ones its milestone publishes.
```

With:

```
  published statistic) is listed in the page's claim map with the date the source was last
  read, and a tollgate re-reads the ones its milestone publishes. A sentence that says what
  the library has or does not have, or how many of something it has, is listed in its page's
  claim map with the release it was read at, and the milestone that vendors a later release
  re-reads every such row (A24).
```

### 2

Replace:

```
  of that way of working · authority: owner, instruction of 2026-12-23, ruled by dialog
  2026-12-24.
```

With:

```
  of that way of working · authority: owner, instruction of 2026-12-23, ruled by dialog
  2026-12-24.
- **A24** · 2026-12-25 · I1 · a claim resting on a source someone else can revise is listed
  with the date it was last read, and a tollgate re-reads those → the same, and a sentence
  that says what the library has or does not have, or how many of something it has, is listed
  in its page's claim map with the release it was read at; the milestone that vendors a later
  release re-reads every such row · reason: a release of the library can make a published
  sentence untrue as a revised regulation can. In v2 such sentences were found on 0.0, 2.11
  and 3.4 at L7's first batch, on 3.6 in the same month, on 0.3 at L8 and on 3.7 only at L8's
  tollgate, each by a session's reading and none by a test or a list · authority: tollgate L8
  (`touchstone-learn/docs/evidence/L8/verdict.md`), ruled by the owner by dialog 2026-12-25.
```

## Check

`git hash-object CONSTITUTION.md` gives `a546504e18e23809c259d101fb928ab9af1bee6a` when the hash before was
the one expected. If it was and this is not, stop and report: do not commit.

`git diff --stat` shows `CONSTITUTION.md` and nothing else.

## Commit and push

1. `git add CONSTITUTION.md docs/briefs/A24-library-claims.md`. Stage nothing else; never
   `git add -A` or `git add .`.
2. `git diff --cached --name-only` lists exactly those two files.
3. Commit what is staged, and only that, with this message:

```
Record amendment A24: a sentence on what the library has is listed with its release

Proposed by L8's tollgate and adopted by the owner on 2026-12-25: I1 gains a
sentence, so that the milestone that vendors a later release re-reads every
such row of a page's claim map.
```

4. `git push origin main`. If the push is refused because `origin/main` has moved, stop and
   report: do not pull, rebase or force.

## Report

`git status --short` before and after; the file's hash before and after; the commit's hash;
`git show --stat HEAD`; whether the push went through; CI's state on the new commit if it has
one yet; and which model ran this.
