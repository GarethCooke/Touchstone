# T7, batch 1 — the generated market and the slice's reference file — brief

For Claude Code in `Touchstone`, Opus 5.5, effort high, ultracode off, one session. Written
2026-12-10 by the session orchestrating v2 (claude-fable-5-2), against `main` at `46183c7`.

## Why

T7 is ROADMAP's "The slice": one expiry's smile as an SVI curve, its two checks, the generated
market and a reference file from QuantLib. It runs in two batches on one branch, `m/T7`. This is
the first: Python only. It produces the two committed files the C++ of batch 2 is tested against,
with their generators, their verifiers, their schema document and CI's checks. Batch 2 writes the
C++ and opens the pull request.

The owner answered "T7 entry rulings" on 2026-12-10, the recommendation on all ten, verbatim:
`coordinate: A`, `parameters: A`, `domain: A`, `api: A`, `butterfly: A`, `wing: A`, `heston: A`,
`quotes: A`, `tolerances: A`, `golden: A`. This batch carries out `heston`, `quotes`, `golden` and
the two rows of `tolerances` that are about files. What each ruled is written where it is used
below.

No file under `include/`, `src/`, `tests/`, `wasm/`, `bench/` or `experiments/` changes.
`ARCHITECTURE.md`, `README.md`, `CONSTITUTION.md`, `ROADMAP.md`, `pyproject.toml` and `uv.lock` do
not change. No pull request is opened.

## Read first (P1)

`CONSTITUTION.md` (I4, I6, I7, I19, P5 and P7 as amended by A14, P6); `ROADMAP.md`, the section
"v2 — Part 4, the volatility surface" and T7 in it; `golden/README.md`, `golden/SCHEMA.md` and
`golden/AMERICAN-SCHEMA.md`; the two generators and two verifiers beside them; the `golden` job of
`.github/workflows/ci.yml`; `docs/briefs/T3a-design-rulings.md`, "Standing rules".

## Before anything

1. `git status --short` shows this brief, untracked, and nothing else. An untracked
   `Claude outputs/` is the desktop app's: leave it alone, keep it out of every commit, and go on.
   If anything else is modified or untracked, stop and report.
2. `git fetch origin`, `git switch main`, `git merge --ff-only origin/main`. `git rev-parse HEAD`
   is `46183c7c10d6badad349faf7d5f0f6570009efb3`. If it is anything else, stop and report.
3. `git switch -c m/T7`.
4. `uv sync --frozen`, then `uv run --frozen python -c "import QuantLib as ql; print(ql.__version__)"`
   prints `1.43`. If it prints anything else, stop and report.

## Standing rules

- **No repeated code.** A formula, a rule, a list or a constant is written once, in the scripts as
  in the library. Section A is this rule applied to what already exists.
- **Comments give the reasoning, not the history.** A new or changed comment in a script names no
  milestone, tollgate, ruling, brief or date. The schema document may name its consumers by
  milestone, as `SCHEMA.md` does.
- **Nothing comes from the clock,** and nothing is rounded or rescaled on the way out. A number in
  a file is an input written as a literal in the generator, or what QuantLib returned, with the
  one exception section B states.
- **The verifiers do not import QuantLib.** They are the independent check, in the standard
  library alone (numpy if you need it, as `verify_american_vanilla.py` uses it).

## A. One home for what the generators share

`generate_bs_vanilla.py` and `generate_american_vanilla.py` each define the evaluation date, the
day count, the calendar and a `serialise` that writes one case a line. Two more generators would
make four copies.

Move what is common into one module under `golden/`, and have both existing generators use it.
The name and the shape are yours. Then regenerate both existing files and run both existing
verifiers:

```
uv run --frozen golden/generate_bs_vanilla.py
uv run --frozen golden/generate_american_vanilla.py
git diff --exit-code -- golden/bs_vanilla.json golden/american_vanilla.json
uv run --frozen golden/verify_bs_vanilla.py
uv run --frozen golden/verify_american_vanilla.py
```

