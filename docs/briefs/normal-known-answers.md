# Known answers the tutorial's TypeScript took with it, and the verifier's comment — brief

For Claude Code in `Touchstone`, Opus 5.5, effort medium, ultracode off, one session. Written
2026-11-29 by the session that ran the tutorial's milestone L5 (claude-fable-5-2), against
`main` at `1ce945c`.

## Why

Two things, neither of which changes anything the library returns.

**The tutorial's L5 removed its TypeScript numerics, and two known answers went with them.**
L5's tollgate raised it as defect D6 (`touchstone-learn/docs/evidence/L5/verdict.md`). The
tutorial's tests held them; nothing in this repository does:

- **N⁻¹(0.25) = −0.6744897501960817 as a value.** `tests/test_rng.cpp` holds AS241 at twelve
  reference points, none of them 0.25, the quartile. The value is the correctly rounded
  double, computed here at 80 digits with mpmath by inverting erfc, as the table's others.
- **An erfc held at 24 arguments against CPython's `math.erfc`,** from −26 to 26, chosen to
  cross the ranges of an erfc: saturated at 2, about 1, and down to 5.7e-296. The library
  has no erfc of its own. It has N(x) = erfc(−x/√2)/2, on whichever erfc the build links:
  glibc's natively, musl's in the browser build. `golden/normal-known-answers.json` holds N
  at seven values of x. So the 24 arguments come across as rows for N at x = −t·√2. The
  argument 0 gives x = 0, which the fixture already has, so there are 23 new rows.

**`golden/verify_bs_vanilla.py` has a figure in a comment that nothing holds.** The comment
above its threshold of 1e-13 says the observed worst case is about 4e-16 and that the
threshold leaves two and a half orders of magnitude of headroom. The script prints its worst
deviation by field on every run, and the worst is 1.707e-14, on gamma. The headroom is a
factor of about six. The owner ruled on 2026-11-27 (Part 3 rulings 3.7, `verifier-comment`,
A) that the comment is reworded at the next library change; nothing the script checks
changes.

### How the 23 rows were computed, and what they were checked against

For each of the 24 arguments `t` of the tutorial's retired table, other than 0:
`x = -t * math.sqrt(2.0)` in Python's double arithmetic; `value` is N(x) at that double, by
mpmath at 60 decimal digits, rounded once; `relative_tolerance` is `(4 + x*x) * 2**-52`, the
fixture's own rule. Three checks were made before this brief was written:

- The same script reproduces the fixture's seven existing rows exactly, values and
  tolerances.
- mpmath's `erfc(t)` agrees with the tutorial's 24 CPython values to 1.9e-16 relative at
  worst, so the two oracles agree.
- With the six edits applied to `main` at `1ce945c`: g++ 13.3 on Linux, `ctest` 18 of 18;
  the AS241 test reports its worst relative error as 3.47e-16 over 13 reference values. The
  released `v1.1.0` browser build passes `wasm/smoke.test.mjs` against the new fixture, 24 of
  24, and uses at most 63% of any row's tolerance for N (at x = −28.28).

## The six edits

Each is an exact replacement. If a Replace block is not found exactly once, stop and report.
Keep each file's line endings as they are; they are LF. No rewrapping and no other change.

### 1. `golden/normal-known-answers.json`, the `references` field: one sentence added

Replace:

```
rounded once. Reference values, not the output of the code under test.",
```

With:

```
rounded once. Reference values, not the output of the code under test. Twenty-three of the rows for N are at x = -t*sqrt(2), formed in double arithmetic, for values of t from -26 to 26 at which erfc(t) runs from 2 down to 5.7e-296, so that N is held across the ranges of an erfc and not only at round x.",
```

### 2. `golden/normal-known-answers.json`, 23 rows added to `cdf`, after the row for x = -30

Replace:

```
    {
      "x": -30.0,
      "value": 4.906713927148187e-198,
      "relative_tolerance": 2.007283228522283e-13
    }
  ],
```

With:

