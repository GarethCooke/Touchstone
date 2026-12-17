# Experiments: 3.7 runs in full again, and CI runs every experiment — brief

For Claude Code in `Touchstone`, Opus 5.5, effort medium, ultracode off, one session. Written
2026-12-17 by the session orchestrating v2 (claude-fable-5-2), against `main`.

## Why

`experiments/3_7_reading_quantlib.py` has not run in full since `f3dea9b` (T7). That commit
moved what the golden generators share into `golden/generator_common.py`, which they import by
name. 3.7's `load_golden` loads a generator from its file's path without `golden/` on the
import path, so the generator's own import fails:

```
ModuleNotFoundError: No module named 'generator_common'
```

`--quick` still runs, 10 of 10, and the committed JSON is not affected. S12 found it. It went
unseen from T7 to T9 because nothing in CI runs an experiment in full: the `golden file` job
runs the generators and verifiers, and the tutorial's build runs `--quick`. On 2026-12-14 the
orchestrating session ran all 21 experiments in full on Linux with QuantLib 1.43: the other
twenty pass every check, in about six minutes together (the longest, 2.6, takes 85 seconds).

The owner ruled, by dialog: **fix 3.7, and add a CI job that runs every experiment in full**,
so that a later change cannot break one unseen.

No library code, no golden file, no experiment's result and no version changes. The pull
request is not merged by you.

**This folder is shared with an open study session, S13.** Its two files are in the folder,
untracked, and are not yours: `experiments/4_4_no_free_butterflies.py` and
`experiments/4_4_no_free_butterflies.json`. Do not edit, move, stage, commit or delete them,
and run nothing in this folder that could write to them: an experiment run in full rewrites
its JSON. This folder stays on `main` with its working files as they are. All your work is
done in a separate worktree.

## Before anything

1. In this folder, `git status --short` shows exactly three untracked files and nothing else:
   this brief and S13's two. An untracked `Claude outputs/` or `.claude/` is the desktop
   app's: leave it alone and go on. If anything else is modified or untracked, stop and
   report.
2. `git fetch origin`. `git rev-parse HEAD` and `git rev-parse origin/main` are the same
   commit, and the folder is on `main`. Record the commit. If not, stop and report: do not
   switch, pull or merge here.
3. Make the worktree, with the branch, beside this folder:

   ```
   git worktree add -b fix/experiments-in-ci ../TS-experiments-ci origin/main
   ```

   If `../TS-experiments-ci` or the branch already exists, stop and report.
4. Copy this brief into the worktree as `docs/briefs/experiments-in-ci.md`, check the copy has
   the SHA-256 your prompt gave, then delete the untracked original from this folder. Left
   there, it would block the owner's next pull of `main`.
5. **From here on, work only in `../TS-experiments-ci`.** There, with the locked environment,
   as CI's `golden file` job has it (`uv run --frozen`): `experiments/3_7_reading_quantlib.py`
   in full fails as above, and with `--quick` passes 10 of 10. If either is not so, stop and
   report.

An experiment run in full rewrites its JSON. After every such run in the worktree, look at
`git status --short` and restore any JSON that changed (`git restore`), noting which changed
and in which fields. No JSON is committed.

## A. The guard first

A new job in `.github/workflows/ci.yml`, beside the others, named `experiments`.

- It installs `uv` as the `golden file` job does and uses the locked environment.
- It runs every `experiments/[0-9]*.py` in full. The scripts are found by that pattern and not
  listed, so a new experiment is covered without the workflow being edited.
- A script that exits with anything but zero fails the job, and the job goes on to run the
  rest, so one run names every experiment that is broken. Each script's last line is printed.
- It compares no JSON. An experiment's JSON records its environment, and whether Linux in CI
  writes the committed bytes is not known. After the runs it prints
  `git status --short experiments/`, for the report, and does not fail on it.

Every experiment ends in `raise SystemExit(main())` with a failed check returning 1: confirm
that for each of them by reading, and say so. If one can fail a check and still exit zero,
list it in the report and change nothing in it.

Commit this alone, push the branch, and open the pull request
`Experiments: 3.7 in full again, and every experiment run in CI` into `main`. CI runs on a pull
request and not on a push to this branch. **Wait for that run: the new job must fail, on 3.7
and on nothing else.** That run is the proof that the guard would have caught this. If it fails
on anything else, or passes, stop and report.

