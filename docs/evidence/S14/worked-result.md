# S14 — the result as the owner worked it

Page 4.5 Across expiries, questions W1 to W8 of the teaching notes. The owner sent W1 to W6 and
two added lines as images on 2026-12-22 and 2026-12-23, and the images in [`worked/`](worked/)
are the record, at his ruling of 2026-12-18 in S13 ("accept the images, when i paste text the
latex formatting always gets messed up"). W7 and W8 came as pasted text on 2026-12-23; that
text is kept as it arrived and is the record for those two. On 2026-12-23 at 14:57, asked, he
said how W1 to W4 were made: "copilot: yes" (worked step by step with Copilot, as S13's were).

Under each is a typed transcription. It is the S14 session's, with display equations in `math`
fences; it is not the owner's text, and where the two differ what he sent is right. The audit
of each answer, with the three flags (F1 to F3), is in [`summary.md`](summary.md).

## W1. The calendar spread

W1 as sent, 22 December 2026, 15:43.

![The owner's worked answer to W1, as sent on 22 December 2026](worked/W1.png)

Transcription:

**W1. Calendar spread: no arbitrage**

Sell the T₁ call, buy the T₂ call, with T₂ > T₁ and

```math
K_2 = K_1 e^{r (T_2 - T_1)}.
```

At T₁, put–call parity gives:

```math
C = S_1 - K_2 e^{-r (T_2 - T_1)} + P.
```

Since P ≥ 0, substituting K₂:

```math
C \ge S_1 - K_1.
```

Also C ≥ 0, so:

```math
C \ge \max(S_1 - K_1, 0)
```

**Two cases:**

- S₁ ≤ K₁: nearer call pays 0; spread value C ≥ 0.
- S₁ > K₁: nearer call pays S₁ − K₁; spread value C − (S₁ − K₁) ≥ 0.

The choice of K₂ makes its discounted value equal K₁, ensuring the same k = ln(K / F_T) at both expiries. If K₂ = K₁, the same-k comparison is lost, although the lower bound is stronger for r > 0.

**Conclusion:** The spread cannot have a negative price today:

```math
C(K_2, T_2) - C(K_1, T_1) \ge 0.
```

A negative price would pay us upfront for a position with no possible loss at T₁.

W1's addition as sent, 22 December 2026, 15:45.

![The owner's addition to W1, as sent on 22 December 2026](worked/W1-addition.png)

Transcription:

C is the further call valued at T₁; P is the put struck at K₂, expiring at T₂, valued at T₁ and not part of the trade.

## W2. The call in k and w

W2 as sent, 23 December 2026, 14:40.

![The owner's worked answer to W2, as sent on 23 December 2026](worked/W2.png)

Transcription:

**W2. Call price in terms of total variance**

Start with Black–Scholes:

```math
C = S N(d_1) - K e^{-rT} N(d_2)
```

Substitute K = S e^(rT) e^(k) and w = σ² T.

**1. Simplify the strike term**

```math
K e^{-rT} = S e^{k}
```

**2. Simplify d₁**

```math
d_1 = \frac{\ln(S/K) + (r + \sigma^2/2)\,T}{\sigma\sqrt{T}}
```

Since ln(S / K) = −rT − k:

```math
d_1 = \frac{-rT - k + rT + \sigma^2 T/2}{\sigma\sqrt{T}}
```

```math
\boxed{\,d_1 = d_+ = -\frac{k}{\sqrt{w}} + \frac{\sqrt{w}}{2}\,}
```

**3. Simplify d₂**

```math
d_2 = d_1 - \sigma\sqrt{T}
```

```math
\boxed{\,d_2 = d_- = -\frac{k}{\sqrt{w}} - \frac{\sqrt{w}}{2}\,}
```

**4. Normalised call price**

```math
\boxed{\,\frac{C}{S} = N(d_+) - e^{k} N(d_-)\,}
```

Thus the normalised price depends on expiry and volatility only through w = σ² T.

**5. Numerical check:** k = 0.25, w = 0.09

```math
\sigma = \sqrt{\frac{w}{T}}, \qquad K = 100\, e^{0.05 T + 0.25}
```

| T | Volatility | Strike |
|---|---|---|
| 0.5 | 0.4243 | 131.65 |
| 2 | 0.2121 | 141.91 |

At both expiries:

```math
d_+ = -0.6833, \qquad d_- = -0.9833
```

```math
\boxed{\,C/S \approx 0.0476\,}
```

**Conclusion:** Different expiries and volatilities produce the same normalised call price when k and total variance w are identical.

W2's corrected final line, and "W3: A", as sent, 23 December 2026, 14:45.

![The owner's corrected final line for W2 and his rulings on flags F2 and F3, as sent on 23 December 2026](worked/W2-addition.png)

Transcription:

**W2: B**

Corrected final line:

```math
\frac{C}{S} = N(-0.6833) - e^{0.25} N(-0.9833)
```

```math
= 0.2472 - 1.2840\,(0.1627)
```

```math
\boxed{\,C/S \approx 0.0383\,}
```

**W3: A**

The answer stands as sent, with the two additional steps recorded beside it.

## W3. The call rises with w

W3 as sent, 23 December 2026, 14:40.

![The owner's worked answer to W3, as sent on 23 December 2026](worked/W3.png)

Transcription:

**W3. Why call prices increase with total variance**

Given:

```math
c(k, w) = N(d_+) - e^{k} N(d_-), \qquad d_\pm = -\frac{k}{\sqrt{w}} \pm \frac{\sqrt{w}}{2}
```

**1. Density identity**

Since d₋ = d₊ − √w,

```math
\frac{n(d_+)}{n(d_-)} = e^{(d_-^2 - d_+^2)/2} = e^{-d_+\sqrt{w} + w/2} = e^{k}.
```

Therefore:

```math
\boxed{\,e^{k} n(d_-) = n(d_+)\,}
```

**2. Differentiate**

```math
\frac{\partial d_\pm}{\partial w} = \frac{k}{2 w^{3/2}} \pm \frac{1}{4\sqrt{w}}
```

```math
\frac{\partial c}{\partial w} = n(d_+)\frac{\partial d_+}{\partial w} - e^{k} n(d_-)\frac{\partial d_-}{\partial w}
```

Using the density identity:

```math
= n(d_+)\left(\frac{\partial d_+}{\partial w} - \frac{\partial d_-}{\partial w}\right)
```

```math
\boxed{\,\frac{\partial c}{\partial w} = \frac{n(d_+)}{2\sqrt{w}} \gt 0\,}
```

Since n(d₊) > 0 and w > 0, call prices strictly increase with total variance.

At k = 0, w = 0.01:

```math
\frac{\partial c}{\partial w} = \frac{n(0.05)}{0.2} \approx 1.9922.
```

**3. Calendar arbitrage conclusion**

W1 established C₂ ≥ C₁ at the same k. Since call prices strictly increase with w:

```math
\boxed{\,w(k, T_2) \ge w(k, T_1)\,}
```

**Total variance must not fall with expiry, although implied volatility may fall.**

## W4. The crossing surface at two k

W4 as sent, 23 December 2026, 14:56.

![The owner's worked answer to W4, as sent on 23 December 2026](worked/W4.png)

Transcription:

**W4. The crossing surface**

The two SVI slices are:

```math
w_1(k) = 0.020 + 0.1\,[-0.3k + \sqrt{k^2 + 0.1^2}]
```

```math
w_2(k) = 0.025 + 0.1\,[-0.3k + \sqrt{k^2 + 0.02^2}]
```

**At k = 0.05:**

```math
w_1 = 0.020 + 0.1\,[-0.015 + \sqrt{0.0125}] \approx 0.02968
```

```math
w_2 = 0.025 + 0.1\,[-0.015 + \sqrt{0.0029}] \approx 0.02889
```

```math
\boxed{\,w_2 - w_1 \approx -0.00079 \lt 0\,}
```

The calendar spread has a **negative price.** Sell the nearer call and buy the further call, receiving money upfront for a position worth at least zero at T₁.

**At k = 0.10:**

```math
w_1 = 0.020 + 0.1\,[-0.03 + \sqrt{0.02}] \approx 0.03114
```

```math
w_2 = 0.025 + 0.1\,[-0.03 + \sqrt{0.0104}] \approx 0.03220
```

```math
\boxed{\,w_2 - w_1 \approx +0.00106 \gt 0\,}
```

The spread now has a **positive price**, so there is no calendar arbitrage at this k.

**Conclusion:** The slices cross near the forward. Since calendar no-arbitrage requires w₂(k) ≥ w₁(k) at every k, the surface fails the calendar test.

*This includes the required arithmetic and the arbitrage reasoning, without unnecessary detail.*

## W5. The join

W5 as sent, 23 December 2026, 15:13.

![The owner's worked answer to W5, as sent on 23 December 2026](worked/W5.png)

Transcription:

**W5. Joining slices across expiries**

**1. Linear interpolation**

```math
w(k, T) = (1 - t)\,w_1(k) + t\,w_2(k), \qquad t = \frac{T - T_1}{T_2 - T_1}
```

At T₁, t = 0; at T₂, t = 1.

**2. Differentiate with respect to T**

```math
\frac{\partial w}{\partial T} = -\frac{w_1(k)}{T_2 - T_1} + \frac{w_2(k)}{T_2 - T_1}
```

```math
\boxed{\,\frac{\partial w}{\partial T} = \frac{w_2(k) - w_1(k)}{T_2 - T_1}\,}
```

The derivative is constant in T within each interval, but depends on k.

**3. No-arbitrage guarantee**

If w₂(k) ≥ w₁(k), then:

```math
\frac{\partial w}{\partial T} \ge 0
```

Thus total variance cannot fall between the slices.

Testing neighbouring pairs is sufficient because any two expiries can be connected through successive intervals:

```math
136 \to 182 \to 365 \to 547
```

If each interval is non-decreasing, the entire path is non-decreasing.

**4. Numerical example: 136 days, k = −0.3**

From section D:

```math
w_{91} = 0.01499, \qquad w_{182} = 0.02933
```

```math
t = \frac{136 - 91}{182 - 91} = \frac{45}{91}
```

```math
w = (1 - t)(0.01499) + t\,(0.02933)
```

```math
\boxed{\,w \approx 0.02208\,}
```

Converting to implied volatility:

```math
\sigma = \sqrt{\frac{w}{T}} = \sqrt{\frac{0.02208}{136/365}}
```

```math
\boxed{\,\sigma \approx 0.2434 = 24.34\%\,}
```

**Conclusion:** Linear interpolation in total variance preserves calendar no-arbitrage whenever neighbouring slices are correctly ordered. It does not guarantee butterfly no-arbitrage.

## W6. Falling volatility, and the flatter wing

W6 as sent, 23 December 2026, 15:45.

![The owner's worked answer to W6, as sent on 23 December 2026](worked/W6.png)

Transcription:

**W6. Falling volatility and flatter wings**

**1. Falling volatility**

At k = 0.25:

```math
\sigma_1 = 0.1490, \quad T_1 = 91/365
```

```math
\sigma_2 = 0.1460, \quad T_2 = 182/365
```

Total variance:

```math
w_1 = \sigma_1^2 T_1 \approx 0.00554
```

```math
w_2 = \sigma_2^2 T_2 \approx 0.01063
```

Thus w₂ > w₁, despite falling volatility.

The minimum permitted later volatility satisfies:

```math
\sigma_2^2 T_2 \ge \sigma_1^2 T_1
```

```math
\boxed{\,\sigma_{2,\min} = \sigma_1 \sqrt{\frac{T_1}{T_2}} = \frac{0.1490}{\sqrt{2}} \approx 0.1054\,}
```

**2. Flatter-wing surface**

With ρ = 0, m = 0.1, σ = 0.1:

```math
w_1(k) = 0.010 + 0.050\sqrt{(k - 0.1)^2 + 0.01}
```

```math
w_2(k) = 0.200 + 0.040\sqrt{(k - 0.1)^2 + 0.01}
```

Subtracting:

```math
\boxed{\,\Delta w(k) = 0.190 - 0.010\sqrt{(k - 0.1)^2 + 0.01}\,}
```

Set Δw = 0:

```math
\sqrt{(k - 0.1)^2 + 0.01} = 19
```

```math
(k - 0.1)^2 = 360.99
```

```math
\boxed{\,k = 0.1 \pm \sqrt{360.99} \approx -18.90,\ 19.10\,}
```

**3. Why flatter wings eventually cross**

As |k| → ∞:

```math
\Delta w(k) \sim -0.010\,|k| \to -\infty
```

The later slice's wings rise more slowly, so the gap eventually becomes negative.

**Conclusion:** A calendar scan over [−2.5, 2.5] can miss crossings outside its range. Comparing wing slopes detects this failure.

## W7 and W8. SSVI, and what the tests say

Sent as pasted text, kept as it arrived in [`worked/W7-W8-as-pasted.txt`](worked/W7-W8-as-pasted.txt). The mathematics was damaged in pasting; the transcription below is this session's reading of it.

Transcription:

**W7. SSVI: A surface with built-in no-arbitrage conditions**

SSVI is defined by:

```math
w(k, \theta) = \frac{\theta}{2}\left[1 + \rho\phi k + \sqrt{(\phi k + \rho)^2 + 1 - \rho^2}\right]
```

**1. Total variance at the forward**

Set k = 0:

```math
w(0, \theta) = \frac{\theta}{2}\left[1 + \sqrt{\rho^2 + 1 - \rho^2}\right]
```

```math
\boxed{\,w(0, \theta) = \theta\,}
```

**2. Slope at the forward**

Differentiate with respect to k:

```math
\frac{\partial w}{\partial k} = \frac{\theta}{2}\left[\rho\phi + \frac{\phi\,(\phi k + \rho)}{\sqrt{(\phi k + \rho)^2 + 1 - \rho^2}}\right]
```

At k = 0:

```math
\boxed{\,\frac{\partial w}{\partial k}(0, \theta) = \rho\theta\phi\,}
```

**3. Wing slopes**

As k → +∞, the square root approaches φk + ρ.

```math
\boxed{\,\text{Right slope} = \frac{\theta\phi\,(1 + \rho)}{2}\,}
```

As k → −∞, it approaches −(φk + ρ).

```math
\boxed{\,\text{Left slope} = -\frac{\theta\phi\,(1 - \rho)}{2}\,}
```

The left wing's slope magnitude is θφ(1 − ρ) / 2.

For ρ < 0, the left wing is steeper.

**4. Wing bound**

Condition 3 requires:

```math
\theta\phi\,(1 + |\rho|) \lt 4
```

Dividing by two:

```math
\boxed{\,\frac{\theta\phi\,(1 + |\rho|)}{2} \lt 2\,}
```

This is 4.4's requirement that the steepest wing slope magnitude remains below 2.

**5. The 730-day calculation**

Given:

```math
\theta = 0.07927, \quad \rho = -0.7, \quad \eta = 0.5, \quad \gamma = \tfrac12
```

```math
\phi(\theta) = \frac{\eta}{\sqrt{\theta\,(1 + \theta)}}
```

| Quantity | Result |
|---|---|
| φ(θ) | 1.7094 |
| θφ | 0.1355 |
| d(θφ)/dθ = φ / (2 (1 + θ)) | 0.7919 |
| Upper bound φ (1 + √(1 − ρ²)) / ρ² | 5.9800 |
| θφ (1 + \|ρ\|) | lost in pasting; 0.2304 in the conditions below |
| θφ² (1 + \|ρ\|) | lost in pasting; 0.3938 in the conditions below |

Conditions:

2: 0 ≤ 0.7919 ≤ 5.9800. Pass.

3: 0.2304 < 4. Pass.

4: 0.3938 ≤ 4. Pass.

**Conclusion:** SSVI restricts the surface's shape through shared parameters. When its conditions hold across the relevant domain, it excludes both calendar and butterfly arbitrage.

**W8. Understanding the surface tests**

**1. Why passing the butterfly test is insufficient**

The butterfly test checks each expiry separately. It does not check whether slices cross.

On the crossing surface:

```math
w_2(0) - w_1(0) = -0.003
```

The corresponding calendar spread costs −0.3533, creating arbitrage despite both slices passing their butterfly tests.

**2. What noneFound means**

noneFound means:

- No negative gap was detected across the 2,001 scanned points.
- Neither later wing was flatter.

It does not guarantee that the slices never cross.

For example, a crossing narrower than the scan spacing of 0.0025 could remain undetected.

**3. What section G demonstrates**

Two slices can pass the library's individual butterfly and calendar scans while their interpolated smiles fail the butterfly test.

In section G:

- Both endpoint slices passed.
- 72 of 99 intermediate smiles failed.
- The worst had g = −0.2842.

However, the earlier slice also failed outside the default scanning range.

Therefore, the experiment demonstrates a limitation of the scans, not a proven counterexample involving two globally arbitrage-free slices.

**4. What SSVI guarantees, and its cost**

SSVI builds no-arbitrage conditions into the entire surface, rather than checking independently fitted slices.

The library's linear interpolation guarantees non-decreasing total variance when neighbouring slices are ordered, but does not independently guarantee butterfly freedom between expiries.

SSVI's trade-off is reduced fitting flexibility.

For the generated market:

| Surface | Parameters | Maximum volatility error |
|---|---|---|
| SSVI, not fitted | 7 | 0.0189 |
| Four fitted SVI slices | 20 | 0.0009 |

The SSVI surface is less accurate against these quotes, but its no-arbitrage conditions apply across the whole surface.

**Conclusion:** Individual slice tests are insufficient. Calendar consistency must also be checked, and interpolation can introduce additional concerns. SSVI provides a whole-surface guarantee when its conditions are satisfied.
