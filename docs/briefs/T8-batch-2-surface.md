# T8, batch 2 — the surface, the calendar test and the price — brief

For Claude Code in `Touchstone`, Opus 5.5, effort high, ultracode off, one session. Written
2026-12-11 by the session orchestrating v2 (claude-fable-5-2), against `m/T8` at `307d417`.

## Why

T8 is ROADMAP's "The fit and the surface". Batch 1 wrote the fit of one expiry's quotes to a
slice, and was audited from its commits: it holds. This batch writes the rest of the milestone:
slices joined across expiries into a surface, a volatility and the butterfly test at any expiry
the surface covers, the calendar test, and a European vanilla priced from the surface. It then
brings `ARCHITECTURE.md` and `README.md` up to date, closes the milestone's evidence pack and
opens the pull request that a fresh review will read.

The owner answered "T8 entry rulings" on 2026-12-11, the recommendation on all nine. Five bear on
this batch: `join: A`, `ends: A`, `calendar: A`, `api: A`, `tolerances: A`. What each ruled is
written where it is used below, in the words he was shown. Where this brief goes further than a
ruling it says so, and those parts are yours to improve and report.

Nothing existing changes its behaviour or its numbers: every test that passes at `307d417` passes
unchanged, and prints what it printed. `wasm/` gains nothing (the binding is T9's). The version
stays 1.1.0. `ROADMAP.md` and `CONSTITUTION.md` do not change, and no golden file's bytes do.

## Read first (P1)

`CONSTITUTION.md` (I4, I6, I19, I20 as amended, I21 as amended, P2 to P7 as amended by A14);
`ROADMAP.md`, T8 and T9; `ARCHITECTURE.md`, whole; `README.md`, whole;
`docs/briefs/T3a-design-rulings.md`, "Standing rules"; `docs/evidence/T8/batch-1/log.md` and
`review.md`; `docs/evidence/T7/summary.md`; `docs/evidence/T6/claims.md`, for the form of a
claims map; `include/touchstone/svi.hpp`, `svi_fit.hpp`, `black_scholes.hpp`, `root_finding.hpp`
and `detail/scales.hpp`; `src/svi.cpp`; `tests/test_svi.cpp`; `golden/SVI-SCHEMA.md`.

## Before anything

1. `git status --short` shows this brief, untracked, and nothing else. An untracked
   `Claude outputs/` is the desktop app's: leave it alone, keep it out of every commit, and go on.
   If anything else is modified or untracked, stop and report.
2. `git fetch origin`, `git switch m/T8`, `git merge --ff-only origin/m/T8`. `git rev-parse HEAD`
   is `307d417635d45701aa50c1d766c1d6c0004df2a1`. If it is anything else, stop and report.
3. Build and run the whole native suite as it stands, on each compiler you have, and keep the
   output: it is the baseline every later run is compared with.

## Standing rules

- **No repeated code,** in the tests as in the library. A formula, a rule, a list or a constant is
  written once. Sections B and D name the places where this batch would repeat T7's code if it
  were written the short way. A review for repeated code by an agent that did not write the
  change is step I.
- **Comments give the reasoning, not the history.** A new or changed comment names no milestone,
  tollgate, ruling, brief or date.
- **Validate, then compute.** An input outside the domain is an `std::invalid_argument` naming the
  reason, and each family has a `require_valid`.
- **An accepted input never produces a NaN.** Section C says where one could appear here.
- **Each product is formed once, in one association,** through `detail/scales.hpp`.
- **No dependency in the library.** Free functions over plain value types; no inheritance, no
  virtual function.

## A. What is added

**Ruled** (`api: A`): `SviSurface`; `require_valid(surface)`; `total_variance` and `vol` of
(surface, k, expiry_years); `butterfly` and `butterfly_test` at any expiry the surface covers, one
body of code with the slice's; `calendar_test(surface, settings)`; `price(option, market,
surface)`, European only; no Greeks from a surface; each expiry fitted on its own.

| Name | What it is |
|---|---|
| `SviSurface` | The slices, in ascending expiry. A plain value: one `std::vector<SviSlice>`. A caller builds it from slices it has, the fit's or its own |
| `require_valid(const SviSurface&)` | Refuses, naming the reason and which slice: no slice; a slice its own `require_valid` refuses; two neighbouring expiries not strictly ascending |
| `total_variance(surface, k, expiry_years)` | `TotalVariance`: `w`, `w′`, `w″` against `k` at that expiry |
| `vol(surface, k, expiry_years)` | The Black volatility there, `sqrt(w) / sqrt(T)` |
| `butterfly(surface, k, expiry_years)` | `Butterfly`: `g` and the density of the smile at that expiry |
| `butterfly_test(surface, expiry_years, settings)` | `ButterflyTestReport` for the smile at that expiry |
| `calendar_test(surface, settings)` | Section D |
| `price(option, market, surface)` | Section E |

The names of types, fields and files beyond these are yours. A header of its own
(`svi_surface.hpp`, with `src/svi_surface.cpp`) is what the session expects; say what you chose.

**Nothing about arbitrage is refused by `require_valid`.** Slices that cross are a valid surface,
as a slice with a negative density is a valid slice: the tests report it.

**Not in this batch, and not in the library** (`ssvi: A`, `api: A`): SSVI; a joint fit across
expiries; any Greek from a surface; an answer outside the surface's first and last expiry.

## B. What each computes

**Ruled** (`join: A`): a straight line in total variance between neighbouring slices at the same
`k`. For an expiry `T` between the neighbouring slices' `T₁ < T₂`, with `t = (T − T₁) / (T₂ − T₁)`:

    w(k, T) = (1 − t) w₁(k) + t w₂(k)

and the same line for the slope and the curvature against `k`, each slice's from its own
`total_variance`. `k` is `ln(K / F)` with `F` the forward at `T`, so "the same `k`" is the same
strike over forward at each expiry, not the same strike.

**At a slice's own expiry the surface is that slice:** every number the surface returns there is
the number the slice's own function returns, exactly. The ruled tolerance is 1e-14 (section F);
the session expects zero, and you get it by not forming the line there at all.

**One body of code with the slice's.** `butterfly` and `butterfly_test` of the surface must not
be a second copy of `g`, of the density, of the scan, of the search for the ends of a stretch or
of the verdict. `src/svi.cpp` already forms `g` from a `TotalVariance` and a `k`; arrange it so
that the slice's functions and the surface's both pass through one implementation that is handed
"the three numbers at `k`" and the two wing slopes. The slice's results must not move by a bit:
T7's tests are the proof.

**The smile between two expiries, and what is said about it.** Put these in the header, where a
caller reads them:

- Between two expiries the smile is not a raw SVI slice. It has no five numbers; it has the three
  numbers at each `k`.
- Its wing slopes are the same line between the two slices' wing slopes, and that is what
  `butterfly_test` reports for it.
- If two neighbouring slices do not cross, then at every expiry between them total variance at
  each `k` does not fall as the expiry rises. So `calendar_test`, which looks at neighbouring
  slices, is a test of the whole surface.
- Nothing is claimed about the butterfly test between expiries. Two slices that each pass do not
  make the line between them pass, and the library does not prove that they do, so it says
  nothing: `butterfly_test` at that expiry is how a caller finds out.

**Measured by the session** on the four `skew-*` slices of `golden/svi_slice.json` taken as a
surface (each at its `expiry_days / 365`), and on the market's four fits: the smile between
expiries passes the butterfly scan at every expiry tried (the table in section F).

## C. What is refused, and what is never returned

**Ruled** (`ends: A`): the surface refuses an expiry outside its first and last, naming the
range. A surface of one slice covers that one expiry.

Refused with `std::invalid_argument` naming the reason: whatever `require_valid(surface)`
refuses; an expiry that is not finite; an expiry below the first slice's or above the last's,
with both ends of the range in the message; and whatever the slices' own functions refuse at that
`k`.

**Where a NaN could appear, and must not.** The line between two slices adds two numbers that
`total_variance` may return as infinities (it saturates; see `svi.hpp`). Two values of `+inf`
are harmless. A slope of `+inf` from one slice and `−inf` from the other is `inf − inf`, and a
weight of zero times an infinity is a NaN as well. Decide what the surface does there, refuse or
saturate, so that it returns a number or refuses, as the slice does; say what you chose; and test
it with slices built to reach it. `butterfly` already refuses anything it cannot compare, and the
surface's must do the same through the same code.

**Beyond the ruling, yours to settle and report:** what `total_variance` of a surface does where
`t` itself cannot be formed (two expiries whose difference underflows or overflows); whether an
expiry equal to a slice's is found by equality of the two doubles (the session's expectation: yes,
and a caller that forms `days / 365` both times gets the slice).

## D. The calendar test

**Ruled** (`calendar: A`): a scan built as `butterfly_test` is. For each neighbouring pair of
slices: the gap in total variance, later less earlier, at evenly spaced `k`; the least gap and
where; each stretch of `k` where the later slice is lower, its ends found by `brent`; and both
wings' slopes compared. Verdicts: none found on the range; the slices cross; a later wing is
flatter.

The reason it is the right test: total variance at a fixed `k` must not fall as the expiry rises
(Gatheral and Jacquier, Lemma 2.1, for dividends proportional to the price). A later slice that
is lower at some `k` breaks it there. A later wing that is flatter breaks it somewhere far out
whatever the range scanned, since the gap then falls without limit.

**Beyond the ruling, decided here, yours to improve and report:**

- **One scan, not two.** `butterfly_test` already walks evenly spaced points, keeps the least
  value and the first place it was found, opens and closes stretches where the value is below
  zero, finds each end by `brent`, and marks an end that is the range's own. The calendar test
  needs exactly that of a different function. Write the walk once and hand it the function; both
  tests call it. `NegativeStretch` serves both.
- **One type for where and how finely a scan looks.** `ButterflyTestSettings` is a range and a
  number of points, with its `require_valid`. The calendar test needs the same three numbers and
  the same refusals. Do not write a second struct with the same fields: give the one type a name
  that fits both tests and use it for both. `svi.hpp` is unreleased, so the old name goes; it is
  not kept as an alias.
- **The report.** For each neighbouring pair, in order of expiry: the two expiries; the least gap
  and the first scanned `k` where it was found; every stretch where the gap is below zero; the
  earlier and the later slice's left and right wing slopes, through `detail::svi_left_wing_slope`
  and `svi_right_wing_slope`; and whether the later left wing is flatter, and the later right. A
  gap of exactly zero is not below zero and starts no stretch. A wing is flatter only if its slope
  is strictly less.
- **The verdict,** over all pairs, the first that applies, as `ButterflyVerdict` is ordered: a
  later wing is flatter (true whatever range is scanned, so first); the slices cross (a gap below
  zero at a scanned point); none found on the range. The report carries every fact either way. A
  surface of one slice has no pair, and its verdict is "none found".
- **Bounded claim, in the same words as the butterfly test's:** it claims nothing outside the
  range it names, and a stretch narrower than the spacing can be missed.
- **A gap that cannot be compared is refused,** not reported: a gap is formed only from two finite
  total variances.

## E. The price

**Ruled** (`api: A`): `price(option, market, surface)`, European only; no Greeks from a surface.

`price(const EuropeanVanilla&, const QuotedMarket&, const SviSurface&)`: the forward at the
option's expiry from `forward(market, expiry)`; `k` from `log_strike_over_forward`; the
volatility from the surface at that `k` and expiry; then the closed form's `price` at
`market.at(vol)`. `QuotedMarket` is the market without a volatility, which is what this function's
caller has. An American contract does not compile.

Every refusal is one the pieces already make, with the piece's own reason: a strike of zero has no
`k`; an expiry outside the surface is section C's; a volatility too large for a double is the
closed form's refusal. It returns a number or refuses.

## F. The tests

T8's remaining exit criteria (ROADMAP): the calendar test gives the same verdict from the surface
and from closed-form prices (I20); a vanilla priced from the surface at a quoted strike and expiry
reprices the quote within a stated tolerance; every v1 test passes unchanged.

Where the new tests go is yours; batch 1's reason for appending to `tests/test_svi.cpp` (its
loaders, and no existing printed line moving) applies here too. One ctest entry a suite.

**Ruled** (`tolerances: A`). The first three rows were batch 1's.

| # | What | Tolerance | The session measured |
|---|---|---|---|
| 4 | The sign of the gap in total variance against the sign of the calendar spread of closed-form prices | none differ | none of 22,011 compared, on 11 pairs (below) |
| 5 | A vanilla priced from the surface, at each of the market's 81 quotes, against the quote's price | 0.02 | 0.0124, 0.0135, 0.0083, 0.0009 by expiry |
| 6 | The surface at a fitted expiry against that slice | 1e-14 | — (zero is expected) |

**Row 4, the two ways.** At one `k`, take the out-of-the-money option at each of the two expiries
(a put where `k < 0`, a call otherwise), struck at `F e^k` with each expiry's own forward, and
price it with the library's closed form at the slice's volatility there. Divide each price by
`S e^{−qT}` at its own expiry. That number rises with total variance and with nothing else, so
the later one less the earlier has the sign of the gap. Compare the two signs at every scanned
`k` of every neighbouring pair, at the scan's defaults, in the generated market's `spot`, `rate`
and `dividend_yield`.

A gap within rounding of zero has no sign that prices can confirm: leave out, and count, every
point where the gap is within 1e-9 of the larger of the two total variances. The session's count
of points left out is zero on every surface below except the one with the same five numbers at two
expiries, where all 2,001 are; there the price route, formed at two different expiries, gave a
sign of its own at 1,598 points, which is why the rule is needed. State the rule and the counts
in the test's output.

Run it on the surfaces that pass and the surfaces built to fail, below, and require that none
differ and that the verdict "the slices cross" is reached exactly when a compared point's spread
of prices is below zero.

**Row 5.** The surface is the market's four fits at the default settings. Each quote is priced as
its own type, from `price(option, market, surface)`, against the market file's `price`. The
session's largest differences were at the strike nearest the forward: 105 at 91, 182 and 365
days, and 110 at 730.

**Row 6.** Every number the surface returns at a slice's expiry (`total_variance`'s three, `vol`,
`butterfly`'s two, the whole `butterfly_test` report) against the slice's own, at each slice of
each surface below.

**Surfaces.** "Reference" is the four `skew-*` slices of `golden/svi_slice.json`, each at its
`expiry_days / 365`. "Fitted" is the market's four fits. The others are two slices, written
`(a, b, rho, m, sigma)`, the earlier at 0.5 years and the later at 1 year.

| Surface | Earlier | Later |
|---|---|---|
| crosses near the money | `(0.02, 0.1, −0.3, 0, 0.1)` | `(0.025, 0.1, −0.3, 0, 0.02)` |
| a later wing flatter, nothing on the range | `(0.01, 0.05, 0, 0.1, 0.1)` | `(0.2, 0.04, 0, 0.1, 0.1)` |
| later lower everywhere | `skew-365d`'s five | `skew-182d`'s five |
| crosses and runs to the right end | `(0.02, 0.1, 0.5, 0, 0.1)` | `(0.0313, 0.1, −0.5, 0, 0.1)` |
| the same five numbers twice | `(0.02, 0.08, 0, 0, 0.15)` | the same |

**Known answers for the calendar scan,** at the defaults (2,001 points from −2.5 to 2.5), from the
session's own transcription. Hold each to 1e-9; the fitted rows to the three digits given.

| Pair | Least gap | At `k` | Stretches below zero | Later wing flatter | Verdict |
|---|---|---|---|---|---|
| reference, 91 to 182 days | 0.005094346615 | 0.25 | none | neither | none found |
| reference, 182 to 365 | 0.007353860947 | 1.72 | none | neither | |
| reference, 365 to 730 | 0.021995577830 | 0.915 | none | neither | |
| fitted, 91 to 182 days | 0.00509 | 0.4975 | none | neither | none found |
| fitted, 182 to 365 | 0.0113 | 0.4625 | none | neither | |
| fitted, 365 to 730 | 0.0217 | 0.895 | none | neither | |
| crosses near the money | −0.003 | 0 | one, from −0.068124885321 to 0.068124885321 (`±sqrt(0.004641)`), neither end the range's | neither (slopes equal: 0.13 left, 0.07 right) | the slices cross |
| a later wing flatter, nothing on the range | 0.163980776338 | −2.5 | none | both (0.04 against 0.05) | a later wing is flatter |
| later lower everywhere | −0.071325829704 | −2.5 | one, both ends the range's | both (0.06125 against 0.081; 0.00875 against 0.009) | a later wing is flatter |
| crosses and runs to the right end | −0.2387 | 2.5 | one, from 0.113 to the range's end | the right (0.05 against 0.15), not the left (0.15 against 0.05) | a later wing is flatter |
| the same five numbers twice | 0 | −2.5 | none | neither | none found |

Add a surface of three slices whose first pair is clean and whose second crosses (`skew-91d`'s
five at 0.25 years before the two of "crosses near the money": the first pair's least gap is
0.024387714750 at `k = 0.015`), and hold that the report puts the stretch in the second pair.

**Known answers for the join,** on the reference surface, to 1e-12 scaled as `golden/SCHEMA.md`
scales a difference:

| Days | `k` | `w` | `vol` | `w′` | `w″` |
|---|---|---|---|---|---|
| 136 | −0.3 | 0.022081502429541969 | 0.24343963478687644 | −0.046598825021476124 | 0.004942860466869597 |
| 136 | 0 | 0.0091422923117784072 | 0.15664066910962544 | −0.029682635824101146 | 0.28239892115039275 |
| 136 | 0.25 | 0.0080531281216977631 | 0.1470141991046444 | 0.0053512440412394134 | 0.016464494755550785 |
| 273 | −0.3 | 0.043543213132844602 | 0.24128223403239624 | −0.069033283424382118 | 0.0087840938744844218 |
| 273 | 0 | 0.024002494114944256 | 0.17914029895714869 | −0.054265942659794317 | 0.17805421616832299 |
| 273 | 0.25 | 0.016584765180401693 | 0.14890859711964738 | −0.0092228825529119503 | 0.1251845288906221 |
| 547 | −0.3 | 0.082499177411289643 | 0.23462677879834675 | −0.088855799726067045 | 0.015408286334976019 |
| 547 | 0 | 0.056977370957121329 | 0.19498624335926583 | −0.078872674372865738 | 0.067593490583325947 |
| 547 | 0.25 | 0.040882056205661318 | 0.16516542322584292 | −0.044199574153863232 | 0.17911679286466955 |

The expiry is `days / 365`. The butterfly scan of the reference surface at those three expiries,
at the defaults: least `g` 0.276471647936 at 136 days, 0.300539163346 at 273 and 0.339821109934
at 547, each at `k = −2.5`, verdict "none found". Hold those to 1e-9. On the fitted surface the
session found a least `g` between 0.30 and 0.35 a quarter, a half and three quarters of the way
between each pair of expiries; report yours.

**More that the tests hold:**

- The slope and the curvature the surface returns between expiries, against finite differences
  of its value, with T7's steps and tolerances, through T7's test code and not a copy of it.
- `butterfly_test` of a surface whose earlier slice is `fails-near-the-money`: at that slice's
  expiry the report is the slice's, and between expiries it is whatever the scan finds, with every
  stretch's ends roots of the surface's own `g`.
- The price: put-call parity through the surface at one strike and expiry; the price at a slice's
  expiry equal to the closed form's at the slice's volatility; an American contract refused at
  compile time (as the existing tests hold such a refusal, if they do; otherwise say how you
  held it).
- Every refusal of section C and of `require_valid(surface)`, at its boundary, with its reason:
  just inside the first and last expiry and just outside; one slice; no slice; equal expiries;
  descending expiries; a slice that is refused, named by its place.
- Section C's NaN: a sweep in the manner of T7's and batch 1's over surfaces, `k` and expiries,
  counting what is accepted and refused, with no NaN anywhere accepted.
- The calendar scan's settings refused as the butterfly scan's are, through the one
  `require_valid`.
- Every default a new header gives, held by a test, as batch 1's review asked of its headers.

## G. The build

The new source joins the library's sources and the new header the list of headers that are each
compiled alone. Warnings stay errors on both compilers. The WebAssembly build still passes its
size check and its smoke test; report the artifact's size beside `main`'s (214,865 bytes at
`307d417`).

## H. The documents

ROADMAP makes `ARCHITECTURE.md` and `README.md` T8's to bring up to date. T7 left both alone, so
this covers T7's slice as well as T8's fit and surface. Write in each document's own manner; the
content is below, the sentences are yours, and every claim you add goes in the claims map.

**`ARCHITECTURE.md`:**

- **Status.** It describes the library as it stands on this branch: 1.1.0 as released, and the
  volatility surface, which is in the repository and not in a release until the next one. Do not
  call the surface 1.2.0: T9 releases it and changes this sentence. Its new claims are mapped in
  `docs/evidence/T8/claims.md`.
- **§1.** What the library now is: add one underlying's volatility surface, as SVI slices, their
  fit to quotes, the two tests, the join and a European vanilla priced from it. **What is
  claimed** gains: the slice's volatilities against QuantLib's (T7's numbers); the fit's three
  tolerances; the two tests' agreement with closed-form prices; the repricing of the market.
  **What is not** gains: the fit is the best found from fixed starts, not a proven global best;
  each test is a scan with a bounded claim; nothing outside the first and last expiry; nothing
  about butterflies between expiries beyond what the scan at that expiry finds; the market is
  generated, not market data. Its last sentence lists what is outside the scope ("no term
  structure, no stochastic volatility, no second underlying"): keep it true, and say which term
  structure is meant now that volatility has one.
- **§2, §3.** The diagram and the counts (golden files, ctest entries, translation units,
  headers), recounted from the tree and not from memory; `golden/`'s row; `src/`'s list.
- **§4.** Rows for `total_variance`, `vol`, `butterfly`, `butterfly_test`, `fit_svi_slice`,
  `nelder_mead`, the surface's functions, `calendar_test` and the surface's `price`, each with its
  header and its defaults. A paragraph on the coordinate, `k = ln(K/F)`, and its sign against
  `forward_log_moneyness`. A paragraph that a slice or a surface with an arbitrage is a valid
  value, and the tests report it.
- **§5.** How each is built: the form the total variance is evaluated in and why; `g` and the
  density; the scan; the fit's two levels, its weights, its limits and its starts; the join; the
  price.
- **§6.** Whatever the library's own rules gain: no NaN from an accepted slice, fit or surface;
  one scan; the wing slopes formed once.
- **§7.** Unchanged. Timings are T9's.
- **§8.** The decisions, each with its reason: Lee's 2 and not QuantLib's 4; QuantLib's fit held
  at the volatilities and not the parameters; the fit's objective and its first-order weight; a
  straight line in total variance at the same `k`; refusing outside the first and last expiry;
  each expiry fitted on its own; committed reference bytes are Linux's.
- **§9.** "Volatility surfaces" leaves the list of what is out of scope. What the surface does not
  do joins it: SSVI and any joint fit; Greeks from a surface; an answer outside the first and last
  expiry; a join that is proved free of butterflies; bid and ask.
- **§10.1.** T7's row, passed 2026-12-10. T8's row with what it added and no date; the date is
  written when T8 passes.
- **§11.** One row, with the day you write it.

**One thing to get right in every sentence about the fit.** Its numbers are the same on one build
every time, and differ in late digits between builds: on the session's g++ 13.3 the four fits
took 2,315 to 2,406 evaluations where yours took 2,298 to 2,387, and the fitted volatility at
91 days was 2.21855e-06 from QuantLib's where yours was 2.21858e-06. Claim determinism for one
build. Do not claim the same bits across compilers or platforms.

**`README.md`:** the opening description; the sentence quoting I20, which now has the surface's
two agreements; the status table, which gains T7 as passed (T8's row is written when it passes);
the layout and the table of test suites; anything else the surface made untrue.

**`docs/evidence/T8/claims.md`:** in the form of T6's, numbered on from T6's last (182), every
claim this batch adds to or changes in `ARCHITECTURE.md`, each against the test or file that
holds it, and each earlier row it replaces named.

**`golden/verify_svi_fit.py`:** a `slices` row whose `expiry_days` is not one of the market's
ends the run in a `KeyError` traceback (the audit planted one). Make it a named failure like the
others. It exits 1 either way, so this is the message only.

## I. The review

When the code, the tests and the documents are written and green: a review by an agent that did
not write the change, given the diff and these three questions. Is anything in this batch a
second copy of something in T7's or batch 1's code, in the library, the tests or the documents'
numbers? Is anything in sections B, C and D asserted in a header and not tested? Does every
sentence added to `ARCHITECTURE.md` and `README.md` have a row in the claims map, and does the
row's test or file hold it? It tests the code's claims by mutation, as batch 1's did, with at
least: the weight `t` turned round; the line formed at the same strike and not the same `k`; the
verdict's order; a pair skipped; "flatter" as less-or-equal; the gap's sign; an expiry just
outside the range accepted; the surface's `price` reading the wrong expiry's forward. Its findings
and how each was closed go in `docs/evidence/T8/review.md`.

## The evidence pack, and the close

T8 closes in this batch (P5, P7, A14):

- `docs/evidence/T8/batch-2/log.md`, in P7's form, with the work order at its top (P3).
- `docs/evidence/T8/summary.md`: the exit checklist, each of ROADMAP's five exit criteria with
  pass or fail and where the proof is; what changed and why across both batches; found and not
  fixed, batch 1's four included; links.
- `docs/evidence/T8/build.txt` and `tests.txt`: the builds on each compiler, the whole suite
  before and after, the names of the tests that are new, and each of the six tolerances with its
  measured worst case. `diff.txt`: `git diff --stat` against `af1b934`.
- `docs/evidence/T8/review.md` and `claims.md`.

## The commits

Commit as the work divides; these are the least, with their messages. Put in what you found where
a body says so.

1. The library, with this brief, unedited, as `docs/briefs/T8-batch-2-surface.md`:

```
SVI: slices joined into a surface, the calendar test, and a price from it

