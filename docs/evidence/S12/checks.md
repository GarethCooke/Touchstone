# Checks — page 4.2 SVI

Approved by the owner 2026-12-14 (session S12), as proposed. Attach at L7.
Per I5: every wrong option names the misconception it encodes, and feedback says why it is
wrong. The questions follow the result the owner worked: the wings, the lowest point, `sigma`,
the sign of `rho`, `a`, and what strikes below the forward fix.
Marks: ◆ is the owner's own prediction of 2026-12-12, kept as a wrong option; ⚑ is an answer
the S12 handover said to listen for; ◇ is what the handover itself expected, which the
experiment did not bear out.
The base slice throughout: `(a, b, rho, m, sigma) = (0.016, 0.045, −0.8, 0.2, 0.18)` at one
year, `w(k) = a + b (rho (k − m) + √((k − m)² + sigma²))`, `k = ln(K / F)`. Every number is in
`experiments/4_2_svi.json`.

## Q1

Far from the forward on either side, what does an SVI slice's total variance do as |k| grows?

- **It becomes a straight line on each side, with slope −b (1 − rho) on the left and b (1 + rho) on the right.** ✓ — On the base slice the slopes are −0.081 and 0.009. Along a straight line in total variance the volatility grows like the square root of |k|.
- It keeps curving upward, at a rate all five numbers set. ✗ ◆ — The bending dies away: the curvature is 0.00082 at `k` = −1 against 0.25 at `k = m`. Only `b` and `rho` are in the slopes.
- It flattens out. ✗ ⚑ — That describes the volatility's slope. Total variance keeps its slope for ever, and the volatility, its square root, rises ever more slowly.
- It becomes a straight line whose slope `sigma` sets. ✗ ⚑ — `sigma` is only inside the square root, which is |k − m| far out. Doubling `sigma` leaves both slopes at −0.081 and 0.009.

## Q2

Where is the base slice's smile lowest, and how low is it there?

- **At k = m − rho sigma / √(1 − rho²) = 0.44, where total variance is a + b sigma √(1 − rho²) = 0.02086.** ✓ — That is to the right of `m` because `rho` is negative. The volatility there is 0.14443.
- At k = m = 0.2. ✗ ◆ ⚑ — At `k = m` the slope is `b rho` = −0.036, so the smile is still falling. The lowest point is at `m` only when `rho` = 0.
- At the forward, k = 0. ✗ — The forward is not in the formula. At `k` = 0 the volatility is 0.18790 and falling.
- At k = 0.44, where total variance is a = 0.016. ✗ ⚑ — `a` is the height at which the two lines meet, at `(m, a)`. The smile stays above its lines, and its lowest total variance is 0.02086.

## Q3

Double `sigma` from 0.18 to 0.36 and hold the other four. What changes?

- **The lowest total variance rises, the lowest point moves right and the volatility at the forward rises. The wings' slopes stay.** ✓ — 0.02086 to 0.02572, `k` = 0.44 to 0.68, and 0.18790 to 0.20428. The slopes are −0.081 and 0.009 before and after.
- The wings' slopes. ✗ ◆ — They are what does not change: `sigma` cannot reach the wings.
- Only the curvature at k = m. ✗ ⚑ — The curvature `b / sigma` does halve, from 0.25 to 0.125, but the floor and the lowest point move too.
- Every volatility, by the same amount, because `sigma` is a volatility. ✗ — `sigma` is a width in `k`. The volatility rises by 0.0053 at `k` = −0.5, 0.0164 at the forward and 0.0174 at `k` = 0.5.

## Q4

Change `rho` from −0.8 to +0.8 and hold the other four. What is the new smile?

- **The mirror image of the old one about k = m, with the same lowest total variance.** ✓ — The wing slopes exchange, to −0.009 and 0.081, and the lowest point goes from `k` = 0.44 to −0.04. The lowest total variance is 0.02086 both times.
- The old smile moved along k, with its shape kept. ✗ ◆ — That is what `m` does. Here the steep wing changes sides.
- The mirror image of the old one about the forward. ✗ ⚑ — The mirror is at `k = m`: `w(m + x; rho) = w(m − x; −rho)`. The new lowest point is at −0.04, not −0.44.
- The mirror image, with a higher floor. ✗ — The floor has `rho` squared in it, so the sign does not move it. The size does: `rho` = −0.4 gives 0.02342.

## Q5

Add 0.01 to `a` and hold the other four. What happens to the smile?

- **Total variance rises by 0.01 at every strike, and the volatility rises by more where the smile is low.** ✓ — The volatility rises by 0.0178 at `k` = −0.5, 0.0250 at the forward and 0.0312 at `k` = 0.5.
- The volatility rises by the same amount at every strike. ✗ — The volatility is the square root of total variance over the expiry, and a square root turns equal steps into unequal ones.
- The wings steepen. ✗ — Only `b` and `rho` are in the slopes, which stay at −0.081 and 0.009.
- The lowest point moves along k. ✗ — It stays at `k` = 0.44. Only its height changes, from 0.02086 to 0.03086.

## Q6

A market quotes the one-year smile only at the twelve strikes below the forward, 50 to 105, where the smile is still falling. What do those quotes fix?

- **Three things: the left line's slope b (1 − rho), its height at the forward, and the size of the rounding, b sigma². They do not separate rho from b.** ✓ — Two slices with `rho` at −0.85 and −0.75, and `b` about 3% the other way, are within 0.97 basis points of the base slice at all twelve strikes and about 14 basis points from it at the strike of 160.
- Everything except `sigma`. ✗ ◆ — `sigma` moves by about 1% along the combination those strikes feel least. `rho` moves by 6% and `b` by 3%.
- All five, since twelve quotes are more than five unknowns. ✗ — Counting is not enough. The five sensitivities are nearly dependent there: the largest scaled singular value is 90,191 times the smallest.
- `b`, from the steep left wing, while `rho`, `m` and `sigma` trade against one another. ✗ ◇ — The left wing fixes `b (1 − rho)`, not `b`: the two other slices have left slopes of −0.08093 and −0.08094 against −0.081.
