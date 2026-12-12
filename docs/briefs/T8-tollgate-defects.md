# T8 — the tollgate's six defects, and the close — brief

For Claude Code in `Touchstone`, Opus 5.5, effort high, ultracode off, one session. Written
2026-12-12 by the session orchestrating v2 (claude-fable-5-2), against `m/T8` at `fc1058b`.

## Why

T8's tollgate, a fresh Fable review under the constitution's §6, gave **PASS WITH DEFECTS** at
`fc1058b` on 2026-12-11: all five exit criteria met, nothing wrong in the library's arithmetic,
six defects. Five are words in the documents or the pack. The sixth is a refusal of the fit
that can be reached, that no test holds, and that the pack says cannot be reached. This brief
closes the six, shares two pieces of test code the owner has ruled are to be shared, saves the
verdict, and completes T8's rows. The pull request stays open and is not merged.

The verdict is in this folder, untracked, as `docs/evidence/T8/verdict.md`. Read it whole
before anything else: each defect below is its defect of the same number, and its own words
are the work order.

The owner ruled on 2026-12-12, by dialog:

- **The fit with a floor on `a` below zero keeps refusing.** The method does not change. A test
  holds the refusal, and the documents say when it happens.
- **The two repeats of T7's test code are shared.**

**No number the library returns changes in this brief.** The only change under `include/` and
`src/` is comments. `wasm/`, `CONSTITUTION.md`, `ROADMAP.md`, the version and every golden
file's bytes do not change.

## Read first (P1)

`docs/evidence/T8/verdict.md`; `CONSTITUTION.md` (§1, I20, P5, P7, §6); `ROADMAP.md`, T8;
`docs/evidence/T5/tollgate.md`, for the form of a pack's record of a tollgate's defects;
`docs/evidence/T8/summary.md`, `claims.md`, `review.md` and `batch-1/log.md`;
`ARCHITECTURE.md` §1, §4, §5, §6 and §10.1; `README.md`; `include/touchstone/svi_fit.hpp`;
`src/svi_fit.cpp`, from the search's end to the function's end; `tests/test_svi.cpp`.

## Before anything

1. `git status --short` shows this brief and `docs/evidence/T8/verdict.md`, both untracked, and
   an untracked `.claude/`. Nothing else. An untracked `Claude outputs/` is the desktop app's:
   leave it alone and keep it out of every commit. If anything else is modified or untracked,
   stop and report.
2. `sha256sum docs/evidence/T8/verdict.md` is
   `50e6ba45170430f52d89afa8e3e9a8363968efc2b5f16b8e5aa3c91082cada28`. If it is not, stop and
   report. Do not edit that file, now or later.
3. `.claude/worktrees/agent-a5697fb2d5e1353d6` is a locked worktree the last review left, at
   `0bbb0ea`. Remove it: `git worktree unlock .claude/worktrees/agent-a5697fb2d5e1353d6`, then
   `git worktree remove --force .claude/worktrees/agent-a5697fb2d5e1353d6`. Remove
   `.claude/worktrees` and `.claude` only if each is then empty. If your own review leaves a
   worktree behind at the end of this session, remove it the same way before you report.
4. `git fetch origin`, `git switch m/T8`, `git merge --ff-only origin/m/T8`. `git rev-parse HEAD`
   is `fc1058b28a43c66b3899cbe9ddbeba202a98e72d`. If it is anything else, stop and report.
5. Build and run the whole native suite as it stands on each compiler you have, and keep the
   whole binary's output: it is the baseline for section G.

## Standing rules

As in `docs/briefs/T8-batch-2-surface.md`: no repeated code, in the tests as in the library;
comments give the reasoning and name no milestone, tollgate, ruling, brief or date; every
claim a document makes has a row in the claims map, and the row's test or file holds what the
sentence says and no more.

**The register these defects are against** (§1): a sentence says what a test holds, of the
things the test holds it of. "Any", "every" and "exactly" are claims, and each needs a test
that holds it of all of what it names.

## A. Defect 1 — what the fit recovers