The American generator takes a few minutes. On Linux the diff is empty. On Windows a last bit may
differ for reasons that are not this change (`docs/evidence/T3a/summary.md`, "The path fixture's
bytes are Linux's"): if the diff is not empty, restore the two files with `git checkout --`, and
let CI's `golden` job be the proof at the first push. If CI then shows that either file no longer
regenerates byte for byte, revert this section's commit, leave the two existing generators as they
were, have the two new generators share their own common code, and say so in the report.

This is its own commit, the first.

## B. The generated market

**Ruled** (`heston: A`, `quotes: A`, and `market: A` of 2026-12-10): the market every Part 4 page
fits is generated, from a Heston model by QuantLib-Python, mid quotes only, committed with its
generator. No page and no library function prices with Heston.

`golden/generate_heston_quotes.py` writes `golden/heston_quotes_quantlib_<date>.json`, where
`<date>` is the day you first generate it, as `YYYY-MM-DD`, held as a constant in the generator
(I7 asks for the source and the date in a fixture's filename; nothing reads the clock). Schema id
`touchstone/golden/heston_quotes@1`.

The inputs, each a literal:

| What | Value |
|---|---|
| Spot, rate, dividend yield | 100, 0.05, 0 |
| Initial variance v0 | 0.03 |
| Mean reversion kappa | 2.0 |
| Long-run variance theta | 0.05 |
| Volatility of variance (QuantLib's `sigma`) | 0.4 |
| Correlation rho | −0.7 |
| Evaluation date, day count, calendar | the existing generators' |
| Expiries, in days | 91, 182, 365, 730 |
| Strike ladder | every 5 from 50 to 200: 31 strikes |
| Least price quoted | 0.01 |

What it does, for each expiry in that order and each strike in ascending order:

1. The forward is the spot times the dividend curve's discount factor over the rate curve's, both
   from QuantLib's flat curves at the expiry date.
2. The option quoted is the out-of-the-money one: a put where the strike is below the forward, a
   call otherwise.
3. Its price is `AnalyticHestonEngine(model, 1e-12, 1000000)`: adaptive Gauss–Lobatto with a
   relative tolerance of 1e-12.
4. **The quoting rule:** the strike is quoted at this expiry only if that price is at least 0.01.
5. The same option is priced again by `AnalyticHestonEngine(model)`, QuantLib's default
   Gauss–Laguerre integration. The generator refuses to write if any quote's two prices differ by
   more than 1e-10 of `max(|price|, 1)`, and records the largest such difference in the file.
6. Its volatility is `blackFormulaImpliedStdDev(type, strike, forward, price, discount, 0.0,
   0.2 * sqrt(T), 1e-15, 1000)` divided by `sqrt(T)`, with `discount` the rate curve's discount
   factor and `T` the year fraction. That division is the one piece of arithmetic on a QuantLib
   output in this file; `experiments/2_11_where_it_breaks.py` makes its oracle's volatility the
   same way. Say so in the file's `conventions`.

A row has these fields, in this order: `expiry_days`, `expiry_years` (exactly `expiry_days / 365`),
`forward`, `strike`, `type` (`"call"` or `"put"`), `price`, `vol`. Rows are written one a line.

The document also carries, in `SCHEMA.md`'s form: the schema id, the generator, the documentation
(`golden/SVI-SCHEMA.md`), the model and its five parameters by name, the market, the oracle
(library, version, binding, both engines and their settings, how the volatility is made, day
count, calendar, evaluation date), the conventions (a line of units for every field), the quoting
rule (the ladder, the least price, which side is quoted), the tolerances (`black_reprice: 1e-10`;
`engine_agreement: 1e-10` with the largest difference found), the fields, and the counts for each
expiry and in total.

## C. The slice's reference file

**Ruled** (`golden: A`, `parameters: A`): the library holds the raw SVI form of Gatheral and
Jacquier (2014), equation 3.1, in total variance `w` against `k = ln(K/F)`:

```
w(k) = a + b ( rho (k − m) + sqrt( (k − m)² + sigma² ) )
```

with fields named `a`, `b`, `rho`, `m`, `sigma` in that order. QuantLib's `SviSmileSection` takes
them in another order, `[a, b, sigma, rho, m]`: the generator hands them over by name, through one
function, never by position at a call site.

`golden/generate_svi_slice.py` writes `golden/svi_slice.json`, schema id
`touchstone/golden/svi_slice@1`. A row is one volatility:
`SviSmileSection(expiry_years, forward, [a, b, sigma, rho, m]).volatility(strike)`.

A row has these fields, in this order: `label`, `a`, `b`, `rho`, `m`, `sigma`, `expiry_days`,
`expiry_years` (exactly `expiry_days / 365`), `forward`, `strike`, `vol`. Rows are written one a
line, in two blocks, `cases` and `edge_cases`, as `bs_vanilla.json` has them.

**`cases`:** each of these eleven slices, in this order, at a forward of 100, at each of the 41
strikes of the ladder in ascending order. 451 rows.

| `label` | `a` | `b` | `rho` | `m` | `sigma` | `expiry_days` |
|---|---|---|---|---|---|---|
| `skew-91d` | 0.0040 | 0.020 | −0.70 | 0.02 | 0.06 | 91 |
| `skew-182d` | 0.0080 | 0.035 | −0.75 | 0.04 | 0.10 | 182 |
| `skew-365d` | 0.0160 | 0.045 | −0.80 | 0.20 | 0.18 | 365 |
| `skew-730d` | 0.0250 | 0.065 | −0.67 | 0.39 | 0.41 | 730 |
| `symmetric` | 0.02 | 0.08 | 0.0 | 0.0 | 0.15 | 365 |
| `flat` | 0.04 | 0.0 | 0.0 | 0.0 | 0.10 | 365 |
| `vogt` | −0.0410 | 0.1331 | 0.3060 | 0.3586 | 0.4153 | 365 |
| `fails-near-the-money` | 0.002 | 0.3 | 0.0 | 0.0 | 0.01 | 365 |
| `wing-slope-2` | 0.02 | 1.25 | 0.6 | 0.0 | 0.20 | 365 |
| `wing-slope-3` | 0.02 | 2.0 | 0.5 | 0.0 | 0.20 | 365 |
| `wing-slope-4` | 0.02 | 2.5 | 0.6 | 0.0 | 0.20 | 365 |

The ladder: 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85, 90, 92.5, 95, 97.5, 100,
102.5, 105, 107.5, 110, 115, 120, 125, 130, 135, 140, 150, 160, 175, 200, 225, 250, 275, 300, 350,
400, 450, 500.

What each is for, for the schema document: the four `skew` slices are shaped like an index smile
at the market's four expiries; `flat` has `b = 0` and is a constant volatility of 0.2; `vogt` is
Gatheral and Jacquier's Example 3.1, a slice with a butterfly arbitrage far out on the call side;
`fails-near-the-money` has one near the forward; the three `wing-slope` slices have a right-hand
slope `b (1 + rho)` of 2, 3 and 4.

**`edge_cases`:** each of these eight, in this order, at its forward, at the seven strikes that
are the forward times 0.0067, 0.37, 0.9, 1.0, 1.1, 2.7 and 148.0, in that order (`k` of about −5,
−1, −0.1, 0, 0.1, 1 and 5). 56 rows.

| `label` | `a` | `b` | `rho` | `m` | `sigma` | `expiry_days` | `forward` |
|---|---|---|---|---|---|---|---|
| `sharp-vertex` | 0.02 | 0.10 | −0.5 | 0.0 | 0.005 | 365 | 100 |
| `rho-near-plus-one` | 0.02 | 0.10 | 0.99 | 0.0 | 0.10 | 365 | 100 |
| `rho-near-minus-one` | 0.02 | 0.10 | −0.99 | 0.0 | 0.10 | 365 | 100 |
| `least-variance-1e-8` | −0.01732049807568877 | 0.10 | −0.5 | 0.0 | 0.20 | 365 | 100 |
| `one-day` | 0.00005 | 0.001 | −0.5 | 0.0 | 0.01 | 1 | 100 |
| `ten-years` | 0.30 | 0.20 | −0.5 | 0.5 | 0.80 | 3652 | 100 |
| `tiny-forward` | 0.0160 | 0.045 | −0.80 | 0.20 | 0.18 | 365 | 0.01 |
| `large-forward` | 0.0160 | 0.045 | −0.80 | 0.20 | 0.18 | 365 | 1000000 |

Every strike is a literal or a literal times a literal forward, so the inputs are the same doubles
on every platform. Do not make a strike with `exp` or a power.

The document also carries, in `SCHEMA.md`'s form: the schema id, the generator, the documentation,
the model (the formula above and what `k` is), the oracle (library, version, binding, the class
and the order it takes its parameters in), the conventions, the tolerances (`cases: 1e-12`,
`edge_cases: 1e-12`, compared as `SCHEMA.md` compares: the difference over `max(|reference|, 1)`),
the ladder and the edge multiples, the fields, and the counts.

## D. The two verifiers

`golden/verify_svi_slice.py`, of `svi_slice.json`:

- re-derives every row's volatility as `sqrt(w(ln(strike / forward)) / expiry_years)` from the
  formula in section C, and fails above 1e-13 of `max(|vol|, 1)`;
- holds the document's structure as `verify_bs_vanilla.py`'s `check_schema` does: counts, the
  field set of every row, every number finite, `expiry_years` exactly `expiry_days / 365`, the
  blocks' sizes against the tables the file declares;
- holds that QuantLib's two guards acted on no row: every strike is above 0.000001 and every `w`
  is above zero. (`SviSmileSection` treats a smaller strike as 0.000001 and a negative total
  variance as zero; a row where either happened would not be a value of the formula.)
- prints the worst deviation and where, and exits 0 on pass, 1 on failure.

`golden/verify_heston_quotes.py`, of the market file (it finds the file by its schema id or by the
one name matching `heston_quotes_quantlib_*.json`; it fails if there is not exactly one):

- re-prices every quote from its `vol` with the Black formula written out in the verifier,
  discounted at the file's rate, and fails above 1e-10 of `max(|price|, 1)`;
- holds every `forward` to `spot · exp((rate − dividend_yield) · expiry_years)` within 1e-14 of
  itself;
- holds the quoting rule as far as the file can show it: every price is at least the least price;
  every `type` is the out-of-the-money side; every strike is on the ladder; the strikes quoted at
  an expiry are one unbroken run of the ladder; the counts are the file's;
- holds the structure as above;
- prints the worst deviation and where, and exits 0 on pass, 1 on failure.

Where a verifier's formula is one a sibling verifier already has (`N(x)` through `erfc`), it is
written once and shared, by the rule of section A.

## E. The numbers a Linux host gives

The orchestrating session ran both specifications on Linux x86-64 with QuantLib 1.43 from PyPI, on
a host where `generate_bs_vanilla.py` reproduces the committed `bs_vanilla.json` byte for byte.
These are what it got. They are here so that you can tell a wrong generator from a platform's last
bit.

**A digest that does not depend on how the file is laid out.** For a list of rows and the field
order given above:

```python
text = "\n".join(json.dumps([row[f] for f in FIELDS], separators=(",", ":")) for row in rows)
hashlib.sha256(text.encode("utf-8")).hexdigest()
```

| Rows | Count | Digest on Linux |
|---|---|---|
| The market's quotes | 81 | `56c2057f8298e9c05338fd11155bc3448acb2837f1987a3cef762ab51b65a497` |
| `svi_slice.json`, `cases` | 451 | `6ed72fee032a18312712e8a01e2981ddd776316148274259c66ba8f8823dc26a` |
| `svi_slice.json`, `edge_cases` | 56 | `aea4d50fbdc171f53526303e83b13c741523f7f2cde2f1434de74381e8486bad` |

**The market, by expiry:**

| Days | Quotes | Strikes | `forward` | `vol` at the lowest strike | `vol` at the highest |
|---|---|---|---|---|---|
| 91 | 11 | 70 to 120 | 101.25437747901869 | 0.2714661467847006 | 0.13941083758166428 |
| 182 | 16 | 60 to 135 | 102.52448958663607 | 0.29247665868715605 | 0.14160141565652942 |
| 365 | 23 | 50 to 160 | 105.12710963760242 | 0.3037989370177583 | 0.14551229674267446 |
| 730 | 31 | 50 to 200 | 110.51709180756477 | 0.2825450213697752 | 0.15089292959799433 |

The two engines' largest difference was 1.1e-14. The Black formula reproduced every price to
1.3e-14. `svi_slice.json`'s rows were reproduced by the formula with a difference of zero; its
volatilities run from 0.0083 to 2.55.

How to read a difference:

- **A count, a strike range, or a number that differs in its first twelve digits** is a wrong
  generator. Fix it. If you cannot make it agree, stop and report both numbers.
- **A digest that differs while every number agrees to twelve digits or more** is the platform: a
  last bit of `log`, `exp` or the integration. That is expected on Windows and is what section F
  is for.

## F. The committed bytes are Linux's

CI regenerates each file on Linux and requires the working tree to be clean, so the bytes
committed must be the bytes Linux writes. If your shell is Linux, they are what you generate. If
it is Windows, they may not be, and the route is through CI:

1. In the `golden` job, when a "still produces the committed file" step fails, the job uploads the
   regenerated `golden/*.json` as an artifact named `regenerated-golden`. This stays: it is how
   anyone on another platform gets the reference bytes. Write it in the repository's own style
   (`wasm.yml` uses `actions/upload-artifact@v7`).
2. Commit what your machine generates, push `m/T7`, and watch the run.
3. If the `golden` job fails only at a regenerate step of one of the two new files, download the
   artifact (`gh run download`), copy those files over yours, run both new verifiers on them here,
   compute section E's digests on them, and commit them with the message given below. Push. The
   job must then pass.
4. On the files CI wrote, section E's three digests must match exactly. If one does not, stop and
   report: two Linux hosts disagreeing is a finding, not something to work around.

Regenerate each new file twice on your own machine and compare the two outputs' SHA-256: the same
machine must give the same bytes every time. Put both pairs in the log.

## G. The schema document and the README

`golden/SVI-SCHEMA.md`, in the form of `golden/SCHEMA.md` and `golden/AMERICAN-SCHEMA.md`, for
both files. The prose is yours; it must say, and say nothing it cannot back:

- For both: the document structure; every field with its type, meaning and units; how to
  regenerate and verify; that the committed bytes are Linux's and how another platform gets them;
  who reads each file (T7's tests read the slice file; T8's fit reads the market).
- The slice file: the formula, with its source (Gatheral and Jacquier, "Arbitrage-free SVI
  volatility surfaces", Quantitative Finance 14(1), 2014, equation 3.1; arXiv 1204.0646); that `k`
  is `ln(K/F)`, positive above the forward; that `sigma` here is the curve's parameter and not a
  volatility; QuantLib's parameter order and that the generator hands them over by name; the two
  blocks and what each slice is for; the tolerance and how to compare; QuantLib's two guards and
  that the verifier holds that neither acted.
- **What the slice file does not say.** It is QuantLib's value of the formula at each row and
  nothing else. It does not say a slice is free of arbitrage: `vogt`, `fails-near-the-money` and
  the `wing-slope` slices are in it because they are not, or are at the edge. In particular
  QuantLib 1.43 accepts any slice with `b (1 + |rho|) ≤ 4`
  (`ql/experimental/volatility/sviinterpolation.hpp`), while Lee's moment formula (Lee, "The
  moment formula for implied volatility at extreme strikes", Mathematical Finance 14(3), 2004,
  Theorems 3.2 and 3.4) bounds the slope of total variance in each wing by 2. The library's bound
  is 2 on each wing (`wing: A`). So `wing-slope-3` and `wing-slope-4` are slices QuantLib accepts
  and values, and the library values and reports as too steep. QuantLib is the oracle for the
  values and not for the bound.
- The market file: that it is generated and is not market data; the model and its parameters, and
  that they satisfy Feller's condition (2·kappa·theta = 0.20, above sigma² = 0.16); the market;
  the quoting rule in a sentence a reader of the tutorial could be given; that quotes are mid
  only; how the price and the volatility are made, including the one division; the two engines
  and their agreement; the tolerance; a table of the four expiries with their forwards, counts and
  strike ranges, taken from the file.

`golden/README.md`: the table gains a row for each file, and the paragraph under it a sentence for
each on what a failure against it means. Its opening count of files and origins is brought into
line.

## H. CI

The `golden` job gains, in the job's own style and with a comment of reasoning on each: the slice
verifier; the slice generator and `git diff --exit-code` on its file; the market verifier; the
market generator and `git diff --exit-code` on its file; and section F's upload on failure. If
section A's module is imported by path, nothing else in the workflow changes.

## The log

`docs/evidence/T7/batch-1/log.md`, in P7's form (`### YYYY-MM-DD · model · one-line summary`, then
**Done**, **Decisions (with why)**, **Not done**, **Exact next step**), with the work order at its
top (P3). Beside it, `outputs.txt`: the four verifiers' output, section A's regeneration, the
twice-run SHA-256 pairs, section E's digests on the committed files, and the CI run's address and
its jobs' results. No `summary.md` yet: that is the milestone's close, in batch 2 (A14).

## The commits

Use these messages. Where a body says what was found, put in what you found.

1. Section A, with this brief, unedited, as `docs/briefs/T7-batch-1-golden.md`:

```
Golden generators: one home for the conventions and the writer

The evaluation date, the day count, the calendar and the one-case-a-line
writer were defined in generate_bs_vanilla.py and again in
generate_american_vanilla.py. They are now defined once and both
generators use them. Both files regenerate byte for byte.

docs/briefs/T7-batch-1-golden.md is the brief this commit and the next
four follow.
```

2. Section B and its verifier:

```
The generated market: Heston quotes from QuantLib, with generator and verifier

Part 4's pages fit one market, and it is generated (the owner's rulings
market: A, heston: A and quotes: A): out-of-the-money mid quotes from a
Heston model at four expiries, a strike quoted where its option is worth
at least 0.01. 81 quotes. The price is QuantLib's adaptive Gauss-Lobatto
integration, cross-checked against its Gauss-Laguerre; the volatility is
QuantLib's inversion of that price. verify_heston_quotes.py re-prices
every quote with the Black formula and holds the quoting rule.
```

3. Section C and its verifier:

```
SVI slice volatilities from QuantLib's SviSmileSection, with generator and verifier

The reference the library's slice will be held to: eleven raw SVI slices
at 41 strikes and eight edge slices at seven, 507 volatilities, as
QuantLib 1.43 returns them. verify_svi_slice.py re-derives every row
from the formula and holds that neither of QuantLib's guards acted.
```

4. Sections G and H:

```
golden: SVI-SCHEMA.md, the README's two rows, and CI's checks of both new files

The schema document says what each file is and is not: the slice file is
QuantLib's value of the formula and no statement about arbitrage, and
QuantLib's own acceptance bound on a wing, 4, is not Lee's, 2. CI's
golden job verifies and regenerates both files, and uploads what it
regenerated when that differs from what is committed.
```

5. Only if section F's step 3 was needed:

```
The two new golden files as Linux writes them

CI regenerates on Linux and requires a clean tree. These are the bytes
its golden job wrote, downloaded from the run's artifact; both verifiers
pass on them and their row digests are the brief's.
```

6. The log:

```
T7 batch 1: the log and its outputs
```

## Finish

Push `m/T7`. CI's jobs on the last commit must all pass: both compilers, the sanitizers, the
WebAssembly jobs and `golden`. No pull request.

Report, in this order:

1. The branch's head and each commit's hash and subject.
2. The three digests on the committed files, beside section E's.
3. Each verifier's last line.
4. Whether section F's step 3 was needed, and for which file.
5. Whether section A held, on your machine and in CI.
6. The CI run's address and each job's result.
7. The market file's name.
8. Anything you decided that this brief did not, and anything you found and did not fix.

## Stop and report, without working around it

- A number that disagrees with section E in its first twelve digits and that you cannot explain.
- A digest from CI's own files that is not section E's.
- QuantLib refusing a slice of section C.
- Anything that would need a change outside `golden/`, `.github/workflows/ci.yml`,
  `docs/briefs/` and `docs/evidence/T7/`.
