# T8 batch 1 · the review

**Who:** a subagent of the session (claude-opus-5-5) that did not write the change. It was given
the diff, the project's standing rules and the brief's three questions, not the author's
conclusions.

**What:** `af1b934..25c2775`. That covers `minimise.hpp`, `svi_fit.hpp`, `svi_fit.cpp`, the
helper added to `scales.hpp`, the suites `minimise` and `svi-fit`, the fit's generator and
verifier, the changes to `verifier_common.py` and `verify_svi_slice.py`, and the CI steps.

**How:** it read the change and built it in its own worktree (g++ 15.2, RelWithDebInfo). It
tested each claim by mutation: one edit to a source file, a rebuild, a run of the `svi-fit`
suite (and of `minimise` for the simplex's mutants), then a revert. It ran 69 mutants.

**Its overall finding:** none of the mutants the brief names survives: a limit dropped, the
weight dropped, the sign of `d`, the best start not taken. Neither does any flag swapped or the
quotes left unsorted. Four things were sound as written: the simplex's handling of values that
are not finite, the order-independence, the choice among the starts, and the CI step. The gaps
were in five places:

- the report's fields;
- the fit's `runtime_error` paths;
- the Nelder–Mead steps;
- refusals that were never checked with their reasons;
- some repeated code, in the library, the tests and the Python.

**Closed in** `75ff912` ("The review's closures: wing slopes formed once, shared file checks, and
the tests it asked for"), except where a row says otherwise.

## Findings and how each was closed

| # | Finding | Closed |
|---|---|---|
| 1 | The wing slopes `b (1 − rho)` and `b (1 + rho)` are formed twice, in `svi.cpp` and `svi_fit.cpp`, and in neither through `scales.hpp`. The fit promises its slopes are below the limit "as `butterfly_test` computes them", which holds only while the two copies agree | **Fixed.** `detail::svi_left_wing_slope` and `svi_right_wing_slope` in `scales.hpp`. Both files call them, and so does the test of the held wing. `butterfly_test`'s numbers are unchanged: it is the same expression, now in one place. |
| 2 | The new suite's market loader repeats the older `load_market_file`: the path, the read, the schema, the grouping by expiry | **Fixed.** `MarketFile` now carries the file's quotes. The fit's suite builds its expiries from them, so the path, the read and the schema check are done once. The older loader was edited in place in the same number of lines, so no older test's printed `file:line` moves. |
| 3 | `generate_svi_fit.py` re-forms `expiry_years`, and its check that QuantLib's time is `days/365` repeats the market generator's in another form | **Fixed.** `require_days_over_365(expiry_days, time, what)` in `generator_common.py`, used by both generators. Both still write their committed files byte for byte (CI's regenerate steps). |
| 4 | The schema-id check is written out in four verifiers and the counts check in three | **Fixed.** `check_schema` and `check_counts` in `verifier_common.py`, used by all five verifiers. Each verifier prints exactly what it printed before (diffed). The American verifier's counts check is now the same exact comparison as the others'. |
| 5 | `defaults_relied_on.day_count` in `svi_fit.json` repeats the `oracle` block's `day_count` | **Not changed.** They record different things. The `oracle` block's entry is the convention every golden file shares. The other records that `SviInterpolatedSmileSection`'s own day-counter argument was left at its default, Actual/365 Fixed. That is a default the generator relies on, and checks with `require_days_over_365`. Dropping it would also change the committed file's bytes, which only Linux can write. |
| 6 | The fit-file test compares the market's name to a literal that repeats the path in `tests/CMakeLists.txt` | **Fixed.** It compares the name with the last component of the path the tests read, `fixture_path("TOUCHSTONE_HESTON_QUOTES_PATH", …)`. |
| 7 | Comments and messages call the six-digit landings "the transcription of the method that the fit was specified from": history, and a reference to the brief | **Fixed.** They are "where an independent implementation of the same method, in Python, lands on the market … recorded to six digits". The function is `recorded_landings()`. |
| 8 | The refusal "the ceiling on a overflows a double" is not in the header and not tested | **Fixed.** The header lists it. "every refusal, at its boundary" straddles it: a quote at a volatility of 1e100 is accepted with the ceiling's setting at 1e100 and refused at 1e300. |
| 9 | The `2 vol T` branch of the total-variance refusal is untested: both straddles trip on `vol² T` | **Fixed.** A quote at a volatility of 0.9 with `T` = 1.5e308 is refused. The test first REQUIREs that `vol² T` is finite there. |
| 10 | No test reaches any `runtime_error`. The sweep counts one as acceptable, so dropping the convergence check, its `f_tolerance` exemption, the wing check or `require_valid(slice)` all survive | **Fixed, except two guards.** A new case fits a flat smile and requires it fitted flat, not refused. It also requires a `runtime_error` naming the cause when `max_evaluations` is 3. The sweep now requires that nothing is refused (528 of 528 fitted). Dropping the exemption, the convergence check or the objective's normalisation is now caught. **Not closed:** the wing check and `require_valid(slice)` guard against a fault elsewhere. The inner limits, with their margin, keep every answer's wing slopes below the limit, so no input reaches the wing check while the rest is right. They keep the least total variance above zero only while the floor on `a` is zero or above, the default; below it `require_valid(slice)` is reached, and a test now holds its refusal (corrected after T8's tollgate, `verdict.md` defect 2 and `tollgate.md`). |
| 11 | The report's fields are loosely tested: `rms_error` without its root, `objective` scaled, the last evaluation uncounted and `starts` as 1 all survive | **Fixed.** For each market fit, `rms_error` equals the test's own root-mean-square bit for bit. `objective` matches the sum the test forms from the slice to 1e-6 relative. A new case holds `starts` to 12 and `evaluations` to one more than the twelve single-start fits' searches. |
| 12 | The wing margin is tested only as "below 2"; `1 − 1e-6` survives | **Fixed.** Each held slope must be at least `2 (1 − 1e-11)`, as well as below 2. |
| 13 | The rank tolerance is unexercised: 0, 1e-6 and 1e-3 all survive | **Fixed for 1e-6 and 1e-3; 0 left.** A new case fits a slice of sigma 300, held at its sigma, at the market's strikes. Over the quotes, `sqrt(y² + 1)` is 1 to a part in a million, so the columns for `A` and `c` are nearly dependent. It is recovered to 5.6e-17, and 1e-6 and 1e-3 both now fail it. **Left:** no case was found that tells 0 from `64 ε`. The comment now gives the reason for the value. |
| 14 | Two corners of the face enumeration are never needed: with only the pairs `j = i + 2` kept, every test passes | **Fixed.** A new part of "every limit is a setting" fits the symmetric slice (wings of 0.08) with both wings held below 0.04. The answer sits on both, with `rho` exactly 0, and the mutant now fails. |
| 15 | `c ≥ 0` is redundant unless `max_abs_rho = 0`, and that setting is only checked as accepted | **Fixed.** With `max_abs_rho = 0`, a frown symmetric about `k = 0` must be fitted flat (`b = 0`, `rho = 0`, the flag set), with the reported objective equal to the slice's. Dropping `c ≥ 0` now fails it. |
| 16 | NaN `max_abs_rho`, `max_wing_slope` and `min_sigma`, and an infinite `start_sigma`, are never fed; `require_valid` is never called directly | **Fixed.** Each is refused with its reason, and so is a NaN `start_m`. Every refusal or acceptance of a setting now calls `require_valid` itself as well as the fit. |
| 17 | `test_minimise.cpp` checks refusals without their reasons | **Fixed.** Each refusal is checked with its reason, through `require_valid` and through `nelder_mead`. |
| 18 | The simplex's coefficients, "both must hold", the stable order and a budget of 0 are untested; seven mutants survive | **Fixed, except the sort.** "each step is the one its coefficients make" runs three searches in one variable from 0 with a step of 1. A table of values forces reflection, expansion, outside and inside contraction, shrink, and a tie. Every point evaluated is a dyadic number and is checked exactly. "both stopping tests must hold" is a valley steep enough that the x test holds 3.6e-10 from the floor, while the f test goes on to the floor itself. "a budget of nothing evaluates nothing" checks the result. **Left:** `std::sort` for `std::stable_sort` is an equivalent mutant here. libstdc++ sorts ranges this short by insertion, which is stable, but the tie test would catch an unstable sort. |
| 19 | The sigma floor is checked only in the answer; ignoring it during the search survives | **Fixed.** In the `min_sigma = 0.3` case, the `m` returned must be the best at that sigma: moved by 1e-5 either way, with the other numbers kept, the slice fits worse. The largest error of each held limit is now also checked, to 1%. The header says a `start_sigma` below the floor starts on it. A new case holds that: from 0.001 with the floor at 0.3, the fit lands on the same answer. |

The reviewer also checked these and found them sound: the input-order determinism, the start
selection, the weight, the sign of `d`, each `a`, `rho` and wing flag, `days_per_year` in
`tests/row_inputs.hpp`, and the CI step.

The review's list of header claims without a test also names the defaults. A new case in each
suite now holds every default its header gives.

## The mutants, rerun against the closed tests

All 69 of the reviewer's mutants, rerun with its own harness in this tree, at `75ff912`'s
content: g++ 15.2, RelWithDebInfo, suites `svi-fit` and, for the simplex, `minimise`.

| | Caught | Survived |
|---|---|---|
| Before the closures (`25c2775`) | 35 | 34 |
| After (`75ff912`) | 61 | 8 |

**Newly caught (26):**

- `c >= 0` dropped;
- the last of equal starts kept;
- the pairs `j = i + 2` only;
- rank tolerance 1e-6, and rank tolerance 1e-3;
- wing margin `1 − 1e-6`;
- `objective` scaled;
- rms without its root;
- the objective not normalised;
- the exemption dropped, and the convergence check dropped;
- the flat flag never set;
- the last evaluation not counted;
- `starts` reported as 1;
- an infinite `start_sigma` passing;
- a NaN `max_abs_rho` passing, and a NaN `min_sigma` passing;
- `require_valid(search)` not called;
- the ceiling's overflow check dropped;
- the `2 vol T` check dropped;
- the sigma floor ignored in the search;
- in the simplex:
  - the f test dropped;
  - shrink 0.6;
  - inside contraction 1/4;
  - outside contraction strict;
  - a budget of 0 reported converged.

**Still surviving (8), each equivalent or unreachable:**

| Mutant | Why it survives |
|---|---|
| The single face `c = 0` never tried | Equivalent. With `c = 0` the rho lines force `d = 0`, so the face can only win at a corner it shares with a rho line, and the corners are tried. |
| Rank tolerance 0 | No case found (finding 13). |
| `require_valid(slice)` dropped | Unreachable at a floor on `a` of zero or above, the default (finding 10). Below a floor of zero it is reached, which T8's tollgate found; the test "below a floor of zero on a, a best fit without a least total variance above zero is refused" now holds the refusal (corrected after the tollgate). |
| The wing check dropped | Unreachable while the inner limits and margin hold (finding 10). |
| The stationary point not tried first | Equivalent: the faces include the free one, so only the work changes. |
| `inside` re-tests a face's own lines | Equivalent but for rounding on the line itself, which no test reaches. |
| A NaN `max_wing_slope` let through the first test | Equivalent: the remaining `!(x <= wing_slope_bound)` still refuses a NaN, with the same reason. |
| `std::sort` for `std::stable_sort` | Equivalent in libstdc++ for three or four vertices (finding 18). |

The reviewer's scratch harness, mutant lists and results are not committed. They are a
mutation tool, not a test.
