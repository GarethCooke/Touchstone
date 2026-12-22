# A22 and L10: a search for the site — brief

For Claude Code in `Touchstone`, Sonnet 5.5, effort low, ultracode off, one session. Written
2026-12-22 by the session orchestrating v2 (claude-fable-5-2).

## Why

On 2026-12-22 the owner ruled, on the page "Search entry rulings", that the tutorial site gains
a search, as a new milestone L10, entered by amendment A22. `ROADMAP.md` and `CONSTITUTION.md`
are the owner's (I18), and he makes the edit by running this.

Nothing here is code. Two files change, by three exact replacements.

**This folder is shared with an open study session, S14.** Its work is in the folder,
uncommitted: files under `experiments/` and, later, under `docs/evidence/S14/`, some untracked
and some modified. None of it is yours. Do not edit, stage, commit, stash, restore or delete
any of it, and do not switch the folder's branch.

## Before anything

1. `git status --short`. This brief is untracked. Anything else it lists must be under
   `experiments/` or `docs/evidence/S14/`: that is S14's, and stays exactly as it is. If it
   lists anything outside those two places, or lists `ROADMAP.md` or `CONSTITUTION.md`, stop
   and report. Keep this output for the report.
2. `git diff --cached --name-only` prints nothing. If anything is staged, stop and report.
3. `git fetch origin`. The folder is on `main`, and `git rev-parse HEAD` equals
   `git rev-parse origin/main`. If not, stop and report both values: do not pull or merge.
4. `git hash-object ROADMAP.md CONSTITUTION.md`. Record both. They are expected to be
   `bd28ec7c17849f1d6b28a65a2a328f3b172bca8b` and `6441b4b355e4caa23edc0759795a5b1f3a2cf60c`.
   If S14 has closed and ticked itself in `ROADMAP.md` since this was written, the first will
   differ: go on only if every Replace block below is still found exactly once, and report
   both hashes.

## The three edits

Each Replace block must be found exactly once in its file; if one is not, stop and report.
Change nothing else: no rewrapping, no other line, the files' line endings as they are.

### 1. `ROADMAP.md`, the dependency map

Replace:

```
| L9 | site-kit `v1.0.0` tagged; A21 |
```

With:

```
| L9 | site-kit `v1.0.0` tagged; A21 |
| L10 | A22; the first batch of L7 merged |
```

### 2. `ROADMAP.md`, the new section, before "Later"

Replace:

```
## Later (enters only by amendment, constitution I21)
```

With:

```
## Search (A22)

### ☐ L10 — Search
**Entry:** A22; the first batch of L7 merged.
**Deliverables:** a search of the published site, in the top bar on every page, with its
results in a panel under the bar; an index made at build time from the pages that build
publishes (titles, the index's summaries, section headings, running text and the notation
ledger's rows; no code blocks, checks or demos), matched in the reader's browser by the site's
own code; a result that names its page and section, shows the line that matched and opens the
page at that section; the brief `docs/briefs/L10-search.md`.
**Exit:** every result's address is a route with that heading, and no `draft` or `tbc` page is
anywhere in production's index (I9); no check's options, feedback or key is in the index;
every word the search shows that is not the site's own text is the brief's (I13); nothing a
reader types leaves the browser, and analytics still sends no event (I8); no package is added
to the site (I19); the index within the size the brief states; usable by keyboard, and at 390
and 320 px, light and dark (I22); production unchanged until the owner merges.
**Tollgate:** V, plus the owner's read of the preview. **Executor:** Opus. **Size:** one to two
sessions.

## Later (enters only by amendment, constitution I21)
```

### 3. `CONSTITUTION.md`, the amendment log's last entry

The Replace block is the last line of the file.

Replace:

```
  (`touchstone-learn/docs/briefs/L9-reading-layout.md`).
```

With:

```
  (`touchstone-learn/docs/briefs/L9-reading-layout.md`).
- **A22** · 2026-12-22 · ROADMAP · the roadmap has no milestone for searching the site →
  ROADMAP gains L10, a search of the published site that runs in the reader's browser over an
  index made at build time, with no addition to the stack (I19) and nothing a reader types
  leaving the browser (I8); no invariant changes · reason: with Part 4 under way the site has
  30 pages and 4 checkpoints, more than its index makes it easy to find a term in ·
  authority: owner, rulings of 2026-12-22 ("Search entry rulings").
```

## Check

`git hash-object ROADMAP.md CONSTITUTION.md` gives
`5440a17706272ea9e7c1355d1ec4b4542cf92bcc` and `d87e98416970daa36b96dba9222b10fd97326152` when the hashes before were the two expected. If they were and
these are not, stop and report: do not commit.

`git diff --stat` shows `ROADMAP.md` and `CONSTITUTION.md` and nothing else that is not S14's.

## Commit and push

1. `git add ROADMAP.md CONSTITUTION.md docs/briefs/L10-search-roadmap.md`. Stage nothing else;
   never `git add -A` or `git add .`.
2. `git diff --cached --name-only` lists exactly those three files.
3. Commit what is staged, and only that, with this message:

```
Record amendment A22 and milestone L10

The roadmap gains L10, a search of the published site, entered by amendment A22
(the owner's "Search entry rulings" of 2026-12-22). No invariant changes.
```

4. `git push origin main`. If the push is refused because `origin/main` has moved, stop and
   report: do not pull, rebase or force.

## Report

`git status --short` before and after (S14's entries must be the same in both); the two
hashes before and after; the commit's hash; `git show --stat HEAD`; whether the push went
through; and CI's state on the new commit if it has one yet.