`ARCHITECTURE.md` §1 says the fit, "given quotes that are exactly a slice, returns its five
numbers within 1e-9". It is held on six slices from eight sets of quotes, and it is false of
others.

1. **The sentence says what is held:** quotes that are exactly one of the slices the tests
   sample, each inside the fit's limits. The verdict gives a wording; the sentence is yours, in
   the document's manner.
2. **"What is not" gains two statements,** each held by a test:
   - A slice outside the limits is not recovered. The case "vogt, outside the limits, is not
     recovered" holds it.
   - Quotes that do not reach the slice's vertex fix the volatilities and not the five numbers.
     No test holds this yet: add one.
3. **The new test.** An exact slice whose vertex is beyond every quote. Found by the session at
   `fc1058b` on g++ 13.3: `(a, b, rho, m, sigma) = (0.01, 0.2, −0.6, 0.9, 0.05)`, an expiry of 1,
   nine quotes at `k` from −0.4 to 0.4 by 0.1. The fit returns every quoted volatility within
   2.3e-16 and the five numbers within 3.0e-8, not 1e-9. The test asserts the volatilities,
   within 1e-9, and prints the largest difference in the five numbers without asserting it:
   that figure is a stopping point's and will differ between builds. The document's sentence
   says what the test asserts, and quotes the printed figure as reported, if it quotes it at
   all.

   For scale, and for the pack only: of 3,000 random slices inside the default limits, sampled
   at 5 to 30 quotes, the session found 96 with a number out by more than 1e-9, the worst
   6.9e-7, every one with its vertex outside the quotes, and every quoted volatility within
   4.8e-14. The tollgate found 39 of 20,000, up to 1.9e-6. Neither count is a test, so neither
   goes in `ARCHITECTURE.md`.
4. **Row 188 of `claims.md` follows the sentence,** and new rows hold the two statements.
5. **The summary's row for this exit criterion names the slices as they are:** the four `skew-*`
   and `symmetric` at the market's strikes; `skew-365d`, `symmetric` and `fails-near-the-money`
   at the 41 wide strikes. Check that against the two test cases before you write it.

## B. Defect 2 — the fit with a floor on `a` below zero

**Ruled:** it keeps refusing. No change to the method.

What happens, confirmed by the session at `fc1058b`: with `min_a` below zero the inner limits
no longer keep the slice's own condition, a least total variance above zero, and the fit can
end on a slice `require_valid` refuses. It then throws `std::runtime_error`, "svi fit: the best
fit is not a valid slice: …". Nine quotes at `k` from 0 to 0.4 by 0.05 with total variance
`0.01 + k`, an expiry of 1: refused at a floor of −0.05, of −1 and of −0.001. At the default
floor of zero the same quotes are fitted: `a = 0`, `b = 0.50135584`, `rho = 0.999`,
`m = −0.00943308857`, `sigma = 0.005`, a largest error of 0.000675.

1. **A test that holds the refusal,** with its reason: those nine quotes at a floor of −0.05
   throw `std::runtime_error` whose message names the slice's condition; the same quotes at the
   default settings are fitted, and the report names the limits the answer sits on. The fitted
   numbers above are g++ 13.3's: assert what is stable and print the rest.
2. **`svi_fit.hpp`, the comment on `min_a`,** says the whole of it: below zero lets the fit
   reach a slice whose `a` is negative; the fit's limits then no longer guarantee a least total
   variance above zero; where the best fit found has none, the fit refuses, as the function's
   comment says, and does not look for a valid slice near it. Comments only.
3. **`ARCHITECTURE.md` §5,** "every limit on the slice is a straight line in them": bounded to
   the limits the fit holds, with the slice's own condition named as the one that is not a
   straight line, why the default floor makes it follow from the others, and what happens
   below a floor of zero. "What is not" in §1 may carry one sentence of it.
4. **The two statements in the pack are corrected in place:** `summary.md`'s "Found and not
   fixed" and `batch-1/log.md`'s "Not done" each say the fit's last checks cannot be reached.
   That holds for the wing check and not for `require_valid(slice)`. Say which is which, and
   that the second is now held by a test. Check the same of `batch-1/review.md`'s list of
   surviving mutants, and correct it if it says the same.
