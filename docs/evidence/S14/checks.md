# Checks — page 4.5 Across expiries

Approved by the owner 2026-12-23 (session S14), by dialog, as posed: the six questions and
their options ("Approved as posed"). As for 4.4 he answers them on the deployed page and was
not asked to answer them here; the key was folded in the notes and he was not asked to open it.
The key and each option's feedback below are the S14 session's wording and come to him with the
page's draft. Attach at L7.
Per I5: every wrong option names the misconception it encodes, and feedback says why it is
wrong. The questions follow the result the owner worked: what must not fall, a calendar spread
priced below nothing, slices that each pass, what the scan claims, what the join guarantees,
and what SSVI is.
Marks: ⚑ is an answer the S14 handover said to listen for. No predictions were asked in S14, so
no option is the owner's own guess. The options are in the order he approved them, lettered a
to d.
The surfaces: the reference surface (`reference` in `golden/svi-known-answers.json`), four
slices at 91, 182, 365 and 730 days; the crossing surface (`crosses near the money`),
`(a, b, rho, m, sigma) = (0.02, 0.1, −0.3, 0, 0.1)` at half a year and `(0.025, 0.1, −0.3, 0,
0.02)` at a year; the flatter-wing surface (`a later wing flatter, nothing on the range`),
`(0.01, 0.05, 0, 0.1, 0.1)` at half a year and `(0.2, 0.04, 0, 0.1, 0.1)` at a year; and
section G's pair, `(0.05, 0.5, −0.8, −1.8, 0.02)` at half a year and `(0.02, 0.8, −0.3, 0, 0.7)`
at a year. The share is at 100, the rate 5%, no dividend; prices are today's. Every number is
in `experiments/4_5_across_expiries.json`.


## Q1

Across expiries, what must not fall as the expiry lengthens?

- a) The implied volatility at the same strike. ✗ ⚑ — Wrong twice. On the reference surface at k = −0.3 the volatility falls from 0.2452 at 91 days to 0.2315 at two years and nothing is wrong. And the two options of a calendar spread have different strikes, 102.52 and 105.13: each is the same distance from its own forward.
- b) The implied volatility at the same k. ✗ ⚑ — The right place, the wrong quantity. On the reference surface the volatility falls with expiry at 5,250 of 6,003 points while total variance rises at every one. Total variance is the volatility squared times the expiry, and the expiry grows.
- c) Total variance at the same strike. ✗ — The right quantity, the wrong place. The further strike of a calendar spread is the nearer one grown at the interest rate, so the two are at the same k, not the same strike.
- d) **Total variance at the same k.** ✓ — An option's price over the share price depends on its expiry only through total variance, and rises with it. A calendar spread at one k cannot cost less than nothing, so total variance there cannot fall.

## Q2

A share is at 100, the rate is 5% and there is no dividend. A call expiring in six months struck at 102.53 costs 6.90. A call expiring in a year struck at 105.13 costs 6.55. What follows?

- a) Nothing is wrong: the further call has the higher strike, so it may cost less. ✗ — The further strike is the nearer one grown at the rate for six months. In six months the further call is worth at least what the nearer one pays, at any share price, so it cannot cost less today.
- b) Nothing is wrong: the one-year volatility is lower, 0.164 against 0.245, and volatility may fall with expiry. ✗ ⚑ — Volatility may fall. Total variance may not, and here it does: 0.245² × 0.5 = 0.030 at six months and 0.164² × 1 = 0.027 at a year.
- c) **An arbitrage: sell the nearer and buy the further, and be paid 0.35 today for a position worth nothing or more in six months.** ✓ — At the nearer expiry the further call is worth at least the share less its discounted strike, which is the share less 102.53, and at least nothing. That is what the nearer call pays.
- d) An arbitrage, but only if volatility stays where it is until the nearer expiry. ✗ — The bound uses put–call parity and nothing else. The experiment values the further call at the nearer expiry at volatilities from 0.001 to 3, and it is never worth less than the nearer call pays.

