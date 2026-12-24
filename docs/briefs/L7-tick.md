# L7: the tick — brief

For Claude Code in `Touchstone`, Sonnet 5.6, effort low, ultracode off, one session. Written
2026-12-24 by the session orchestrating v2 (claude-fable-5-2), after the owner merged
`touchstone-learn` pull requests #30 (4.5 and 4.6 with D13) and #31 (three sentences).

## Why

L7's exit is that pages 4.1 to 4.6 are `published`, each batch having met I1, I5, I6 and I9 and
gone to production only by the owner's merge. All six are on production. The orchestrating
session audited every batch from its commits and read production after each merge. By I18
the tick is the owner's, and he makes it by running this.

Nothing here is code. One file changes, by two exact replacements.

## Before anything

1. `git status --short`. This brief is untracked. An untracked `Claude outputs/`, `.claude/`
   or `out/` is not yours: leave it alone, keep it out of the commit, and go on. If it lists
   anything else, stop and report. Keep this output for the report.
2. `git diff --cached --name-only` prints nothing. If anything is staged, stop and report.
3. `git fetch origin`. The folder is on `main`, and `git rev-parse HEAD` equals
   `git rev-parse origin/main`, which is `a8f4a5debb22ffd6c49b8a543f74abf0d0142abb`. If the
   folder is behind `origin/main`, `git merge --ff-only origin/main` and go on. If `origin/main`
   is some other commit, go on only if the hash in step 4 is the one expected, and report the
   commit.
4. `git hash-object ROADMAP.md` is `7ca4634264551be9a8f48c4dff33619397e4a223`. If it is
   anything else, go on only if each Replace block below is still found exactly once, and
   report the hash.

## The two edits

Both are in `ROADMAP.md`. Each Replace block must be found exactly once; if one is not, stop
and report. Change nothing else: no rewrapping, no other line, the file's line endings as they
are.

### 1. The heading

Replace:

```
### ☐ L7 — Part 4, page by page
```

With:

```
### ☑ L7 — Part 4, page by page
```

### 2. The "Passed" paragraph, after L7's last line

Replace:

```
build it, before he merges it; his review follows publication.
**Executor:** Opus. **Size:** one to two sessions a batch.

### ☐ L8 — Part 4 complete
```

With:

```
build it, before he merges it; his review follows publication.
**Executor:** Opus. **Size:** one to two sessions a batch.
**Passed** 2026-12-24 — evidence: `touchstone-learn/docs/evidence/L7/`. Pages 4.1 to 4.6 are
`published`, in three sets, each merged by the owner: 4.2 and 4.4 with D12, the library at
1.2.0 and Part 4 on the index (pull request #25, 2026-12-22, after his read of the preview);
4.1 and 4.3 (#28, 2026-12-24); 4.5 and 4.6 with D13 (#30, 2026-12-24). The owner ruled every
item of the three sets of drafts, 44, 21 and 32, the recommendation on each; the last 32 he
ruled after the drafts were made and before their batch was merged, under A23. From the second
set on a batch did not wait for his read of the preview. Each batch was audited from its
commits by the orchestrating session, which built none of them: the first three before their
merge, the fourth after it, the fifth before it, the last two with every mode of the browser
check on both builds; production was read after each merge. Three sentences that the last pages
made wrong or unclear on 0.3 and 4.1 were ruled by him and corrected (#31, 2026-12-24). Left
for L8: the checkpoint; the figures' labels and spoken descriptions and two links on 4.1 and
4.3, which no item covered and he has not ruled; and the README's count of pages.

### ☐ L8 — Part 4 complete
```

## Check

`git hash-object ROADMAP.md` gives `d3e33de65cc013402e3c20924b1cbf6b924c3816` when the hash before was
the one expected. If it was and this is not, stop and report: do not commit.

`git diff --stat` shows `ROADMAP.md` and nothing else.

## Commit and push

1. `git add ROADMAP.md docs/briefs/L7-tick.md`. Stage nothing else; never `git add -A` or
   `git add .`.
2. `git diff --cached --name-only` lists exactly those two files.
3. Commit what is staged, and only that, with this message:

```
Tick L7: Part 4, page by page

Passed 2026-12-24: pages 4.1 to 4.6 are published, with D12 and D13, in three
sets the owner merged (touchstone-learn pull requests #25, #28 and #30), each
batch audited from its commits. Evidence: touchstone-learn/docs/evidence/L7/.
```

4. `git push origin main`. If the push is refused because `origin/main` has moved, stop and
   report: do not pull, rebase or force.

## Report

`git status --short` before and after; the hash of `ROADMAP.md` before and after; the commit's
hash; `git show --stat HEAD`; whether the push went through; CI's state on the new commit if
it has one yet; and which model ran this.
