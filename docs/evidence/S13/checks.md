# Checks — page 4.4 No free butterflies

Approved by the owner 2026-12-19 (session S13) as posed, the six questions and their options: "i
approve the qs, i'm not answering them right now". He chose to answer them on the deployed page
and so was not shown the key; the key and each option's feedback below are the S13 session's
wording and come to him with the page's draft. Attach at L7.
Per I5: every wrong option names the misconception it encodes, and feedback says why it is
wrong. The questions follow the result the owner worked: what a butterfly pays, what its price
is, Vogt's calls, where a smile can fail, the wing bound, and what the scan claims.
Marks: ◆ is the owner's own guess of 2026-12-17, kept as a wrong option; ⚑ is an answer the S13
handover said to listen for. The options are in the order he approved them, lettered a to d.
The slices: the base slice `skew-365d`, `(a, b, rho, m, sigma) = (0.016, 0.045, −0.8, 0.2,
0.18)`; `vogt`, `(−0.0410, 0.1331, 0.3060, 0.3586, 0.4153)`; `fails-near-the-money`, `(0.002,
0.3, 0, 0, 0.01)`; all at one year with the forward at `100 e^0.05` = 105.127 and prices
undiscounted. Every number is in `experiments/4_4_no_free_butterflies.json`.

## Q1

Buy one call at 104, sell two at 105, buy one at 106. What can it pay at expiry?

- a) A negative amount, because two calls are sold against two bought. ✗ ◆ — The two bought
calls are struck at 104 and 106, either side of the two sold at 105. Above 106 the four cancel
exactly; between, the 104 call is always ahead. The least it pays is 0.
- b) **Between 0 and 1: nothing outside 104 to 106, and 1 at 105.** ✓ — A tent: S_T − 104 from
104 to 105, then 106 − S_T from 105 to 106. A position that never pays less than nothing can
never cost less than nothing.
- c) 1 anywhere between 104 and 106, and nothing outside. ✗ — That is a flat payout. The
butterfly rises to 1 at 105 and falls back, so on average it pays half of that across the two
points.
- d) Anything from 0 upward, growing with the share price above 106. ✗ — That is a single call.
Above 106 the two sold calls take back exactly what the two bought calls pay.

## Q2

On the base slice that butterfly costs 0.0201, undiscounted. What is that number close to?

- a) The chance of finishing above 105. ✗ ⚑ — That is minus the call's slope in strike, a first
difference: 0.5385 on the base slice. The butterfly is a second difference.
- b) The chance of finishing between 104 and 106. ✗ — The tent's area is 1, not 2, so the price
is the density times 1. The chance of finishing between 104 and 106 is about twice it.
- c) **The probability density of the share price at 105.** ✓ — A butterfly's price over the
square of its half-width tends to the density as it narrows: 0.020120 here against a density of
0.020123. It says there is about a 2% chance of finishing within half a point of 105.
- d) The chance of finishing at exactly 105. ✗ — The chance of any one exact price is zero. A
density is a chance per unit of price.

## Q3

On Vogt's slice the call at 250 costs 0.00442 and the call at 230 costs 0.00414. What follows?

- a) Nothing is wrong: the volatility is higher at 250, so the call can cost more. ✗ ⚑ —
Whatever the volatilities, the 230 call pays at least as much as the 250 call in every outcome,
so it cannot be worth less. A smile that says otherwise implies a negative probability.
- b) An arbitrage: sell the 230 and buy the 250. ✗ ◆ — That is the trade the wrong way round. It
pays 0.00028 today to hold a position that can only lose, between 0 and 20.
- c) **An arbitrage: buy the 230 and sell the 250.** ✓ — It brings in 0.00028 today and pays
between 0 and 20 at expiry. A call's slope in strike is minus the chance of finishing above it,
so a call that rises with strike has that chance negative: −0.000014 above 240.
- d) Nothing is wrong: a difference of 0.00028 is rounding. ✗ — The prices are exact for the
formula. Vogt's slice is wrong by very little, −0.0000428 of probability in all, and still
wrong.

## Q4

A smile is smooth, its total variance curves upward everywhere, and both wings are well under 2.
Can it imply a negative density?

- a) No: a total variance that curves upward everywhere gives a positive density. ✗ ⚑ — Vogt's
slice is all of those things and has a negative density for strikes 199.85 to 369.48. The
curvature enters g as one term of three, and the slope's term is taken away from it.
- b) Yes, but only very far out in the wings. ✗ ◆ — Far out, with a wing below 2, g settles at a
positive number, 1/4 less the slope squared over 16. The slice built to fail near the forward
fails for strikes 79.11 to 103.19 and 107.10 to 139.71, beside a forward of 105.13.
- c) Yes, but only at a sharp corner. ✗ ⚑ — At a corner the curvature is largest and g is
highest: 16 on the slice that fails near the forward, which fails a little way to each side.
Shrinking sigma on the base slice from 0.18 to 0.005 leaves its least g at 0.3159.
- d) **Yes, wherever the slope's term in g outweighs the curvature's.** ✓ — On Vogt's slice at k
= 0.88 the three terms are 0.0057, 0.0774 and 0.0388, so g is −0.0329. Nothing in the picture of
the smile shows it.

## Q5

How steep may a wing be, as the slope of total variance against |k|?

- a) **It must stay below 2.** ✓ — Far out g tends to 1/4 less the slope squared over 16, which
is positive only below 2. At exactly 2 a call at an ever higher strike tends to half the forward
where it should tend to nothing.
- b) It must stay below 1, or the volatility goes negative. ✗ ◆ — The volatility is the square
root of a positive total variance at any slope. With a slope of 1 the limit of g is 0.1875,
comfortably positive.
- c) It may go up to 4. ✗ ⚑ — That is the check QuantLib makes, on b (1 + |rho|). With wings of
3 and 4 the limit of g is −0.3125 and −0.75, and a call at an ever higher strike is worth the
whole forward.
- d) There is no limit. ✗ ⚑ — A call's price cannot stay above nothing as its strike grows
without end. Lee's result puts the bound at 2.

## Q6

Both wings of a slice are below 2 and the library's scan returns noneFound. What has been shown?

- a) The slice is free of butterfly arbitrage, because its wings are below 2. ✗ ⚑ — The wings
say what happens far out and nothing about the middle. The base slice with b raised to 0.72 has
a steeper wing of 1.296 and a least g of −0.0717.
- b) The slice is free of butterfly arbitrage, because the scan checked it. ✗ — The scan looked
at 2,001 points. The base slice with b = 0.6409424 passes it with a least g of +3.1e−7, and g is
−3.1e−7 between two of its points.
- c) **No negative g was found at the scanned points; it is not a proof.** ✓ — The scan's points
are 0.0025 apart in k from −2.5 to 2.5. A negative stretch narrower than that can lie between
two of them.
- d) The density totals 1, so it is a valid distribution. ✗ — The scan does not add anything up,
and adding up is not the test: Vogt's slice and the slice that fails near the forward both total
1.
