# L7 and L8: Part 4 is published page by page — brief

For Claude Code in `Touchstone`, Sonnet 5.5, effort low, ultracode off, one session. Written
2026-12-21 by the session orchestrating v2 (claude-fable-5-2).

## Why

On 2026-12-21 the owner ruled that Part 4 is published a batch of pages at a time, with the
rest of the Part on the index as `tbc` rows, and not all at once at L8. It is L7's entry
ruling: `ROADMAP.md`'s v2 section says each milestone's entry rulings may change what is
written there. `ROADMAP.md` is the owner's (I18), and he makes the edit by running this.

Nothing here is code. One file changes, by four exact replacements.

**This folder is shared with an open study session, S14.** Its work is in the folder,
uncommitted: files under `experiments/` and, later, under `docs/evidence/S14/`, some untracked
and some modified. None of it is yours. Do not edit, stage, commit, stash, restore or delete
any of it, and do not switch the folder's branch.

## Before anything

1. `git status --short`. This brief is untracked. Anything else it lists must be under
   `experiments/` or `docs/evidence/S14/`: that is S14's, and stays exactly as it is. If it
   lists anything outside those two places, or lists `ROADMAP.md`, stop and report. Keep this
   output for the report.
2. `git diff --cached --name-only` prints nothing. If anything is staged, stop and report.
3. `git fetch origin`. The folder is on `main`, and `git rev-parse HEAD` equals
   `git rev-parse origin/main`. If not, stop and report both values: do not pull or merge.
4. `git hash-object ROADMAP.md`. Record it. It is expected to be
   `383a069f09212e0dc835bf85646d390d95396028`.

## The four edits, all in `ROADMAP.md`

Each Replace block must be found exactly once; if one is not, stop and report. Change nothing
else: no rewrapping, no other line, the file's line endings as they are. One of the lines is
long; it is a single line of a table.

### 1. The order

Replace:

```
**Order:** T7 → T8 → T9, with S12–S14 and the drafts beside T9 → L7 → L8 → P3.
Fable-review tollgates, two: T8 and L8.
```

With:

```
**Order:** T7 → T8 → T9 → L7, a batch of pages at a time, with S12–S14 and the drafts beside
it → L8 → P3. Fable-review tollgates, two: T8 and L8.
```

### 2. What L7 needs

Replace:

```
| L7 | T9, S12–S14, Fable drafts for 4.1–4.6 |
```

With:

```
| L7 | T9; for each batch of pages, its ruled Fable drafts and the study session of any of 4.2, 4.4 and 4.5 in it |
```

### 3. L7

Replace:

```
### ☐ L7 — Part 4 on the preview
**Entry:** T9, S12–S14, and Fable drafts for 4.1–4.6 that the owner has ruled.
**Deliverables:** pages 4.1–4.6 as `draft`, under `/volatility-surface`; D12, an SVI slice
with the distribution it implies; D13, quotes, the fitted surface and the two tests; the
library vendored at 1.2.0.
**Exit:** every number on the six pages is held to a library test, a committed experiment or a
cited source (I1); each page has its check (I5); both demos run on the library's build and are
deterministic (I6); production is unchanged.
**Tollgate:** V, then the owner's read of the preview. **Executor:** Opus. **Size:** three to
four sessions.
```

With:

```
### ☐ L7 — Part 4, page by page
**Entry:** T9. A batch of pages enters when the owner has ruled its Fable drafts, and when S12,
S13 or S14 has closed for any of 4.2, 4.4 and 4.5 in it.
**Deliverables:** with the first batch, Part 4 on the index under `/volatility-surface`, its
other pages as `tbc` rows; the library vendored at 1.2.0; and the sentences on 0.0, 2.11 and
3.4 that Part 4 makes untrue. Each batch: its pages as `draft` on the preview, then `published`
when the owner has read them there. D12, an SVI slice with the distribution it implies, with
4.2 and 4.4; D13, quotes, the fitted surface and the two tests, with the pages it serves.
**Exit:** pages 4.1–4.6 are `published`. For every batch: every number on its pages is held to a
library test, a committed experiment or a cited source (I1); each page has its check (I5); its
demos run on the library's build and are deterministic (I6); no published page links to a page
that is not a route (I9); production changes only by the owner's merge of the batch.
**Tollgate:** V for each batch, then the owner's read of the preview, before he merges it.
**Executor:** Opus. **Size:** one to two sessions a batch.
```

### 4. L8

Replace:

```
### ☐ L8 — Part 4 published
**Entry:** L7.
**Deliverables:** the Part 4 checkpoint; pages 4.1–4.6 `published`; the index's paragraph; the
sentences on 2.11 and 3.4 that say the library has no surface; README current.
```

With:

```
### ☐ L8 — Part 4 complete
**Entry:** L7.
**Deliverables:** the Part 4 checkpoint; the index's paragraph; README current.
```

## One commit, on `main`

`git hash-object ROADMAP.md`: if it was `383a069f…` before, it is now
`bd28ec7c17849f1d6b28a65a2a328f3b172bca8b`, and if it is anything else, stop and report without
committing. If it was something else before and all four blocks were found once, go on, and
report both hashes with `git diff --stat`.

Stage two paths and nothing else:

```
git add ROADMAP.md docs/briefs/L7-page-by-page.md
```

`git diff --cached --name-only` must print exactly those two paths. Then commit what is staged,
with this message in full; add your own attribution lines after it, as your instructions give
them, and nothing else:

```
ROADMAP: Part 4 is published page by page (L7, L8)

The owner's ruling of 2026-12-21, as L7's entry ruling. A batch of
Part 4 pages enters L7 when he has ruled its drafts, goes to the
preview, and is published after his read of it, with the rest of the
Part on the index as tbc rows. The first batch is 4.2 and 4.4, with
D12. L8 becomes the close: the checkpoint, and the Fable review of
Part 4's claims, which stays where it was.

No word of the constitution changes, so this is not an amendment. I9
and I10 already govern each page's status; each batch has its tollgate
before the owner merges it (P6); L8 keeps its Fable review (section 6).

docs/briefs/L7-page-by-page.md is the brief.
```

`git push origin main`.

## Report

1. The commit's hash, and `git hash-object ROADMAP.md` before and after.
2. `git show --stat HEAD`: two files.
3. `git status --short` as it was at the start and as it is now. But for this brief, the two
   must be the same, line for line.
4. CI's run on the new commit, with each job's result.
