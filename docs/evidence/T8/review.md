# T8 batch 2 · the review

**Who:** a subagent of the session (claude-opus-5-5) that did not write the change. It was given
the diff, the brief's three questions and the mutants the brief names, not the author's
conclusions.

**What:** `307d417..0bbb0ea`, the first four commits of batch 2: the library (`svi_surface.hpp`,
`svi_surface.cpp`, `detail/svi_scan.hpp`, and the changes to `svi.hpp`, `svi.cpp`,
`detail/scales.hpp`), its tests, `ARCHITECTURE.md`, `README.md`, the claims map, and
`verify_svi_fit.py`.

**How:** it read the change and built it in its own worktree (g++ 15.2, RelWithDebInfo). It
tested each claim by mutation: one edit to a library source, a rebuild, a run of the three new
suites, then a revert. Every survivor also passed `svi`, `svi-butterfly`, `svi-limits`,
`svi-fit` and `minimise`. It ran 51 mutants. 41 were caught and 10 survived: nine were real
gaps, and one is probably equivalent.

**Its overall finding:** nothing was wrong in the core arithmetic. Every mutant the brief names
was caught except two: the price reading the wrong expiry's forward, and the line formed at the
same strike rather than the same `k`. Those survived because no test checked a price between
expiries in a way that depends on the volatility. The other gaps were these:

- how the verdict is gathered over more than one pair;
- the joined wing slopes and the settings of a butterfly report between expiries;
- one statement in a header that no test held;
- one real defect: an accepted surface could return a total variance of exactly zero.

Three sentences of the documents were wrong.