5. **The wing check.** The tollgate did not reach it. Leave it as it is; the pack keeps saying
   that no test reaches it, and why.

## C. Defect 3 — `std::runtime_error`

`ARCHITECTURE.md` §4 and §6's first rule say the library refuses with `std::invalid_argument`.
Six throws in the library are `std::runtime_error`: five at the end of `fit_svi_slice` (a
search out of evaluations; a best fit that is not a valid slice; a wing at or above its limit;
a best fit that cannot be valued at a quote; errors that overflow) and one in the scan both
tests share (a root search out of steps). Recount them from the code.

1. **§4 gains a sentence** saying which functions throw `std::runtime_error` and for what: a
   result the library will not return, as against an input it will not accept. §6's first rule
   stays true as written or is brought into line with it.
2. **A row in `claims.md`,** naming the test that holds each throw that a test holds, and
   saying plainly which no test reaches.
3. `wasm/binding.cpp` is not touched. What the binding does with these is the next milestone's.

## D. Defect 4 — units

1. `ARCHITECTURE.md` §1 and `README.md`: "within 0.02 in price, on a spot of 100", wherever the
   repricing tolerance stands as a bare 0.02.
2. `ARCHITECTURE.md` §1: "in volatility" on 0.001 and on 1e-4.
3. Look through both documents' new sentences for any other tolerance without its unit, and
   give it one. Rows 189, 191 and 246 follow.

## E. Defect 5 — the summary's row for criterion 5

The row gives both steps and names the line:

