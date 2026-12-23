# L10: the tick — brief

For Claude Code in `Touchstone`, Sonnet 5.6, effort low, ultracode off, one session. Written
2026-12-23 by the session orchestrating v2 (claude-fable-5-2), after the owner merged pull
request #26, "L10: Search", in `touchstone-learn`.

## Why

L10's tollgate is V, plus the owner's read of the preview. The orchestrating session audited
both batches from their commits, the owner tried the search on the preview and merged, and
production was read after the merge. By I18 the tick is the owner's, and he makes it by
running this.

Nothing here is code. One file changes, by two exact replacements.

## Before anything

1. `git status --short`. This brief is untracked. An untracked `Claude outputs/` or `.claude/`
   is the desktop app's: leave it alone, keep it out of the commit, and go on. If it lists
   anything else, stop and report. Keep this output for the report.
2. `git diff --cached --name-only` prints nothing. If anything is staged, stop and report.
3. `git fetch origin`. The folder is on `main`, and `git rev-parse HEAD` equals
   `git rev-parse origin/main`, which is `3ef8d952916578269bbd8dfdfb6cde5ea71ff48f`. If the
   folder is behind `origin/main`, `git merge --ff-only origin/main` and go on. If `origin/main`
   is some other commit, go on only if the hash in step 4 is the one expected, and report the
   commit.
4. `git hash-object ROADMAP.md` is `5440a17706272ea9e7c1355d1ec4b4542cf92bcc`. If it is
   anything else, go on only if each Replace block below is still found exactly once, and
   report the hash.

## The two edits

Both are in `ROADMAP.md`. Each Replace block must be found exactly once; if one is not, stop
and report. Change nothing else: no rewrapping, no other line, the file's line endings as they
are.

### 1. The heading

Replace:

```
### ☐ L10 — Search
```

With:

```
### ☑ L10 — Search
```

### 2. The "Passed" paragraph, after L10's last line

Replace:

```
**Tollgate:** V, plus the owner's read of the preview. **Executor:** Opus. **Size:** one to two
sessions.

## Later (enters only by amendment, constitution I21)
```

With:

```
**Tollgate:** V, plus the owner's read of the preview. **Executor:** Opus. **Size:** one to two
sessions.
**Passed** 2026-12-23 — evidence: `touchstone-learn/docs/evidence/L10/`. Built in two batches,
by the briefs `docs/briefs/L10-search.md` and `docs/briefs/L10-search-2.md`, each audited from
its commits; the owner read the preview and merged pull request #26 on 2026-12-23. By his
rulings of 2026-12-22 the second batch went past the deliverables above: Enter in the search
field opens a page of all the results at `/search`, which is outside the curriculum, the
sitemap and the index, with the query carried in memory and never in an address; a ledger
row's result shows its symbol typeset; and entries with the query's words together, in the
order typed, come first within each kind of match. The index is 157 KB compressed, against the
300 KB the briefs state. Found and not fixed, for a brief of its own: three older parts of
`scripts/browser-check.mjs` (`options`, `checkpoints` and the `controls` look of `launch`)
have not matched the site since L9 rebuilt the index.

## Later (enters only by amendment, constitution I21)
```

## Check

`git hash-object ROADMAP.md` gives `fb8ca8f72b3d4577e10f1687590b56667637029b` when the hash before was
the one expected. If it was and this is not, stop and report: do not commit.

`git diff --stat` shows `ROADMAP.md` and nothing else.

## Commit and push

1. `git add ROADMAP.md docs/briefs/L10-tick.md`. Stage nothing else; never `git add -A` or
   `git add .`.
2. `git diff --cached --name-only` lists exactly those two files.
3. Commit what is staged, and only that, with this message:

```
Tick L10: search

Passed 2026-12-23: both batches audited from their commits, the owner read the
preview and merged touchstone-learn pull request #26. Evidence:
touchstone-learn/docs/evidence/L10/.
```

4. `git push origin main`. If the push is refused because `origin/main` has moved, stop and
   report: do not pull, rebase or force.

## Report

`git status --short` before and after; the hash of `ROADMAP.md` before and after; the commit's
hash; `git show --stat HEAD`; whether the push went through; CI's state on the new commit if
it has one yet; and which model ran this.