```
    {
      "x": -30.0,
      "value": 4.906713927148187e-198,
      "relative_tolerance": 2.007283228522283e-13
    },
    {
      "x": 36.76955262170048,
      "value": 1.0,
      "relative_tolerance": 3.0109248427834255e-13
    },
    {
      "x": 16.970562748477143,
      "value": 1.0,
      "relative_tolerance": 6.483702463810915e-14
    },
    {
      "x": 11.313708498984761,
      "value": 1.0,
      "relative_tolerance": 2.930988785010414e-14
    },
    {
      "x": 5.745242597140699,
      "value": 0.9999999954105355,
      "relative_tolerance": 8.217385105702135e-15
    },
    {
      "x": 5.656854249492381,
      "value": 0.999999992291371,
      "relative_tolerance": 7.993605777301129e-15
    },
    {
      "x": 3.5355339059327378,
      "value": 0.9997965239912775,
      "relative_tolerance": 3.6637359812630166e-15
    },
    {
      "x": 1.4142135623730951,
      "value": 0.9213503964748575,
      "relative_tolerance": 1.3322676295501878e-15
    },
    {
      "x": 0.6629126073623883,
      "value": 0.746306736608969,
      "relative_tolerance": 9.857566152238206e-16
    },
    {
      "x": 0.3535533905932738,
      "value": 0.6381631950841185,
      "relative_tolerance": 9.159339953157541e-16
    },
    {
      "x": 1.4142135623730953e-09,
      "value": 0.5000000005641896,
      "relative_tolerance": 8.881784197001252e-16
    },
    {
      "x": -1.4142135623730953e-09,
      "value": 0.4999999994358104,
      "relative_tolerance": 8.881784197001252e-16
    },
    {
      "x": -0.3535533905932738,
      "value": 0.36183680491588155,
      "relative_tolerance": 9.159339953157541e-16
    },
    {
      "x": -0.6629126073623883,
      "value": 0.253693263391031,
      "relative_tolerance": 9.857566152238206e-16
    },
    {
      "x": -0.7071067811865476,
      "value": 0.2397500610934767,
      "relative_tolerance": 9.992007221626409e-16
    },
    {
      "x": -1.4142135623730951,
      "value": 0.07864960352514255,
      "relative_tolerance": 1.3322676295501878e-15
    },
    {
      "x": -2.8284271247461903,
      "value": 0.0023388674905236314,
      "relative_tolerance": 2.664535259100376e-15
    },
    {
      "x": -5.515432893255071,
      "value": 1.7396124298615807e-08,
      "relative_tolerance": 7.64277530151958e-15
    },
    {
      "x": -5.656854249492381,
      "value": 7.708628950139992e-09,
      "relative_tolerance": 7.993605777301129e-15
    },
    {
      "x": -5.745242597140699,
      "value": 4.58946451240409e-09,
      "relative_tolerance": 8.217385105702135e-15
    },
    {
      "x": -8.485281374238571,
      "value": 1.0759868356249362e-17,
      "relative_tolerance": 1.6875389974302383e-14
    },
    {
      "x": -14.142135623730951,
      "value": 1.0442437918812647e-45,
      "relative_tolerance": 4.5297099404706393e-14
    },
    {
      "x": -28.284271247461902,
      "value": 2.6979328058038706e-176,
      "relative_tolerance": 1.785238623597252e-13
    },
    {
      "x": -36.76955262170048,
      "value": 2.8315962044274854e-296,
      "relative_tolerance": 3.0109248427834255e-13
    }
  ],
```

### 3. `tests/test_normal.cpp`, the first test case: its comment and its count

Replace:

```
        // The far left tail among them: N(-10) and N(-30), which the case below
        // is about.
        CHECK(check_rows("cdf", [](double x) { return touchstone::norm_cdf(x); }) >= 7u);
```

With:

```
        // The far left tail among them: N(-10) and N(-30), which the case below
        // is about. Twenty-three of the rows are at x = -t sqrt(2) for values of t
        // from -26 to 26, where erfc(t) runs from 2 down to 5.7e-296: N held across
        // the ranges of an erfc, whichever erfc the build links.
        CHECK(check_rows("cdf", [](double x) { return touchstone::norm_cdf(x); }) >= 30u);
```

### 4. `tests/test_rng.cpp`, the AS241 references: one row, first in the central branch

Replace:

```
constexpr Reference references[] = {
    {0.6, 0.2533471031357998, "central"},
```

With:

```
constexpr Reference references[] = {
    {0.25, -0.6744897501960817, "central"},
    {0.6, 0.2533471031357998, "central"},
```

### 5. `golden/verify_bs_vanilla.py`, the comment above `TOLERANCE`

Replace:

```
# the same closed form should agree. Observed worst case is ~4e-16, a couple of ulps; the
# threshold leaves two and a half orders of magnitude of headroom so that a real regression
# trips it and floating-point weather does not.
```

With:

```
# the same closed form should agree. The worst case is printed by field on every run and has
# been about 2e-14, on gamma; the threshold leaves a factor of about five above that, so that
# a real regression trips it and floating-point weather does not.
```

### 6. `golden/README.md`, the fixture's row in the table

Replace:

```
held in its source, so that the smoke test reads the same numbers |
```

With:

```
held in its source, so that the smoke test reads the same numbers; 23 further rows for N, at `x = -t·sqrt(2)` for `t` from −26 to 26, were computed the same way |
```

Where a block is part of a line, the rest of the line stays as it is.

## What not to change

- Any header under `include/`, any file under `src/` or `wasm/`, `ARCHITECTURE.md`, either
  claims file, `docs/rng.md`, or the version. No sentence of `ARCHITECTURE.md` becomes untrue.
- `TOLERANCE` in the verifier, or any tolerance in a test or the fixture.
- Comments here and in `docs/rng.md` that speak of the tutorial's TypeScript. Some are now
  out of date. They are for the owner's ruling at the tutorial's L6, not for this change.
- No release and no tag. The tutorial stays on `v1.1.0`.