## Q3

Every slice of a surface passes the butterfly test. Is the surface free of arbitrage?

- a) Yes: every expiry's density is positive, and that is the test. ✗ ⚑ — That is the test within one expiry. On the crossing surface, both slices pass it, with a least g of 0.2672 and 0.2739, and a calendar spread at the forward costs −0.3533.
- b) Yes, provided every wing's slope is below 2. ✗ — The wing bound belongs to the butterfly test of one slice. It says nothing about two slices. The two slices that cross have the same wings, 0.13 and 0.07.
- c) **No: two slices can cross, and where the later is lower a calendar spread costs less than nothing.** ✓ — On the crossing surface, the later slice is lower for k within 0.0681 of the forward. Total variance there falls from 0.030 to 0.027.
- d) No: only an SSVI surface is free of arbitrage. ✗ — The reference surface and the market's fitted slices are not SSVI, and the scans find nothing on either. SSVI is one way to get the guarantee, not the only surface that has no arbitrage.

## Q4

The calendar scan finds no point from k = −2.5 to 2.5 where the later slice is lower. Do the two slices cross?

- a) No: the scan covered the range. ✗ ⚑ — It covered the range and nothing outside it. On the flatter-wing surface the least gap on the range is 0.1640, and the slices meet at k = −18.90 and k = 19.10.
- b) **They may: a later wing that is flatter crosses somewhere outside the range, and a narrow crossing can sit between two scanned points.** ✓ — Far out a slice is a straight line, so a later wing with the smaller slope ends below the earlier one however far above it starts. The library compares the wings for this reason and reports that verdict first.
- c) No, provided both slices pass the butterfly test. ✗ — That is a different test, of each slice on its own. Both slices of the flatter-wing surface pass it.
- d) Yes: any two slices cross if you go far enough out. ✗ — Only where a later wing is flatter. On the reference surface every later wing is steeper, so the gap grows without limit on both sides.

## Q5

Two slices do not cross anywhere. The library joins them by a straight line in total variance at each k. What is guaranteed at the expiries between them?

- a) **Total variance at each k does not fall as the expiry lengthens.** ✓ — Along the line total variance moves at one rate, the gap over the time between the slices. If the gap is nowhere negative, nothing falls.
- b) That, and every smile between passes the butterfly test, because both slices do. ✗ ⚑ — Nothing is claimed about the butterfly test between expiries. In section G's pair each slice passes the scan, the two do not cross on it, and 72 of 99 smiles between them fail it.
- c) That, and every smile between is an SVI slice. ✗ — A weighted sum of two SVI slices is not an SVI slice. It has no five numbers. It has a total variance, a slope and a curvature at each k, which is what the butterfly test needs.
- d) The volatility at each k does not fall as the expiry lengthens. ✗ — Volatility may fall while total variance rises. On the reference surface it does at most points.

## Q6

What is SSVI?

- a) SVI fitted to all the expiries at once. ✗ ⚑ — Each expiry of an SSVI surface is an SVI slice, but its five numbers are not free: one number, θ, fixes all five once ρ and φ are chosen. Most sets of SVI slices are not an SSVI surface.
- b) **A family of whole surfaces: one number θ for each expiry, with ρ and φ shared by all, and conditions on them that rule out both arbitrages.** ✓ — θ is total variance at the forward. Four conditions on θ, ρ and φ give a surface with no calendar spread and no butterfly below nothing, at every expiry and not only at the ones quoted.
- c) A way of interpolating between slices that were fitted separately. ✗ — It replaces the separate slices. Between two expiries it needs only a θ between theirs, and the slice at that θ is its own.
- d) A stricter test applied to a fitted surface. ✗ — It is a formula for a surface. Its conditions are on its own numbers, and a surface that is not SSVI cannot be put through them.