SviSurface, slices in ascending expiry. Between two expiries the total
variance at each k, its slope and its curvature are a straight line
between the two slices'; at a slice's expiry the surface is the slice.
It refuses an expiry outside its first and last. butterfly and
butterfly_test at any expiry it covers, through the slice's own code.
calendar_test, a scan with a bounded claim over each neighbouring pair:
the least gap in total variance, each stretch where the later slice is
lower, both wings' slopes compared, and a verdict. price(option, market,
surface) for a European vanilla. One scan and one settings type serve
both tests. Nothing existing changes its numbers.

docs/briefs/T8-batch-2-surface.md is the brief.
```

2. The tests:

```
SVI surface: held to the slices, to closed-form prices and to the market

The surface at a slice's expiry against the slice; the join's known
answers; the calendar scan's known answers on surfaces that pass and
surfaces built to fail; the sign of each gap against the sign of the
calendar spread of closed-form prices; each of the market's 81 quotes
repriced from the fitted surface within 0.02; every refusal at its
boundary; no NaN from anything accepted.
```

3. The documents:

```
ARCHITECTURE and README: the slice, the fit and the surface

Both brought up to the library as it stands, with every added claim
mapped in docs/evidence/T8/claims.md.
```

4. `golden/verify_svi_fit.py`'s message, with a subject that says what.

5. The review's closure, if it changed anything, with a subject that says what.

6. The pack:

```
T8: the evidence pack
```

## Finish

Push `m/T8`. CI's six jobs on the last commit must all pass. Then open a pull request from `m/T8`
into `main`, titled `T8: the fit and the surface`, its body the exit checklist from `summary.md`
and a link to it. Do not merge it.

Report, in this order:

1. The branch's head, each new commit's hash and subject, and the pull request's address.
2. Section F's rows 4, 5 and 6 with your measured worst case in place of the session's, on each
   compiler, and the count of points row 4 compared and left out.
3. The known answers of section F: any that did not hold to its tolerance, with both numbers.
4. What you did about section C's NaN, and every refusal you added beyond the rulings.
5. How the slice's and the surface's butterfly code, and the two scans, became one; the name you
   gave the scan's settings; every other name you chose.
6. The review's findings and how each was closed.
7. The WebAssembly artifact's size beside `main`'s, and CI's run with each job's result.
8. Anything else you decided that this brief did not, and anything found and not fixed.

## Stop and report, without working around it

- A tolerance of section F that fails after you are sure the code is right. Report the measured
  number; do not loosen it and do not change the step.
- A known answer of section F that differs beyond its tolerance and that you cannot explain.
- Any point where the two ways of row 4 differ.
- Any existing test that no longer passes unchanged, or prints a different line.
- Anything that would need a change to `wasm/`, `CONSTITUTION.md`, `ROADMAP.md`, the version, or
  a golden file's bytes.
- Anything in `ARCHITECTURE.md` or `README.md` you would have to claim without a test or a file
  to hold it.