## Checks

1. After the edits and before building, `git diff --numstat` must print exactly:

```
1   1   golden/README.md
116   1   golden/normal-known-answers.json
3   3   golden/verify_bs_vanilla.py
4   2   tests/test_normal.cpp
1   0   tests/test_rng.cpp
```

   and `git hash-object golden/README.md golden/normal-known-answers.json golden/verify_bs_vanilla.py tests/test_normal.cpp tests/test_rng.cpp`
   must print, in this order:

```
d85a7c8681240e2e3a216bfc55097ad3a0ae7844
49df2be168709afc6c633f9f38e150ba304de810
f7496a405c4fdbdd5290786d22e5dfbcc949596c
87defbe3d6af73d0f0081395199d52abd650cdfe
89417c8ec23fb45d96bdad95eeb6367d84b0ff35
```

   If a line differs, fix the edit it points to. If it still differs, stop and report.
2. Recompute the 23 rows yourself, and do not take them from this brief. Save the script
   below outside the repository and run it with
   `uv run --with mpmath python <script> golden/normal-known-answers.json`. It must print
   `30 rows reproduce`. Do not commit it and do not add mpmath to the project. If mpmath
   cannot be had, say so in the report and go on.

```python
import json, math, sys
from mpmath import mp, mpf, erfc, sqrt
mp.dps = 60
T = [-26.0, -12.0, -8.0, -4.0625, -4.0, -2.5, -1.0, -0.46875, -0.25, -1e-9, 1e-9, 0.25,
     0.46875, 0.5, 1.0, 2.0, 3.9, 4.0, 4.0625, 6.0, 10.0, 20.0, 26.0]
rows = json.load(open(sys.argv[1]))["cdf"]
wanted = [0.0, 1.0, -1.0, 1.96, -3.0, -10.0, -30.0] + [-t * math.sqrt(2.0) for t in T]
assert [r["x"] for r in rows] == wanted, "the rows are not the expected values of x, in order"
for r in rows:
    x = r["x"]
    assert r["value"] == float(erfc(-mpf(x) / sqrt(2)) / 2), r
    assert r["relative_tolerance"] == (0.0 if x == 0 else (4 + x * x) * 2.0 ** -52), r
print(len(rows), "rows reproduce")
```

3. Build and run the whole suite the way this repository's own instructions say: 18 of 18.
   On the owner's machine an earlier session needed the mingw `bin` directory first on `PATH`
   before g++ and the test executables would run. The AS241 test's message should read
   "over 13 reference values".
4. `uv run golden/verify_bs_vanilla.py` passes and prints its worst deviations. Give the
   gamma line in the report; here it was 1.707e-14.
5. If a browser build is to hand (`build-wasm/wasm/touchstone.mjs`), run
   `node --test wasm/smoke.test.mjs`: 24 of 24. Building one for this is optional; CI builds
   it and runs the smoke test on the pull request.
6. If any assertion fails, stop and report the row and the two numbers. Do not loosen a
   tolerance and do not drop a row.

## Commit and pull request

On a branch `fix/normal-known-answers` from `main`, one commit, and a pull request for the
owner to merge. Wait for CI on the pull request and report its result. The commit message,
in full, to `.git/d6-commit-msg.txt` and `git commit -F .git/d6-commit-msg.txt`:

```
Normal: hold N across erfc's ranges and N^-1 at the quartile; the verifier's comment

The tutorial's milestone L5 removed its TypeScript numerics, and with
them two known answers that nothing here held (L5's tollgate, D6).

tests/test_rng.cpp gains N^-1(0.25) = -0.6744897501960817 among AS241's
reference values, thirteen now. golden/normal-known-answers.json gains
23 rows for N at x = -t sqrt(2), for the values of t from -26 to 26 at
which the tutorial held its erfc against CPython: erfc(t) from 2 down
to 5.7e-296. The library has no erfc of its own, so the rows hold N on
whichever erfc a build links, glibc's natively and musl's in the
browser build. Each value is the correctly rounded double by mpmath at
60 digits, and each tolerance is the fixture's own rule, (4 + x^2) eps.
The native test and the module's smoke test both read the fixture, so
both hold the new rows. The released v1.1.0 build passes them.

golden/verify_bs_vanilla.py: the comment above its threshold said the
observed worst case was about 4e-16. The script prints 1.7e-14, on
gamma. The comment now says so. The threshold and every check are
unchanged (the owner's ruling of 2026-11-27, verifier-comment).

Nothing the library returns changes, and there is no release. The
brief is docs/briefs/normal-known-answers.md.
```

Add six paths and no others: `golden/normal-known-answers.json`, `golden/README.md`,
`golden/verify_bs_vanilla.py`, `tests/test_normal.cpp`, `tests/test_rng.cpp` and
`docs/briefs/normal-known-answers.md`, this file, unedited.

## Report

The commit's hash, the pull request's number, CI's result, the suite's count, the AS241
message, the verifier's gamma line, what check 2 printed, and anything you could not run.