**Closed in** `feb3b16` ("The review's closures: a join that underflows refused, and the tests it
asked for"), except where a row says otherwise.

## The three questions

1. **A second copy of T7's or batch 1's code?** None in the library: the scan, the butterfly
   test, `g` and the density are T7's code moved unchanged into `detail/svi_scan.hpp` and
   `detail::svi_butterfly`. Every caller goes through them, and T7's suites print T7's numbers.
   In the tests there were four copies (finding 9) and repeated literals (finding 10). In the
   documents, a few figures were written in two places (findings 8 and 12).
2. **Asserted in a header and not tested?** Findings 1, 3, 4, 6, 11 and 14.
3. **Every new sentence mapped, and held by its row?** Four rows were wrong or did not hold as
   written (201, 224, 226, 229). One marked a printed figure as asserted (246). Two README
   changes had no row. Findings 5, 7, 8 and 13.

## Findings and how each was closed

| # | Finding | How it was closed |
|---|---|---|
| 1 | No test checks a price between expiries in a way that depends on the volatility. Three mutants survive: `price` reading the earlier slice's forward, the later slice's, and the line formed at the same strike. Put-call parity, the only check between expiries, holds at any volatility. At `T = 1.25`, `K = 110`, the earlier forward moves a call by 0.057, beyond the repricing tolerance. | **Fixed.** "a price from the surface: at a slice's expiry, and put-call parity" now also prices 90 options between expiries: the fitted surface, a quarter, a half and three quarters of the way between each pair, at five strikes, calls and puts. Each must equal (`==`) the closed form at the surface's volatility at `k` from the forward at the option's own expiry. All three mutants are now caught. |
| 2 | How the verdict is gathered over pairs is barely tested. Three mutants survive: "flatter" from the last pair only, "cross" from the last pair only, "flatter" from the first pair only. | **Fixed.** New case "over three slices, the verdict is gathered from every pair". It has three three-slice surfaces: flatter, then clean; crossing, then clean; clean, then flatter. Each pair's flags and stretches are held, and so is the verdict. A surface of one slice is held too: no pair, "none found". All three mutants are caught. |
| 3 | A butterfly report between expiries is checked only for `g`. Four mutants survive: the wing slopes not joined, joined at `1 − t`, left and right swapped, and the caller's settings ignored for the defaults. No surface has a steep wing. | **Fixed.** New case "between expiries, the butterfly test's wings are the line between the slices'". On the reference surface at the quarters, with settings of the caller's own, it checks two things. Each side's reported slope must match `(1 − t) s₁ + t s₂`, formed in the test, within 1e-15. The range scanned must be the one asked for. It also joins `skew-182d` to `wing-slope-3`, whose right wing is 3. The report must flag the right wing too steep, with the verdict "a wing is too steep", 0.01 past where the line reaches 2, and neither 0.01 before. All four mutants are caught. |
| 4 | "An infinity and a finite number join to that infinity" is untested; a mutant refusing it survives. | **Fixed.** "where the join meets an infinity or underflows…" now joins an infinite slice to a finite one, both ways, at three weights. It holds a value of +inf and a slope of ±inf. The mutant is caught. |
| 5 | An accepted surface can return a total variance of exactly 0. Two flat slices at `a = denorm_min` join, half way, to `0.5·dm + 0.5·dm`, which rounds to 0. `butterfly` then refuses with a misleading reason. ARCHITECTURE §6.2 and row 229 say a total variance is never at or below zero; the surface sweep tested `< 0`. | **Fixed in the library.** `total_variance` of a surface refuses a joined total variance that is not above zero, naming why: both slices' total variances are too near the smallest double. The header says so. The test above holds `total_variance`, `vol` and `butterfly` refused half way, and the smallest double a quarter of the way. The sweep now tests `<= 0` and includes this slice as a shape. |
| 6 | The header says every function calls `require_valid(surface)` first; `price` formed the forward and `k` first. An empty surface with a strike of 0 was refused for its strike. | **Fixed.** `price` validates the surface first, and its comment says so. "every refusal of the surface…" holds that an empty surface with a strike of 0 is refused for the surface. |
| 7 | ARCHITECTURE §2 says 25 ctest entries; `ctest -N` lists 26. | **Fixed:** 26, and row 201 now says 25 suites plus `ts_all`. |
| 8 | The README gave the slice's measured worst, 2.2e-16, as its claim, and row 246 marked it asserted. | **Fixed:** the README states the asserted 1e-12. |
| 9 | The new tests repeat earlier test code: (a) `option_type` copies `read_option_type`; (b) the repricing test's search repeats `market_expiry`; (c) the sweep's soundness checks repeat T7's; (d) `check_calendar`'s stretch loop repeats `check_scan`'s. | **(a), (b) fixed:** both read through the existing helpers, which also refuse an unknown type or expiry. **(c), (d) closed after the tollgate,** at the owner's ruling that both be shared ([tollgate.md](tollgate.md) §3). (c): `unsound_stretches` and `unsound_report` hold a report's least value, its stretches and, for a butterfly report, its finiteness; T7's sweep of slices and the surface's sweep both call them, and the surface's `stretches_sound` is gone. (d): `check_stretches` holds a scan's stretches against known ones; `check_scan` and `check_calendar` both call it. T7's known answers are now `NegativeStretch`es, each with its `lower_is_range_end` written as `false`, which is what `check_scan` asserted before; its own type is gone. T7's cases were edited in place: every assertion they made is still made, the count of assertions is unchanged, and every line they print has the same text. The lines from `tests/test_svi.cpp` moved (`tests.txt` §7). Before the ruling, (c) and (d) were left: sharing either meant editing T7's tests, which were taken to have to pass unchanged; no exit criterion asks that of them. |
| 10 | Constants written twice in the new tests: five edge slices, and the scan's defaults in the calendar known answers. | **Fixed.** The edge slices are named once (`slope_up_at_zero`, `slope_down_at_zero`, `highest_level`, `overflowing_at_ends`, `smallest_level`), and so are the two slices of the flatter pair. The known answers compare the report's range with `ScanSettings{}`, and "the defaults are the headers'" holds the literals. |
| 11 | The header claims identity at a slice's expiry; the test held only the ruled 1e-14. A mutant forming the line at weight 1 past the first slice passed it. | **Fixed.** The test also asserts that the worst difference is exactly zero, and its name says what it holds. The mutant is caught (by the join test's `0 × ∞` case as well). |
| 12 | Some figures restate numbers held elsewhere. `calendar_test`'s comment restated `ScanSettings`' defaults. ARCHITECTURE §4 wrote the scan defaults in two rows. §8 copied SVI-SCHEMA's 1.8e-8 and 2.5e-8 to 3.7e-8. | **Fixed.** The comment refers to `butterfly_test`'s bounded claim. §4's calendar row says "`butterfly_test`'s scan". §8 refers to `golden/SVI-SCHEMA.md`. §5's "0.0025 at the defaults" is gone. |
| 13 | Smaller gaps in the claims map. `tests.txt` is not in the change. Row 216's 0.0025 is neither asserted nor printed. The README's "T0–T9" and its golden line have no row. Row 211 says 1.12 ulps, where the reviewer read 1.125. | **Fixed:** rows 251 and 252 added, and row 216 rewritten. `tests.txt` is in the pack's own commit. **Row 211 kept:** the test prints "1.12 ulps", which is what the row quotes. |
| 14 | Header claims with no test, all low-risk. The scan's `runtime_error` is never reached. A one-slice calendar report was only `CHECK_NOTHROW`ed. Total variance not falling between neighbours that do not cross is not exercised. `scan_root_budget` is held by no test. | **Fixed for the second and third.** The one-slice report is held (finding 2). New case "between neighbours that do not cross, total variance does not fall with expiry": 101 `k`, the reference surface's three pairs, four steps of expiry each. **Left:** the root search's budget and its `runtime_error`. No bracket found exhausts it, as at T7 (T7's `review.md`, mutant 7); the scan is T7's, moved unchanged. |

