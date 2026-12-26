# P3: the tick — brief

For Claude Code in `Touchstone`, Sonnet 5.6, effort low, ultracode off, one session. Written
2026-12-26 by the session orchestrating v2 (claude-fable-5-2), after the owner merged
`garethcooke-portfolio` pull request #21 (the card, its panels and the architecture page).

## Why

P3's exit is that the portfolio's `npm run check:writeups` reports the architecture page
current, and that the card says nothing the tutorial does not show. Both hold on
garethcooke.com. P3 is the last milestone of v2. By I18 the tick is the owner's, and he makes it
by running this.

Nothing here is code. One file changes, by two exact replacements.

## Before anything

1. `git status --short`. This brief is untracked. An untracked `Claude outputs/`, `.claude/`
   or `out/` is not yours: leave it alone, keep it out of the commit, and go on. If it lists
   anything else, stop and report. Keep this output for the report.
2. `git diff --cached --name-only` prints nothing. If anything is staged, stop and report.
3. `git fetch origin`. The folder is on `main`, and `git rev-parse HEAD` equals
   `git rev-parse origin/main`, which is `7a923ec61c939283ecb184a7b93dcde1d47355a4`. If the
   folder is behind `origin/main`, `git merge --ff-only origin/main` and go on. If `origin/main`
   is some other commit, go on only if the hash in step 4 is the one expected, and report the
   commit.
4. `git hash-object ROADMAP.md` is `78199a51db5749254605e8eabbe5ef6f98f7b8cb`. If it is
   anything else, go on only if each Replace block below is still found exactly once, and
   report the hash.

## The two edits

Both are in `ROADMAP.md`. Each Replace block must be found exactly once; if one is not, stop
and report. Change nothing else: no rewrapping, no other line, the file's line endings as they
are.

### 1. The heading

Replace:

```
### ☐ P3 — The portal follows
```

With:

```
### ☑ P3 — The portal follows
```

### 2. The "Passed" paragraph, after P3's last line

Replace:

```
**Tollgate:** V. **Executor:** Opus via a portal brief. **Size:** one session.

## The reading layout (A21)
```

With:

```
**Tollgate:** V. **Executor:** Opus via a portal brief. **Size:** one session.
**Passed** 2026-12-26 — evidence: `garethcooke-portfolio/docs/briefs/P3-touchstone-portal.md`, the
brief and its session log. Self-verified. The owner ruled twelve entry items that day, the
proposal on each: the card says five parts, the parts that have pages; its new words, each taken
from `ARCHITECTURE.md`; and the architecture page refreshed by the portfolio's own command. One
brief, run by Opus 5.6, in three commits: `/touchstone/architecture` refreshed over
`c81d6ba..7a923ec` to the document at 1.2.0; the card at five parts, with the volatility surface,
version 1.2.0 and the timings of 2026-12-13; its panels with a fifth part and nine timings.
`npm run check:writeups` reports the page current, at `cf4ea1d`, the last commit to touch
`ARCHITECTURE.md`. The orchestrating session, which built none of it, audited the branch from
its commits before the merge: the card's file by its hash, every number on the page against the
document in both directions, and the rendered text of the site's 22 pages before and after. The
owner merged pull request #21, and garethcooke.com was read after it. With P3, v2 is complete.

## The reading layout (A21)
```

## Check

`git hash-object ROADMAP.md` gives `138c486952e5da498baae238e09f92720873fca3` when the hash before was
the one expected. If it was and this is not, stop and report: do not commit.

`git diff --stat` shows `ROADMAP.md` and nothing else.

## Commit and push

1. `git add ROADMAP.md docs/briefs/P3-tick.md`. Stage nothing else; never `git add -A` or
   `git add .`.
2. `git diff --cached --name-only` lists exactly those two files.
3. Commit what is staged, and only that, with this message. Your session's `Co-Authored-By`
   line may follow it, as the earlier ticks carry one:

```
Tick P3: the portal follows

Passed 2026-12-26: the Touchstone card and /touchstone/architecture on
garethcooke.com are at the library's 1.2.0 and the tutorial's five parts
(garethcooke-portfolio pull request #21, merged by the owner). Evidence: the
session log of garethcooke-portfolio/docs/briefs/P3-touchstone-portal.md.
With P3, v2 is complete.
```

4. `git push origin main`. If the push is refused because `origin/main` has moved, stop and
   report: do not pull, rebase or force.

## Report

`git status --short` before and after; the hash of `ROADMAP.md` before and after; the commit's
hash; `git show --stat HEAD`; whether the push went through; CI's state on the new commit if
it has one yet; and which model ran this.
