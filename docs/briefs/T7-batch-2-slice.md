# T7, batch 2 — the slice in the library — brief

For Claude Code in `Touchstone`, Opus 5.5, effort high, ultracode off, one session. Written
2026-12-10 by the session orchestrating v2 (claude-fable-5-2), against `m/T7` at `95a6f3c`.

## Why

T7 is ROADMAP's "The slice". Batch 1 committed the reference file `golden/svi_slice.json` and the
generated market, and was audited: it holds. This batch writes the C++: one expiry's smile as a
raw SVI slice, its value and first two derivatives, the butterfly test and the bound on the
wings, with the tests that prove T7's exit. It then closes the milestone's evidence pack and opens
the pull request.

The owner answered "T7 entry rulings" on 2026-12-10, the recommendation on all ten:
`coordinate: A`, `parameters: A`, `domain: A`, `api: A`, `butterfly: A`, `wing: A`, `heston: A`,
`quotes: A`, `tolerances: A`, `golden: A`. What each ruled is written where it is used below, in
the words he was shown. Where this brief goes further than a ruling, it says so, and those parts
are yours to improve and report.

Nothing existing changes its behaviour or its numbers: every test that passes at `95a6f3c` passes
unchanged. `wasm/binding.cpp` gains nothing (the binding is T9's). `ARCHITECTURE.md` and
`README.md` do not change (ROADMAP brings them up to date at T8). The version stays 1.1.0.

## Read first (P1)

`CONSTITUTION.md` (I4, I6, I19, I20, P2 to P7 as amended by A14); `ROADMAP.md`, T7;
`ARCHITECTURE.md` sections 4 and 6; `docs/briefs/T3a-design-rulings.md`, "Standing rules";
`docs/evidence/T7/batch-1/log.md`; `golden/SVI-SCHEMA.md`;
`include/touchstone/black_scholes.hpp`, `implied_vol.hpp`, `root_finding.hpp` and
`detail/scales.hpp`; `src/black_scholes.cpp`'s `require_valid`; `tests/test_limits.cpp`,
`tests/test_associations.cpp`, `tests/json_file.hpp` and `tests/CMakeLists.txt`.

## Before anything

1. `git status --short` shows this brief, untracked, and nothing else. An untracked
   `Claude outputs/` is the desktop app's: leave it alone, keep it out of every commit, and go on.
   If anything else is modified or untracked, stop and report.
2. `git fetch origin`, `git switch m/T7`, `git merge --ff-only origin/m/T7`. `git rev-parse HEAD`
   is `95a6f3c0280293764248eafacae8b6505d45bb4e`. If it is anything else, stop and report.
3. Build and run the whole native suite as it stands, on each compiler you have, and keep the
   output: it is the baseline every later run is compared with.

## Standing rules

- **No repeated code,** in the tests as in the library. A formula, a rule, a list or a constant is
  written once. A review for repeated code by an agent that did not write the change is step H.
- **Comments give the reasoning, not the history.** A new or changed comment names no milestone,
  tollgate, ruling, brief or date.
- **Validate, then compute.** An input outside the domain is an `std::invalid_argument` naming the
  reason, and each family has a `require_valid`.
- **An accepted input never produces a NaN.** Section C says what that takes here.
- **Each product is formed once, in one association,** through `detail/scales.hpp`.
- **No dependency in the library.** Free functions over plain value types; no inheritance, no
  virtual function.

## A. The surface

**Ruled** (`api: A`, `coordinate: A`, `parameters: A`). A new header `include/touchstone/svi.hpp`
and source `src/svi.cpp`, with these names. You may change a name that collides with an existing
one, and you report it. The result types, the settings type and every signature are yours to
write, in the style of `implied_vol.hpp`.

| Name | What it is |
|---|---|
| `SviSlice` | A plain struct: the five parameters `a`, `b`, `rho`, `m`, `sigma`, in that order, and `expiry_years`. Each parameter's comment says what it does to the smile. |
| `require_valid(slice)` | The refusals of section C. |
| `forward(market, expiry_years)` | `S e^{(r − q)T}` from a `QuotedMarket`, through the one place the library forms `(r − q)T`. |
| `log_strike_over_forward(strike, forward)` | The coordinate `k = ln(K/F)`: positive for a strike above the forward. |
| `total_variance(slice, k)` | `w`, its slope `w′` and its curvature `w″` at `k`, from one evaluation, as one struct. |
| `vol(slice, k)` | `sqrt(w / T)`. |
| `butterfly(slice, k)` | The butterfly function `g` and the density at `k` (section B). |
| `butterfly_test(slice, settings)` | The report of section D. |

- **The coordinate's sign.** The library already has `ClosedFormQuote::forward_log_moneyness()`,
  which is `ln(F/K)`: the same quantity with the opposite sign. It stays exactly as it is. The new
  function's name states its own sign, and each of the two carries a sentence naming the other and
  saying they differ in sign. A test holds the relation (section E).
- **`sigma` is the curve's parameter, not a volatility.** The library calls a volatility `vol`.
  Say so where the field is declared.
- **One point a call.** No overload over many points: those are T9's.
- **No pricing entry point.** The tests price a butterfly by handing `vol(slice, k)` to the
  existing closed form.

## B. What each computes

Raw SVI, Gatheral and Jacquier, "Arbitrage-free SVI volatility surfaces", Quantitative Finance
14(1), 2014 (arXiv 1204.0646), equation 3.1, with `x = k − m`:

```
w(k)  = a + b ( rho x + sqrt(x² + sigma²) )
w′(k) = b ( rho + x / sqrt(x² + sigma²) )
w″(k) = b sigma² / (x² + sigma²)^(3/2)
```

Their equation 2.1 and the density that follows it, with `d₋ = −k/sqrt(w) − sqrt(w)/2`:

```
g(k) = ( 1 − k w′ / (2w) )² − (w′² / 4) ( 1/w + 1/4 ) + w″ / 2
p(k) = g(k) exp(−d₋² / 2) / sqrt(2 π w)
```

`p` is the density of `ln(S_T / F)` at `k`: it integrates to 1 over `k` for a slice with no
arbitrage. Dividing it by the strike gives the density of `S_T` at `K = F e^k`, which is the
second derivative in the strike of the undiscounted call price. Say both in the header: a demo
will draw `p` against `k`, and the tests compare `p / K` with prices.

The orchestrating session transcribed these into Python and checked them three ways before this
brief: against QuantLib (section E's reference file), against second differences of closed-form
prices, and by integrating `p` to 1.000000000000 on six slices. The numbers quoted in section E
are from that transcription. It is not in the repository and you do not need it.

## C. What is refused, and what is never returned

**Ruled** (`domain: A`). Refused with `std::invalid_argument` naming the reason:

- a field of the slice that is not finite;
- `b < 0`;
- `|rho| ≥ 1`;
- `sigma ≤ 0`;
- a least total variance, `a + b sigma sqrt(1 − rho²)`, of zero or less;
- an expiry of zero or less;
- a strike or a forward of zero or less, in `log_strike_over_forward`.

Nothing is clamped. Nothing about arbitrage is refused: a wing that is too steep and a negative
density are things `butterfly_test` reports, and a slice with either is a valid value. `b = 0` is
allowed: the slice is then flat, one constant volatility.

Two differences from QuantLib 1.43 and from the paper, each stated in the header where it applies:

- A least total variance of exactly zero is refused. QuantLib and the paper allow it.
- Nothing is clamped. QuantLib treats a strike below 0.000001 as 0.000001 and a negative total
  variance as zero.

**Beyond the ruling, and yours to settle and report.** The ruling lists the refusals a caller
would expect. The library's own rule adds one obligation: no accepted input may give a NaN from
any entry point, and no accepted slice may give a total variance of zero or less at any finite
`k`. Three things stand in the way.

1. **The formula as written can return zero for an accepted slice.** With
   `(a, b, rho, m, sigma) = (−0.3204672288959963, 0.6544272020179931, −0.6633865695434463,
   −0.42756371333245724, 0.6544251283094552)` the least total variance, formed as `a + (b sigma) sqrt(1 − rho²)`, evaluates to 5.6e-17,
   which the domain accepts, and `a + b (rho x + sqrt(x² + sigma²))` evaluates to exactly 0.0 at
   `k = 0.15261838776681477`. The volatility there would be zero and `g` would divide by it. A
   clamp is ruled out. One exact rearrangement cannot go below the least variance: with
   `h = sqrt(x² + sigma²)` and `s = sigma sqrt(1 − rho²)`,

   ```
   w(k) = (a + b s) + b (rho h + x)² / (h + rho x + s)
   ```

   since `(h + rho x)² − s² = (rho h + x)²`. Both terms are then non-negative and the first is the
   least variance the domain already holds above zero. In the session's Python it agrees with
   QuantLib on all 507 rows of the reference file to 2.2e-16. Check the identity yourself; use it
   or something better; and make this slice a regression test either way.
2. **Finite extremes.** `x²` overflows for `|x|` above 1.3e154; `sigma²` likewise; `b |x|` can
   exceed a double; `K / F` can overflow or underflow for two finite positive numbers. Decide, in
   the manner of `black_scholes.cpp`'s `require_valid` and of `monte_carlo`'s refusal of an
   unrepresentable `sigma² T`, which of these the formulas are arranged to survive and which are
   refused as not representable. A refusal added for this reason names what could not be
   represented, is stated in the header, and is in the report.
3. **`g` is a difference of squares.** Where both overflow it is `inf − inf`. A NaN there is the
   dangerous kind: `g < 0` is false for a NaN, so a scan would pass a slice it could not evaluate.
   `butterfly` must return a number or refuse, and `butterfly_test` must not be able to reach a
   verdict of "none found" through a value it could not compare.

Prove it as `tests/test_limits.cpp` proves the closed form's promise: a sweep over the corners of
the accepted domain, every entry point, no NaN, and no total variance at or below zero.

## D. The butterfly test and the wings

**Ruled** (`butterfly: A`): a scan with a bounded claim. It evaluates `g` at evenly spaced `k`
across a stated range, both ends included (a setting; by default 2,001 points from −2.5 to 2.5),
and reports:

- the least `g` found and the `k` it was found at;
- each stretch where `g` is negative, its two ends found by the library's root finder
  (`brent`, between the two neighbouring scan points of opposite sign);
- the slope of each wing;
- one of three verdicts: none found on the range, negative density, wing too steep.

It claims nothing outside the range it names, so the report carries the range and the number of
points it looked at.

**Ruled** (`wing: A`): the bound is 2 on each wing, reported as a left slope `b (1 − rho)` and a
right slope `b (1 + rho)`. A wing passes below 2 and is too steep at 2 or above. This is Lee's
moment formula (Lee, "The moment formula for implied volatility at extreme strikes", Mathematical
Finance 14(3), 2004, Theorems 3.2 and 3.4), which bounds the slope of total variance in each wing
by 2; at exactly 2 a raw SVI wing meets Lee's bound and fails Gatheral and Jacquier's second
condition (their Lemma 2.2: `d₊` must tend to −∞, and there it tends to zero). QuantLib 1.43
checks `b (1 + |rho|) ≤ 4` instead. The header says why the library's bound is 2 and that
QuantLib's differs, in a sentence or two, with the sources.

**Beyond the rulings, decided here, yours to improve and report:**

- **Which verdict when two apply.** A wing too steep is true whatever range is scanned, so it
  comes first: too steep if either slope is 2 or more; otherwise negative density if any scanned
  point has `g < 0`; otherwise none found on the range. The report carries every fact whichever
  verdict it gives: both slopes, whether each is too steep, the least `g`, and every stretch.
- **A stretch that runs to an end of the range** has no root there. Its end is the range's end,
  and the report says that end is the range's and not a root.
- **Zero is not negative.** `g = 0` at a scan point does not start a stretch.
- **The settings are validated:** a range that is not finite or not ascending, or fewer points
  than can make a scan, is refused.
- **A stretch narrower than the spacing can be missed.** That is the bounded claim. Say it in the
  header in one sentence, with the spacing the defaults give.

## E. The tests

A new `tests/test_svi.cpp`, its suites registered in `tests/CMakeLists.txt` as the others are, the
reference file's path compiled in and overridable from the environment as the others are. The
nineteen slices and the 41-strike ladder are read from `golden/svi_slice.json`'s own `slices`,
`edge_slices` and `strikes`: do not retype them.

**Ruled** (`tolerances: A`). Each difference is scaled as `golden/SCHEMA.md` has it,
`|actual − reference| / max(|reference|, 1)`, unless the row says otherwise. Each test prints its
worst case, and `tests.txt` quotes it beside the tolerance. A tolerance that fails is reported to
the owner, not loosened.

| # | What agrees with what | Tolerance | The session's Python measured |
|---|---|---|---|
| 1 | `vol(slice, log_strike_over_forward(strike, forward))` with every row of `svi_slice.json`, 507 rows | the file's own, 1e-12 in both blocks | 0, or 2.2e-16 with section C's rearrangement |
| 2 | The slope `w′` with a central difference of `w`, step `sigma / 10,000` | 1e-7 | 3.6e-9 at worst |
| 3 | The curvature `w″` with a second difference of `w`, step `sigma / 1,000` | 1e-4 | 4.1e-6 at worst (`sharp-vertex`) |
| 4 | The density `p(k) / K` with the second difference in the strike of closed-form call prices, strike step 0.01% of the strike | 1e-4 of the slice's peak density on the ladder | 6.3e-5 at worst (`sharp-vertex`); 2.9e-5 (`fails-near-the-money`); 1.8e-5 (`one-day`); under 4e-6 on the other sixteen |
| 5 | The sign of `g` with the sign of that butterfly, strike by strike | none differ, wherever the density's size is at least a millionth of the peak | none differ, at 643 strikes |

How 2 and 3 are run: all nineteen slices, at 301 evenly spaced `k` from −1.5 to 1.5 and 201 more
from `m − 5 sigma` to `m + 5 sigma`. The steps are tied to `sigma` because the curve bends over a
distance of `sigma`.

How 4 and 5 are run: all nineteen slices, each with its own parameters and expiry, on a market of
spot 100, rate 0.05 and dividend yield 0, so that the discounting is exercised; the forward from
`forward(market, expiry_years)`, not the file's; the 41 strikes of the ladder. At each strike `K`, with
`h = 0.0001 K`, the call is the library's closed form at the slice's volatility at each of the
three strikes, and

```
exp(r T) ( C(K − h) − 2 C(K) + C(K + h) ) / h²   against   p(k) / K,   k = ln(K / F)
```

The peak density is the largest `|p(k) / K|` over the ladder. If a strike within one step of an
end of a negative stretch is the only disagreement in 5, it may be left out and is printed.

**Known answers for the scan,** at the defaults (2,001 points from −2.5 to 2.5), from the
session's Python with scipy's `brentq`. Hold each end of a stretch to 1e-9 and each least `g` to
1e-9.

| Slice | Least `g` on the scan, at `k` | Stretches where `g < 0` | Verdict |
|---|---|---|---|
| `vogt` | −0.03286334036758335 at 0.88 | 0.6424078778693806 to 1.256912991932128 | negative density |
| `fails-near-the-money` | −0.9329902554747604 at −0.035 (and at 0.035 by symmetry) | −0.2843673807796881 to −0.018557738282665378, and 0.018557738282665378 to 0.2843673807796881 | negative density |
| `least-variance-1e-8` | −0.029184898148018418 at 0.435 | 0.3487250051005399 to 0.5994721912036423 | negative density |
| `wing-slope-2` | −0.6192491306647658 at 0.47 | 0.21540897227710293 to the range's end | wing too steep (right slope exactly 2.0) |
| `wing-slope-3` | −1.2272519816504226 at 0.4825 | 0.20187488007766557 to the range's end | wing too steep |
| `wing-slope-4` | −2.024880734196155 at 0.46 | 0.17228924949230412 to the range's end | wing too steep |
| `flat` | 1 exactly, everywhere | none | none found |
| `skew-91d`, `skew-182d`, `skew-365d`, `skew-730d` | 0.27364516927653576, 0.2774429372919099, 0.31713525830578737, 0.35573235659593033, each at −2.5 | none | none found |
| `symmetric`, `sharp-vertex`, `one-day`, `ten-years` | 0.2916450721457252, 0.2603120582896223, 0.25647936582079167, 0.46884796244729815, each at −2.5 (`symmetric` has the same value at 2.5) | none | none found |
| `rho-near-plus-one`, `rho-near-minus-one` | 0.2485410746078907, at 2.5 and at −2.5 | none | none found |
| `tiny-forward`, `large-forward` | as `skew-365d`: the scan does not depend on the forward or the expiry | none | none found |

`vogt` is Gatheral and Jacquier's Example 3.1. `fails-near-the-money` has two stretches, not one:
`g` is positive within 0.0186 of the vertex. `least-variance-1e-8` was built as an edge of the
domain and also fails; nothing in batch 1 says otherwise, but `golden/SVI-SCHEMA.md` does not
list it among the slices that fail, and section G brings it into line.

**More that the tests hold:**

- **The wing bound at its edge.** `b = 2, rho = 0` has both slopes exactly 2.0 and is too steep.
  `b = nextafter(2, 0), rho = 0` has both slopes below 2 and neither wing is too steep. The slopes
  reported for every reference slice are `b (1 − rho)` and `b (1 + rho)`, each formed once.
- **QuantLib's bound is not the library's.** `wing-slope-3` and `wing-slope-4` are valued to
  1e-12 against QuantLib in test 1 and are reported too steep here. One test says both things.
- **Every refusal of section C, at its boundary:** the last accepted value and the first refused.
  A least variance of exactly zero, with every product exact: `a = −0.125, b = 0.5, rho = 0,
  sigma = 0.25`.
- **The sweep of section C,** and its slice as a regression.
- **The flat slice.** `vol` is 0.2 at every `k`; `g` is 1; `p` is the normal density of
  `ln(S_T / F)` with variance `w`, against the library's own `norm_pdf`.
- **The forward.** `forward` on spot 100, rate 0.05, yield 0 at 91, 182, 365 and 730 days against
  the `forward` of the first quote at each expiry in `golden/heston_quotes_quantlib_2026-12-10.json`,
  within 1e-14 of itself. (On Linux the session's Python got a difference of zero.)
- **The two signs.** For a contract and a market, `log_strike_over_forward(strike, forward(...))`
  is minus `ClosedFormQuote::forward_log_moneyness()`, to a stated few units in the last place.
- **`butterfly_test`'s settings:** a narrower range and a different number of points give the
  report they should on `vogt` (a range that ends inside the stretch; a range that misses it).

## F. The build

`src/svi.cpp` joins the library's sources and `svi.hpp` the list of headers that are each compiled
alone. Warnings stay errors on both compilers. The WebAssembly build still passes its size check
and its smoke test; report the artifact's size beside `main`'s.

## G. Two documents, one line each

- `golden/README.md` and `golden/SVI-SCHEMA.md` say the slice file is read by "T7's tests of the
  slice". Name the test file.
- `golden/SVI-SCHEMA.md`, "What the slice file does not say", names `vogt`,
  `fails-near-the-money` and the `wing-slope` slices as the ones in the file because they fail or
  are at the edge. `least-variance-1e-8` fails too (the table above). Add it to that sentence. The
  generator's comment on the edge block may say the same; if you change a comment, regenerate and
  confirm the file's bytes do not change.

## H. The review

When the code and tests are written and green: a review for repeated code, and for anything in
sections C and D that is asserted and not tested, by an agent that did not write the change. Its
findings and how each was closed go in `docs/evidence/T7/review.md`.

## The evidence pack, and the close

T7 closes in this batch (P5, P7, A14):

- `docs/evidence/T7/batch-2/log.md`, in P7's form, with the work order at its top (P3).
- `docs/evidence/T7/summary.md`: the exit checklist, each of ROADMAP's four exit criteria with
  pass or fail and where the proof is; what changed and why; found and not fixed; links. The
  fourth criterion, "the generator reproduces the committed fixture", is batch 1's and CI's
  `golden` job.
- `docs/evidence/T7/build.txt` and `tests.txt`: the builds on each compiler, the whole suite
  before and after, the names of the tests that are new, and each tolerance of section E with its
  measured worst case. `diff.txt`: `git diff --stat` against `46183c7`.
- `docs/evidence/T7/review.md`.

## The commits

Commit as the work divides; these are the least, with their messages. Put in what you found where
a body says so.

1. The library, with this brief, unedited, as `docs/briefs/T7-batch-2-slice.md`:

```
SVI: one expiry's smile as a raw SVI slice

svi.hpp and svi.cpp: SviSlice, the five raw parameters of Gatheral and
Jacquier's equation 3.1 and an expiry; its total variance with slope and
curvature against k = ln(K/F); its volatility; the butterfly function
and the density it gives; and butterfly_test, a scan with a bounded
claim that reports the least g, each stretch where g is negative, both
wing slopes and a verdict. The bound on a wing is Lee's 2, not
QuantLib's 4. Nothing existing changes.

docs/briefs/T7-batch-2-slice.md is the brief.
```

2. The tests:

```
SVI: held to QuantLib, to finite differences and to closed-form prices

tests/test_svi.cpp. The slice's volatility against golden/svi_slice.json
at 1e-12; its slope and curvature against differences of its value; its
density against the second difference of closed-form call prices, and
the sign of g against the sign of each butterfly, on slices that pass
and slices built to fail; the scan's known answers; the wing bound at
its edge; every refusal at its boundary; no NaN and no total variance at
or below zero anywhere in the accepted domain.
```

3. Section G:

```
golden: the slice file's reader named, and least-variance-1e-8 among the slices that fail
```

4. The review's closure, if it changed anything, with a subject that says what.

5. The pack:

```
T7: the evidence pack
```

## Finish

Push `m/T7`. CI's six jobs on the last commit must all pass. Then open a pull request from `m/T7`
into `main`, titled `T7: the slice`, its body the exit checklist from `summary.md` and a link to
it. Do not merge it.

Report, in this order:

1. The branch's head, each new commit's hash and subject, and the pull request's address.
2. Section E's table again with your measured worst case in place of the session's, on each
   compiler.
3. The scan's known answers: any that did not hold to 1e-9, with both numbers.
4. What you did about each of section C's three, and every refusal you added beyond the ruling.
5. Every name that differs from section A's table, and why.
6. The review's findings and how each was closed.
7. The WebAssembly artifact's size beside `main`'s, and CI's run with each job's result.
8. Anything else you decided that this brief did not, and anything found and not fixed.

## Stop and report, without working around it

- A tolerance of section E that fails after you are sure the code is right. Report the measured
  number; do not loosen it and do not change the step.
- A known answer of section E that differs beyond 1e-9 and that you cannot explain.
- Section C's promise needing the ruled domain narrowed in a way a caller would notice at
  ordinary values.
- Any existing test that no longer passes unchanged.
- Anything that would need a change to `wasm/`, `ARCHITECTURE.md`, `README.md`,
  `CONSTITUTION.md`, `ROADMAP.md`, or a golden file's bytes.