## The mutants

The brief's eight, and the reviewer's others. "Before" is against `0bbb0ea`, "after" against
`feb3b16`. The session reran every survivor against the closed tests.

| Mutant | Where | Before | After |
|---|---|---|---|
| (a) `t` turned round: in `svi_join_weight`, in `svi_join`, or `1 − t` from `locate` | `scales.hpp`; `svi_surface.cpp` | caught | caught |
| slope joined at `1 − t`; curvature not joined | `svi_surface.cpp` | caught | caught |
| (b) `price` at the same strike: each slice at its own forward | `price` | **survived** | caught |
| (c) "the slices cross" before "a later wing is flatter" | `calendar_test` | caught | caught |
| (d) pairs after the second dropped; pairs after the first not scanned | `calendar_test` | caught | caught |
| (d) "flatter" from the last pair only; "cross" from the last pair only; "flatter" from the first pair only | `calendar_test` | **survived** | caught |
| (d) "cross" from the first pair only | `calendar_test` | caught | caught |
| (e) "flatter" as `<=`, either side | `calendar_test` | caught | caught |
| (f) the gap as earlier less later | `calendar_gap` | caught | caught |
| (g) the first or last expiry refused; one double outside either end accepted; no range check | `locate` | caught | caught |
| (h) `price` at the earlier slice's forward; at the later slice's | `price` | **survived** | caught |
| (h) `price` at the first slice's forward; at `−k` | `price` | caught | caught |
| the equality lookup only at the first slice; the line at weight 0 at a slice | `locate` | caught | caught |
| at a slice's expiry, the line to the next at weight 1 | `locate` | caught (only by `0 × ∞`) | caught |
| the NaN refusal dropped; any infinity refused | `joined` | caught | caught |
| an infinity beside a finite number refused | `joined` | **survived** | caught |
| the gap's finiteness check dropped, or applied to one slice only | `calendar_gap` | caught | caught |
| `require_valid(settings)` dropped, in either test | `svi_surface.cpp` | caught | caught |
| `require_valid(surface)` dropped in `calendar_test`; equal expiries accepted; slices unchecked; the slice named `i + 1` | `svi_surface.cpp` | caught | caught |
| `price` without `require_valid(surface)` first (the session's) | `price` | — | caught |
| a joined total variance of zero accepted (the session's) | `total_variance_at` | — | caught |
| between expiries, the butterfly test scans the defaults | `butterfly_test` | **survived** | caught |
| the calendar test scans the defaults | `calendar_test` | caught | caught |
| the joined wing slopes: the earlier's only; at `1 − t`; left and right swapped | `butterfly_test` | **survived** | caught |
| a pair's slope from the wrong formula; its earlier expiry wrong | `calendar_test` | caught | caught |
| the surface's `vol` divided by the first expiry | `vol` | caught | caught |
| the scan: zero counted as below zero; the last equal least kept | `svi_scan.hpp` | caught | caught |
| the scan: its last point the sum, not `upper` | `scan_point` | survived | survived: equivalent on every range tested, and T7's rule moved unchanged |

## Checked and found sound

- One scan and one butterfly test: every caller goes through `scan_below_zero` and
  `svi_butterfly_test`.
- No second copy in the library: the wing slopes, `vol_of_total_variance`, and the join's weight
  and line are each written once, in `scales.hpp`.
- `ScanSettings` has one `require_valid`. The old name is gone, with no alias. The refusals'
  prefix changed from "butterfly test:" to "scan:", and T7's tests, which match the reason's
  words, still pass.
- Each refusal sits at its boundary, through every entry point, and the join's handling of a
  NaN is as stated.
- Every figure the claims map quotes from the tests' output matches the reviewer's build.
- Row 4's rule is the right form. It compares per pair: the verdict "the slices cross" is
  reached where a compared spread is below zero, unless a flatter wing outranks it.
- The counts of translation units and headers are right. The README's suite table has every
  entry. The claims map rightly numbers on from 185, since T6's last row is 184, not the
  brief's 182.
- The `static_assert`s refuse an American contract at compile time. The WebAssembly binding
  includes no SVI header. `verify_svi_fit.py` names the missing `slices` row rather than raising
  a `KeyError`.
