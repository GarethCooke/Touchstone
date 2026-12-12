# T8: the tick, and amendment A20 — brief

For Claude Code in `Touchstone`, Sonnet 5.5, effort low, ultracode off, one session. Written
2026-12-12 by the session orchestrating v2 (claude-fable-5-2), to run after the owner has merged
pull request #15, "T8: the fit and the surface".

## Why

T8's tollgate is F. A fresh Fable session gave PASS WITH DEFECTS at `fc1058b` on 2026-12-11,
with six defects; all six were closed on the branch in three commits ending at `d4dcb02`, and
the orchestrating session audited them from the commits on 2026-12-12. The verdict is
`docs/evidence/T8/verdict.md`, and what was done about it is `docs/evidence/T8/tollgate.md`.
By I18 the tick is the owner's, and he makes it by running this.

The same verdict proposed amendment A20 to §6, and the owner adopted it on 2026-12-12. By the
constitution's own rule only a tollgate's verdict or the owner amends it; he records it by
running this.

Nothing here is code. Two files change: `ROADMAP.md` in two places and `CONSTITUTION.md` in
two places.

## Before anything

1. `git status --short` shows this brief, untracked, and nothing else. An untracked
   `Claude outputs/` is the desktop app's: leave it alone, keep it out of the commit, and go on.
   If anything else is modified or untracked, stop and report.
2. `git fetch origin`, `git switch main`, `git merge --ff-only origin/main`.
3. The merge is there and is nothing but the pull request:
   - `git rev-parse "HEAD^{tree}"` is `7237068cd5b23346b798ad9908b68374ca415f50`, the tree of
     `d4dcb02`;
   - `git rev-parse HEAD^1` is `af1b934ac92254c029b8b07ebc95c90993aaef5e`.

   If either is anything else, stop and report both values: the pull request is not merged, or
   `main` has something more.
4. `git hash-object ROADMAP.md` is `57fef21c0b1144ab241b8a05a3d5aaf76286713d`, and
   `git hash-object CONSTITUTION.md` is `3615c069322794ce77d66c8408436c151268f04f`.

## The four edits

Each is an exact replacement. If a Replace block is not found exactly once, stop and report.
Change nothing else: no rewrapping, no other line, each file's line endings as they are.

### 1. `ROADMAP.md`: the heading

Replace:

```
### ☐ T8 — The fit and the surface
```

With:

```
### ☑ T8 — The fit and the surface
```

### 2. `ROADMAP.md`: the pointer, after T8's last line

Replace:

```
quoted strike and expiry reprices the quote within a stated tolerance; every v1 test passes
unchanged.
**Tollgate:** F. **Executor:** Opus. **Size:** two to three sessions.
```

With:

```
quoted strike and expiry reprices the quote within a stated tolerance; every v1 test passes
unchanged.
**Tollgate:** F. **Executor:** Opus. **Size:** two to three sessions.
**Passed** 2026-12-12 — evidence: `docs/evidence/T8/`, with the verdict in `verdict.md` and
what was done about it in `tollgate.md`. The owner answered nine entry rulings before anything
was built; the two briefs record them. Given quotes that are exactly one of the slices the
tests sample, the fit returns the slice's five numbers within 3.6e-12, against 1e-9. On the
generated market its volatilities are within 0.00083 of every quote, against 0.001, and within
2.3e-6 of QuantLib's own fit, against 1e-4. The sign of the gap in total variance is the sign
of the calendar spread of closed-form prices at all 20,010 points compared. Each of the 81
quotes is repriced from the fitted surface within 0.0135 in price on a spot of 100, against
0.02. Every line the v1 tests print is unchanged. The tollgate (Fable, 2026-12-11) gave PASS
WITH DEFECTS, six defects, each closed on the branch before the merge; on one of them the
owner ruled that the fit keeps refusing below a floor of zero on `a`. The owner merged `m/T8`
(pull request #15).
```

### 3. `CONSTITUTION.md`, §6: A20

Replace:

```
A tollgate session reads only what the prompt names; it MUST NOT re-read the codebase unless
a defect requires it. In a chat tollgate the owner uploads the evidence files or connects the
repo. The owner saves the verdict as `docs/evidence/<milestone>/verdict.md`. FAIL returns
the milestone to the executor with the defect list as its work order.
```

With:

```
A tollgate session reads only what the prompt names; it MUST NOT re-read the codebase unless
a defect requires it. Where a milestone's deliverables include a claims map, following each
row to the test or file it names, and building and running the suite, is reading that a
criterion needs. In a chat tollgate the owner uploads the evidence files or connects the
repo. The owner saves the verdict as `docs/evidence/<milestone>/verdict.md`. FAIL returns
the milestone to the executor with the defect list as its work order.
```

### 4. `CONSTITUTION.md`, §8: the log

Replace:

```
  10 December 2026: Part 3 ends at a surface the library does not have · authority: owner, v2
  entry rulings, 2026-12-10.
```

With:

```
  10 December 2026: Part 3 ends at a surface the library does not have · authority: owner, v2
  entry rulings, 2026-12-10.
- **A20** · 2026-12-12 · §6 · a tollgate session reads only what the prompt names and does
  not re-read the codebase unless a defect requires it → the same, and where a milestone's
  deliverables include a claims map, following each row to the test or file it names, and
  building and running the suite, is reading that a criterion needs · reason: T5's tollgate
  recorded this departure and left the question to the owner; T8's handover asked for the
  same review, and four of T8's six defects could not have been found from the pack ·
  authority: tollgate T8, ruled by the owner 2026-12-12.
```

## One commit, on `main`

`git hash-object ROADMAP.md` is now `4a56e311ef4ad51d8b3011c032356620663df7bd`, and
`git hash-object CONSTITUTION.md` is now `4e289b455aa83b9c4dfa2b0086010fdfd0425e32`. If either is not,
stop and report: do not commit.

Commit `ROADMAP.md`, `CONSTITUTION.md` and this brief, unedited, as `docs/briefs/T8-tick.md`.
The message, in full; add your own attribution lines after it, as your instructions give them,
and nothing else:

```
ticked milestone: T8 — The fit and the surface

T8's tollgate is a Fable review (F). Its verdict, PASS WITH DEFECTS at
fc1058b on 2026-12-11, is docs/evidence/T8/verdict.md; the six defects
were closed on the branch, and docs/evidence/T8/tollgate.md records
each. The evidence pack proves the five exit criteria: an exact slice
returned by the fit, the generated market's quotes and QuantLib's own
fit matched in volatility, the calendar test agreeing in sign with
closed-form prices, each quote repriced from the surface, and every v1
test unchanged. The orchestrating session audited both batches and the
defects' closure from their commits, and the owner merged pull request
#15.

ROADMAP.md: T8 ticked, with its evidence. T9, bound and released, is
next.

CONSTITUTION.md: amendment A20, proposed by T8's tollgate and adopted by
the owner on 2026-12-12. Where a milestone's deliverables include a
claims map, a tollgate session may follow each row to its test or file
and build and run the suite.

docs/briefs/T8-tick.md is the brief.
```

Push `main`.

## Report

1. The commit's hash, `git hash-object ROADMAP.md` and `git hash-object CONSTITUTION.md`.
2. The merge commit's hash and date (`git log -1 --format='%H %cs' HEAD^`).
3. CI's run on the new commit, with each job's result.