- the milestone's base, `af1b934`: 153 cases and 4,206,392 assertions, every line they print
  unchanged at `307d417` (batch 1's log has it);
- batch 2's step: the 183 cases of `307d417`, unchanged at `fc1058b`;
- the one line of a v1 test that was edited: `tests/test_american.cpp` line 342, `/ 365.0` to
  `/ touchstone::testing::days_per_year`, the same value, in `156f940`.

Then the same for this brief's own step (section G).

## F. Defect 6 — two rows of `claims.md`

- **Row 197** says "each end and the double beyond it, through every entry point". `price` is
  held at an expiry of 1.5, not at the double beyond an end.
- **Row 224** says "too steep exactly beyond where the line reaches 2". The test holds 0.01 of
  the way either side of it.

For each, make the row true by the more honest of two routes, and say which you took: extend
the test so that it holds what the row says, or reword the row to what the test holds. Row 197
is cheaply made true by a test. Row 224's "exactly" is not, at a point that is a quotient of
doubles: reword it.

## G. The two repeats of T7's test code

**Ruled:** shared. `review.md`, finding 9, parts (c) and (d):

- **(c)** the surface sweep's soundness checks (`stretches_sound` and the conditions round it)
  repeat the checks written inline in T7's sweep of slices;
- **(d)** `check_calendar`'s loop over stretches repeats `check_scan`'s.

One copy of each, called by T7's tests and by the surface's. T7's cases are edited in place.

**What must not change.** Keep the whole binary's output from "Before anything", and compare
after:

- every line printed by a test outside `tests/test_svi.cpp` is identical, line numbers
  included;
- every line printed by a test in `tests/test_svi.cpp` has the same text. Its line number may
  move if the edit cannot keep it; list each one that moves;
- the count of test cases only rises, and no case's name changes;
- every assertion T7's cases made is still made. If sharing changes the count of assertions,
  say by how much and why.

If either cannot be shared without weakening what T7's case holds, stop on that one, leave it
as it is, and report why.

## H. Small things the tollgate recorded

1. **`ARCHITECTURE.md` §5, "The join":** one line is 137 characters wide. Wrap it as the rest.
2. **A printed figure's digits depend on which cases ran before it.** A suite run alone prints
   3.22908e-13 and 1.93053e-15 where the whole binary prints 3.23e-13 and 1.93e-15: some
   earlier case leaves a stream's precision set. Find it. If it can be put right without
   changing any line the whole binary prints, do so. If putting it right would change a
   printed line, change nothing and report what you found: the pack quotes the whole binary's
   figures.

## I. The close

1. **`docs/evidence/T8/tollgate.md`,** in the form of T5's: the verdict in a paragraph; then a
   table, one row a defect, with where, what it was, what it is now, and the rows of
   `claims.md` that changed; then sections G and H, and what was left with its reason.
2. **`docs/evidence/T8/summary.md`:** a line at the top that the tollgate's verdict is
   `verdict.md` and what was done about it is `tollgate.md`; the rows of sections A and E;
   "Found and not fixed" brought up to what is now true (the two repeats gone; the fit's last
   checks as section B has them).
3. **`docs/evidence/T8/tests.txt` and `build.txt`:** this step's builds and suite on each
   compiler, the names of the new cases, and the comparison of section G.
4. **`docs/evidence/T8/review.md`:** finding 9's (c) and (d) marked closed, with how.
5. **`ARCHITECTURE.md` §10.1,** T8's row: its date. **`README.md`'s status table:** T8's row, in
   the form of T7's, "passed" with a link to the pack. The date is the day these defects are
   closed, which is the day you commit them. `claims.md` row 243 follows, and a row for the
   README's.
6. **`ARCHITECTURE.md` §11:** one row for this change.
7. **`docs/evidence/T8/verdict.md`** is committed as it is, unedited.

## The commits

Commit as the work divides; these are the least, with their messages. Put in what you found
where a body would be untrue otherwise.

1. The tests, the header's comment and the shared test code, with this brief, unedited, as
   `docs/briefs/T8-tollgate-defects.md`:

```
SVI fit: a refusal below a floor of zero held, and what an exact slice returns

With a floor on a below zero the fit's limits no longer keep the least
total variance above zero, and a best fit without one is refused: a test
holds it, and the comment on min_a says so. A test holds that quotes
which stop short of a slice's vertex return its volatilities, and
reports how far the five numbers are from it. The surface's tests share
T7's soundness checks and its loop over stretches. No number the library
returns changes.

docs/briefs/T8-tollgate-defects.md is the brief.
```

2. The documents:

```
ARCHITECTURE and README: the tollgate's defects

What the fit recovers, bounded to the slices the tests sample. The
limits the inner problem holds, and what happens below a floor of zero.
Which functions throw std::runtime_error, and for what. Units on the
tolerances. Each change mapped in docs/evidence/T8/claims.md.
```

3. The pack, the verdict and the rows:

```
T8: the tollgate's verdict, and what was done about it

docs/evidence/T8/verdict.md is the verdict, unedited: PASS WITH DEFECTS
at fc1058b, six defects. tollgate.md records what changed for each.
T8's row in ARCHITECTURE §10.1 and in the README's status table.
```

## Finish

Push `m/T8`. CI's six jobs on the last commit must all pass. Pull request #15 takes the new
commits by itself: do not open another, and do not merge it. Leave no worktree behind.

Report, in this order:

1. The branch's head, and each new commit's hash and subject.
2. For each of the six defects: the sentence or row as it now stands, quoted, and the test
   that holds it.
3. Section A's new test: the volatilities' worst and the five numbers' worst, on each compiler.
4. Section B's test: what is asserted, and the fitted numbers at the default floor on each
   compiler.
5. Section C: the count of `std::runtime_error` throws you found, and which a test reaches.
6. Section F: which route you took for each row.
7. Section G: how each repeat was shared; every printed line whose number moved; the counts of
   cases and assertions before and after.
8. Section H's second item: what you found, and whether you changed anything.
9. The date written in the two rows, the WebAssembly artifact's size beside `main`'s
   (214,865 bytes), and CI's run with each job's result.
10. Anything else you decided that this brief did not, and anything found and not fixed.

## Stop and report, without working around it

- Anything that would change a number the library returns, or any line under `src/` other than
  a comment.
- A test of section A or B that does not behave as the session measured, beyond late digits.
- Any line printed by a test outside `tests/test_svi.cpp` that changes.
- Anything that would need a change to `wasm/`, `CONSTITUTION.md`, `ROADMAP.md`, the version, a
  golden file's bytes or `docs/evidence/T8/verdict.md`.
- A sentence a defect asks for that you could only write by claiming more than a test holds.
