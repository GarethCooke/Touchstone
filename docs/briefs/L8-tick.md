# L8: the tick — brief

For Claude Code in `Touchstone`, Sonnet 5.6, effort low, ultracode off, one session. Written
2026-12-26 by the session orchestrating v2 (claude-fable-5-2), after the owner merged
`touchstone-learn` pull requests #35 and #36 (the tollgate's defects) and signed L8 off.

## Why

L8's exit is that every Part 4 page is `published`, every check is answerable, no placeholder
text is left, no published page says the library lacks what it now has, and the owner has ruled
every choice a batch published as not yet ruled. Its tollgate is a fresh review plus the owner.
The review gave PASS WITH DEFECTS on 2026-12-25; its four defects are closed on production; the
owner has signed off. By I18 the tick is the owner's, and he makes it by running this.

Nothing here is code. One file changes, by two exact replacements.

## Before anything

1. `git status --short`. This brief is untracked. An untracked `Claude outputs/`, `.claude/`
   or `out/` is not yours: leave it alone, keep it out of the commit, and go on. If it lists
   anything else, stop and report. Keep this output for the report.
2. `git diff --cached --name-only` prints nothing. If anything is staged, stop and report.
3. `git fetch origin`. The folder is on `main`, and `git rev-parse HEAD` equals
   `git rev-parse origin/main`, which is `a3f3634f52094f9c81f0a39b7c65a3369dba8628`. If the
   folder is behind `origin/main`, `git merge --ff-only origin/main` and go on. If `origin/main`
   is some other commit, go on only if the hash in step 4 is the one expected, and report the
   commit.
4. `git hash-object ROADMAP.md` is `d3e33de65cc013402e3c20924b1cbf6b924c3816`. If it is
   anything else, go on only if each Replace block below is still found exactly once, and
   report the hash.

## The two edits

Both are in `ROADMAP.md`. Each Replace block must be found exactly once; if one is not, stop
and report. Change nothing else: no rewrapping, no other line, the file's line endings as they
are.

### 1. The heading

Replace:

```
### ☐ L8 — Part 4 complete
```

With:

```
### ☑ L8 — Part 4 complete
```

### 2. The "Passed" paragraph, after L8's last line

Replace:

```
**Tollgate:** F — claims review of Part 4, plus owner. **Executor:** Opus. **Size:** one to two
sessions.

### ☐ P3 — The portal follows
```

With:

```
**Tollgate:** F — claims review of Part 4, plus owner. **Executor:** Opus. **Size:** one to two
sessions.
**Passed** 2026-12-26 — evidence: `touchstone-learn/docs/evidence/L8/`. The Part 4 checkpoint,
its row on the index and the README's counts were merged by the owner (pull request #33,
2026-12-25), with his answers to the checkpoint's ten items, the recommendation on each (#34).
The tollgate, a fresh Fable session that built and audited none of Part 4, gave PASS WITH
DEFECTS on 2026-12-25 (`verdict.md` in the evidence): no defect in a number, a derivation or a
statement of what the library does on 4.1 to 4.6 or the checkpoint, and four defects elsewhere,
two medium and two low. The owner ruled on each, the recommendation every time, and the four
are closed (#35 and #36, merged 2026-12-26): 3.7 no longer says that the library's reference
values come from two scripts and two files; the correct option of each of the checkpoint's five
questions is reworded as the review asked, he ruled the five rewordings, and a test holds the
checkpoint, and any check written from now on, to that form; the pack has its diff, its entries
in P7's form and the verdict. Every choice a batch published as not yet ruled is ruled (A23).
The orchestrating session, which built none of it, audited the four pull requests from their
commits before their merges, with every mode of the browser check on both builds, and read
production after the merges. Amendment A24 came of the review. The owner signed off on
2026-12-26. Later work, by his ruling: the options of 28 earlier checks are to be reworded to
the same form, and the first milestone to vendor a later release makes A24's sweep.

### ☐ P3 — The portal follows
```

## Check

`git hash-object ROADMAP.md` gives `78199a51db5749254605e8eabbe5ef6f98f7b8cb` when the hash before was
the one expected. If it was and this is not, stop and report: do not commit.

`git diff --stat` shows `ROADMAP.md` and nothing else.

## Commit and push

1. `git add ROADMAP.md docs/briefs/L8-tick.md`. Stage nothing else; never `git add -A` or
   `git add .`.
2. `git diff --cached --name-only` lists exactly those two files.
3. Commit what is staged, and only that, with this message:

```
Tick L8: Part 4 complete

Passed 2026-12-26: the Part 4 checkpoint is published; the tollgate gave PASS
WITH DEFECTS, and its four defects are closed (touchstone-learn pull requests
#33 to #36, merged by the owner); the owner signed off. Evidence:
touchstone-learn/docs/evidence/L8/.
```

4. `git push origin main`. If the push is refused because `origin/main` has moved, stop and
   report: do not pull, rebase or force.

## Report

`git status --short` before and after; the hash of `ROADMAP.md` before and after; the commit's
hash; `git show --stat HEAD`; whether the push went through; CI's state on the new commit if
it has one yet; and which model ran this.