```
CI: every experiment runs in full

Nothing ran an experiment in full: the golden file job runs the
generators and verifiers, and the tutorial's build runs --quick. A
change under golden/ broke 3.7 in full at f3dea9b and nothing said so.
```

## B. The fix

3.7 loads the golden scripts in a way that lets them import their neighbours by name. The
code is yours. What is known:

- `experiments/4_2_svi.py` puts `golden/` on the import path and imports the generators by
  name. One way of loading a golden script across `experiments/` is the aim (common code is
  defined once): where 3.7 can load them as 4.2 does without changing what it measures, it
  does.
- `experiments/4_2_svi.py` and every experiment's JSON are evidence of sessions that are
  closed. Do not edit them. S13's experiment is not in the worktree; it imports from
  `4_2_svi.py` and will be covered by the new job once the owner commits it.
  If one way cannot be had without editing one of them, fix 3.7 alone, and say in the report
  what a shared loader would take.
- 3.7 measures the oracle "as the golden files use it": the functions it calls must still be
  the generators' own, not copies.

Then, with the locked environment:

- 3.7 in full passes every check, and `--quick` still passes 10 of 10 with the same output.
- `git diff --exit-code -- experiments/3_7_reading_quantlib.json` after the full run. If the
  file is unchanged, say so. If it differs only in a field that records the environment or a
  duration, or in a number by less than 1e-12 of its size (this machine is Windows, and the
  committed file may have been written on Linux), restore the committed file and report each
  field with both values. **If a result differs by more than that, stop and report.**
- The other twenty experiments still pass in full in the worktree.

Push. **The pull request's run must now pass on every job.**

```
Experiments: 3.7 finds the golden generators' shared module again
```

## C. The documents

- `experiments/README.md`: say, where it describes running them, that CI runs every
  experiment in full with the locked environment, and that the tutorial's build runs
  `--quick`. Its "Status" section says the folder is empty at T0, which has not been true
  since S1: make it say what is true, in a few sentences, with no list that goes stale.
- Any document in this repository that counts or names CI's jobs follows. Search before you
  say there is none.
- Nothing a document says may tell who decided something or when.

```
Documents: what CI runs of the experiments
```

## Finish

Commit this brief, unedited, as `docs/briefs/experiments-in-ci.md` with the documents. Bring
the pull request's body up to date: the run that failed on 3.7 alone and the run that passed,
by number, and how long the new job takes. Do not merge.

Then, with everything pushed and the worktree clean, remove it from this folder:
`git worktree remove ../TS-experiments-ci`. If git refuses while `git status --short` in the
worktree is empty, the environment `uv` made there is what it is refusing over, and `--force`
is right; otherwise report. The branch stays, here and on GitHub. Last, in
this folder: `git status --short` shows S13's two files and nothing else, and the folder is on
`main` at the commit you recorded. Say so in the report, with the SHA-256 of each of S13's two
files as they are at the end.

Report, in this order:

1. The commit you started from, and each new commit's hash and subject.
2. Section A: the job as written; what you found of each script's exit status; the failing
   run's number and what failed in it.
3. Section B: how 3.7 loads the golden scripts now, and whether that is the way 4.2 does;
   3.7's full run, check by check counts; what `git diff` of its JSON showed.
4. The passing run's number, each job's result, and the new job's duration.
5. What `git status --short experiments/` printed in CI after the runs.
6. Section C: each sentence changed, and where.
7. This folder at the end: its branch, its commit, `git status --short`, and the two hashes.
8. Anything you decided that this brief did not, and anything found and not fixed.

## Stop and report, without working around it

- Any file that would need to change other than `experiments/3_7_reading_quantlib.py`,
  `.github/workflows/ci.yml`, `experiments/README.md`, a document that counts CI's jobs, and
  this brief.
- A result in 3.7's JSON that differs.
- Any other experiment failing in full, here or in CI.
- The new job taking more than fifteen minutes.
- The first run of the pull request not failing on 3.7 alone.
- Anything that would change, stage or delete either of S13's two files, or move this folder
  off `main`.
