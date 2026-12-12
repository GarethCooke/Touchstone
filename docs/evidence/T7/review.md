# T7 · the review

**Who:** a subagent of the session (claude-opus-5-5) that did not write the change, given the
code and the brief's sections C and D, not the author's conclusions. **What:** `95a6f3c..0ea71f7`,
the library, the tests and section G's two documents. It was asked to look for repeated code,
and for anything sections C and D assert that no test holds. **How:** it read the change,
built it under the scratchpad (g++ 15.2, RelWithDebInfo), and checked each "not tested" claim
by mutation. It changed one line of a `git archive` copy, rebuilt, and ran
`--test-suite="svi*"`. The repository was not touched.

**Its overall finding:** the library is sound; the tests were not. Four of the library's rules
could be broken with every test still passing. No comment carried history. No inheritance,
virtual function or dependency was added. Each family has a `require_valid`. The checks moved
out of `black_scholes.cpp` keep their order and their messages.

**Closed in** `2abd086` ("SVI: the forward from logarithms past a normal growth factor, an
unconverged root search refused, and the tests the review asked for"), except where a row says
otherwise.

## Findings and how each was closed

| # | Severity | Finding | Closed |
|---|---|---|---|
| R1 | medium | The regression slice of section C.1 (equation 3.1 as written rounds to zero) is typed out in two tests | **Fixed.** `rounds_to_zero` and `rounds_to_zero_at` are named once and used by both. |
| R2 | low–medium | The slope and curvature tests repeat one loop; the row comparison against QuantLib is written twice | **Fixed.** `derivative_errors(member, steps_per_sigma, difference)` runs both. `row_error(row)` makes the comparison, and the file test and QuantLib's-bound test both use it. |
| R3 | low–medium | The tests re-derive four library rules by the library's own route: the least variance's association, the settings' refusals, the verdict's precedence and the too-steep rule | **Fixed.** The sweep takes `a` from `detail::svi_least_total_variance`. It validates settings through `require_valid(settings)` and records what is refused. The verdict and too-steep re-derivations are gone. The review warned that deleting the verdict copy would leave a right-wing-only verdict caught by nothing. A new test, "one steep wing is enough, and it comes before a negative density", takes `b = 1.5, rho = −0.5` (left slope 2.25, right 0.75). It asserts `WingTooSteep` with only the left wing too steep, and a negative stretch present. |
| R4 | low | Small repeats: `nextafter(1, 0)` twice, an ordinary slice twice, the exact-zero slice twice, `density / strike` twice, `relative_error` twice, "507 rows" restating the count, `/ 365.0` here and in `test_american.cpp` | **Fixed**, except the last: `below_one`, `ordinary` and `least_exactly_zero` are named once. The density over the strike and the relative error are each formed once, and the count comes from the file. **Not changed:** `days_per_year`. The other copy is in an existing suite, and sharing it would edit that suite for a single constant that the golden files' convention fixes. |
| R5 | low, optional | `brent_budget` restates `implied_vol.cpp`'s reasoning; the test forms `e^{rT}` itself; refusal prefixes are mixed (`touchstone:` and `svi:`) | **Not changed.** The reviewer marked these optional. The budgets differ because the brackets differ. `e^{rT}` in the test is an independent route, as it should be. The `touchstone:` messages are the closed form's, moved unchanged into shared checks, and the brief keeps every existing message. |
| G1 | medium | "A scanned point where `g` is exactly zero does not start a stretch" was never exercised: at the reported root `g` is 1.4e-17, and the mutant `g <= 0.0` passed every suite | **Fixed.** The test walks `nextafter` up from below Brent's root on `vogt` until `g` is exactly 0.0 (at k = 0.64240787786938069), and REQUIREs that it gets there. It then scans from that `k` and asserts the stretch starts there and is not marked as the range's end. The mutant now fails it. |
| G2 | medium | `butterfly`'s refusal of an infinite `w`, `w′` or `w″` is untested; deleting it passes, giving `g = 0.9375` from `w = +inf` | **Fixed.** Two new cases in "the refusals a double's range adds". In `level` (`a` = largest double, `b = 1`, `rho = 0`, `sigma = 1`) at `k = 1e300`, `w` is +inf. In `narrow` (`sigma` = smallest subnormal) at `k = m`, `w` is finite and the curvature is infinite. Each is refused with its reason. The mutant now fails. |
| G3 | low–medium | No refusal's reason is checked; so the `k − m` overflow check and the forward's growth-factor check are unobservable (the next check refuses instead) | **Fixed.** Every refusal of the slice, the coordinate, the forward and the settings checks a substring of its message (`CHECK_THROWS_WITH_AS` with `doctest::Contains`). Deleting the `k − m` check now fails. The forward's growth-factor refusal no longer exists (C2), so there is nothing left to observe. |
| G4 | low–medium | "The density integrates to one for a slice with no arbitrage" is untested | **Fixed.** A new test applies the trapezoid rule over `k` in [−50, 50], at a hundredth of `min(sqrt(least w), sigma)`, on the 13 reference slices whose scan finds nothing. Tolerance 1e-9; worst 1.3e-13 (`sharp-vertex`). |
| G5 | low | The difference from QuantLib's strike clamp at 1e-6 is untested | **Fixed.** A new test on `skew-365d` asserts that the volatility at K = 1e-7 is above the one at K = 1e-6. |
| G6 | low | Two added refusals are straddled loosely: `h` at 1e300 against 1e308, `g` at `b` = 1e150 against 1e300 | **Not changed.** These refusals are `isfinite` checks of a computed value, not a threshold on an input. Their boundary is wherever the expression first rounds to +inf, and that depends on its rounding, not on a constant the tests could name. The straddles now check the message (G3), so each shows which check refused. |
| G7 | low | The known-answer test and the `vogt` settings test do not print their worst difference | **Fixed.** Both print it: 9.4e-16 and 3.5e-16, against 1e-9. |
| G8 | low | "…and the first is reported" checks only that `g` is equal at both ends | **Fixed.** The test now asserts `least_g_at == −2.5`. |
| C1 | low | `butterfly`'s documented refusal bound omits `\|w′/w\|`, which the code forms alone and which can overflow first (probe: `sigma = 1e-305` at `k = 1e-313`) | **Fixed.** `svi.hpp` lists `\|w′ / w\|` among the quantities above about 1e308. |
| C2 | low | `forward` refuses `{1e-300, 710, 0}` at T = 1 though the forward is 2.2e8, and is 0.26% off on `{1e300, −740, 0}` (subnormal growth factor) | **Fixed.** Where `e^{(r−q)T}` is not a normal double, the forward is formed as `e^{ln S + (r−q)T}`. Every market with a normal growth factor gets the same product as before. New tests hold the two cases to 1e-12 against 40-digit values: 2.2339947661617111e8 and 4.1887398800480492e-22. The header says when logarithms are used. |
| C3 | low | `root_between` discards Brent's `converged`; the comment claimed a bound Brent does not have | **Fixed.** A search that runs out of steps throws `std::runtime_error`, and the header says so. The comment now says Brent has no proven bound that small. |

The reviewer also checked several things and found them sound:

- the rearranged total variance (the denominator stays above zero, and the added term is never negative);
- the "factor of three" bound on the `k − m` and `h` refusals;
- that no density can be NaN;
- that `k == 0` exactly when K == F.

## The review's mutants, rerun against the closed tests

The same mutation copy, refreshed to `2abd086`, built with g++ 15.2, running
`--test-suite="svi*"`.

| Mutant | Before the closure | After |
|---|---|---|
| 0: none | 23 cases pass | 26 cases pass |
| 1: `negative = g <= 0.0` (G1) | survived | **caught** by "a scanned point where g is exactly zero does not start a stretch" |
| 2: delete the `k − m` overflow check (G3) | survived | **caught** by "the refusals a double's range adds, either side of each" |
| 3: delete `butterfly`'s check of a finite `w`, `w′`, `w″` (G2) | survived | **caught** by "the refusals a double's range adds, either side of each" |
| 5: verdict looks at the right wing only (R3) | caught only by the sweep's re-derivation | **caught** by "one steep wing is enough, and it comes before a negative density" |
| 6: least `g` keeps the last of equals (`<=`) | caught by a known answer | **caught** by the known answers and by the symmetric test (G8) |
| 7: delete the check that Brent converged (C3) | — | **survives**, as expected: no slice in any test, the sweep's included, exhausts 4,000 steps, and I found no bracket that does. The check guards a case that is not expected to arise. |

The review's mutant 4, which deleted the forward's growth-factor check, no longer applies:
C2 removed that check.

## The review's other observation

Its table marks "`vol` is +inf only where the volatility itself overflows" as asserted and untested.
The sweep shows `vol` is never NaN, and that a finite `w` with `T ≥ 1` gives a finite volatility.
That `vol` reaches +inf only at the limit is true by reading `sqrt(w) / sqrt(T)`; no test holds the
limit itself. That is listed in `summary.md` under found and not fixed.
