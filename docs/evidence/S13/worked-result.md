# S13 — the result as the owner worked it

Page 4.4 No free butterflies, questions W1 to W8 of the teaching notes. The owner sent his
answers as images on 2026-12-18 and 2026-12-19, and the images in [`worked/`](worked/) are the
record, at his ruling of 2026-12-18 ("accept the images, when i paste text the latex formatting
always gets messed up"). On 2026-12-19 at 15:37 he said how they were made: "i worked
step-by-step with copilot".

Under each image is a typed transcription. It is the S13 session's, made from the image, with
display equations in `math` fences and inline mathematics in backticks; it is not the owner's
text, and where the two differ the image is right. The audit of each answer, with the four flags
he accepted (F1 to F4), is in [`summary.md`](summary.md).

## W1 — sent 2026-12-18 14:00

![W1, as sent](worked/W1-2026-12-18-1400.png)

Transcription:

**W1. Deriving the probability density from the call price**

Start with the undiscounted call price:

```math
C(K) = \int_K^\infty (S-K)\,f(S)\,dS
```

**First derivative (Leibniz's rule):**

The lower-limit term vanishes because `S-K=0` at `S=K`. Differentiating the integrand gives `-f(S)`:

```math
\frac{dC}{dK} = -(K-K)\,f(K) - \int_K^\infty f(S)\,dS
```

```math
\boxed{\frac{dC}{dK} = -P(S_T > K)}
```

**Second derivative:**

Differentiating again, the moving lower limit introduces another minus sign:

```math
\frac{d^2C}{dK^2} = -[-f(K)]
```

```math
\boxed{\frac{d^2C}{dK^2} = f(K) \ge 0}
```

**Conclusion:** The first derivative is the negative of the probability of finishing in the money. The second derivative is the probability density, which cannot be negative. Therefore, valid call prices must be convex in strike.

## W2 — sent 2026-12-18 16:25

![W2, as sent](worked/W2-2026-12-18-1625.png)

Transcription:

**W2. Butterfly payoff and probability density**

Buy calls at `K-h` and `K+h`, and sell two at `K`.

**1. Payoff in four regions**

```math
B(S_T) = \begin{cases} 0 & S_T \le K-h \\ S_T-K+h & K-h < S_T < K \\ K+h-S_T & K \le S_T < K+h \\ 0 & S_T \ge K+h \end{cases}
```

The payoff is always non-negative. A negative price would therefore create an arbitrage opportunity.

**2. Taylor expansion**

```math
C(K+h) = C(K) + hC'(K) + \frac{h^2}{2}C''(K) + \cdots
```

```math
C(K-h) = C(K) - hC'(K) + \frac{h^2}{2}C''(K) + \cdots
```

Substitute into the butterfly price:

```math
\begin{aligned} B &= C(K-h) - 2C(K) + C(K+h) \\ &= C(K) - hC'(K) + \frac{h^2}{2}C''(K) \\ &\quad - 2C(K) \\ &\quad + C(K) + hC'(K) + \frac{h^2}{2}C''(K) + \cdots \\ &= h^2C''(K) + O(h^4) \end{aligned}
```

The constant and odd-power terms cancel.

From W1:

```math
C''(K) = f(K)
```

Therefore:

```math
\boxed{\lim_{h\to 0}\frac{B}{h^2} = f(K)}
```

**3. Numerical check**

At `K=105`, `h=1`:

• Butterfly estimate: `B/h^2 = 0.020120`

• Density formula: `f(105) = 0.020123`

• Difference: `0.000003`

**Conclusion:** As the butterfly narrows, its price divided by `h^2` approaches the probability density at the central strike.

## W3 — sent 2026-12-19 15:33

![W3, as sent](worked/W3-2026-12-19-1533.png)

Transcription:

**W3. The sign of the implied probability density**

Given:

```math
p(k) = g(k)\,\frac{e^{-d_-^2/2}}{\sqrt{2\pi w(k)}}
```

The exponential is strictly positive, and the denominator is positive for `w(k) > 0`. Therefore `p(k)` **and** `g(k)` **have the same sign**.

Since `K = Fe^k`:

```math
\frac{dK}{dk} = K \quad\Rightarrow\quad dK = K\,dk
```

The probabilities in both coordinates must agree:

```math
p(k)\,dk = f(K)\,dK
```

Hence:

```math
f(K) = \frac{p(k)}{K}
```

As `K > 0`, a negative `g(k)` implies a negative `f(K)`, violating the requirement that a probability density be non-negative.

**Numerical check at** `k = -0.5`

Using `w = 0.073725`, `w' = -0.079582`, `w'' = 0.003861`:

```math
g(k) = \left(1 - \frac{kw'}{2w}\right)^2 - \frac{(w')^2}{4}\left(\frac{1}{w} + \frac{1}{4}\right) + \frac{w''}{2}
```

The three terms are:

```math
\begin{aligned} A &= 0.533101 \\ B &= 0.021872 \\ D &= 0.001931 \end{aligned}
```

Therefore:

```math
g(-0.5) = 0.533101 - 0.021872 + 0.001931 \approx 0.513159 > 0
```

**Conclusion:** The implied density is positive at `k = -0.5`, so no butterfly-arbitrage violation is indicated at this point.

## W3, addition — sent 2026-12-19 15:35

![W3, addition, as sent](worked/W3-addition-2026-12-19-1535.png)

Transcription:

**W3: Calculation of the three terms**

Given:

```math
k = -0.5, \quad w = 0.073725
```

```math
w' = -0.079582, \quad w'' = 0.003861
```

First term, A:

```math
A = \left(1 - \frac{(-0.5)(-0.079582)}{2(0.073725)}\right)^2
```

```math
= \left(1 - \frac{0.039791}{0.147450}\right)^2 \approx 0.533103
```

Second term, B:

```math
B = \frac{(-0.079582)^2}{4}\left(\frac{1}{0.073725} + \frac{1}{4}\right)
```

```math
\approx 0.001583 \times 13.8139 \approx 0.021872
```

Third term, D:

```math
D = \frac{0.003861}{2} = 0.0019305 \approx 0.001931
```

Combine:

```math
g(-0.5) = A - B + D
```

```math
g(-0.5) \approx 0.533103 - 0.021872 + 0.001931 = 0.513162 > 0
```

The small difference from the teaching notes' `0.513159` is due to rounding of the supplied inputs.

This is the additional working requested for W3, ready to screenshot.

## W4 — sent 2026-12-19 15:44

![W4, as sent](worked/W4-2026-12-19-1544.png)

Transcription:

**W4. Arbitrage from incorrectly priced calls**

On Vogt's slice, the call at strike 250 costs `0.00442`, more than the call at 230 costing `0.00414`.

**Trade:** Buy the 230 call and sell the 250 call, receiving an undiscounted net amount of:

```math
0.00442 - 0.00414 = 0.00028
```

**Payoff at expiry:**

```math
\Pi(S_T) = \begin{cases} 0, & S_T \le 230 \\ S_T - 230, & 230 < S_T < 250 \\ (S_T - 230) - (S_T - 250) = 20, & S_T \ge 250 \end{cases}
```

The payoff is always non-negative, despite receiving money for entering the trade. This is an arbitrage.

**Connection to W1:**

```math
\frac{dC}{dK} = -P(S_T > K)
```

If the call price rises as strike increases, then:

```math
\frac{dC}{dK} > 0 \quad\Longrightarrow\quad P(S_T > K) < 0
```

This implies an impossible negative probability.

**Conclusion:** A valid call-price curve must be non-increasing in strike. Vogt's slice violates this condition and therefore admits arbitrage.

## W5 — sent 2026-12-19 16:39

![W5, as sent](worked/W5-2026-12-19-1639.png)

Transcription:

**W5. Deriving the wing slope limit**

Starting with:

```math
g(k) = \left(1 - \frac{kw'}{2w}\right)^2 - \frac{(w')^2}{4}\left(\frac{1}{w} + \frac{1}{4}\right) + \frac{w''}{2}
```

**Right wing:** `k \to +\infty`

Using `w = \beta k`, `w' = \beta`, `w'' = 0`:

```math
A = \left(1 - \frac{k\beta}{2\beta k}\right)^2 = \frac{1}{4}
```

```math
B = \frac{\beta^2}{4}\left(\frac{1}{\beta k} + \frac{1}{4}\right) = \frac{\beta}{4k} + \frac{\beta^2}{16} \longrightarrow \frac{\beta^2}{16}
```

```math
D = \frac{w''}{2} = 0
```

Therefore:

```math
\lim_{k\to+\infty} g(k) = \frac{1}{4} - \frac{\beta^2}{16}
```

Setting this to zero:

```math
\frac{1}{4} - \frac{\beta^2}{16} = 0 \;\Longrightarrow\; \beta^2 = 4 \;\Longrightarrow\; \beta = 2
```

We choose the positive root because `\beta` is a non-negative wing slope.

**Left wing:** `k \to -\infty`

Using `w = \beta|k| = -\beta k`, `w' = -\beta`, `w'' = 0`:

```math
A = \left(1 - \frac{k(-\beta)}{2(-\beta k)}\right)^2 = \frac{1}{4}
```

```math
B = \frac{\beta^2}{4}\left(\frac{1}{-\beta k} + \frac{1}{4}\right) = -\frac{\beta}{4k} + \frac{\beta^2}{16} \longrightarrow \frac{\beta^2}{16}
```

```math
D = 0
```

Hence:

```math
\lim_{k\to-\infty} g(k) = \frac{1}{4} - \frac{\beta^2}{16}
```

**Conclusion:** Both wings have the same limiting formula, using their respective slope magnitudes. For `\beta > 2`, `g(k)` becomes negative far out, implying an invalid negative density. Thus the wing slope cannot exceed 2.

## W6 — sent 2026-12-19 16:56

![W6, as sent](worked/W6-2026-12-19-1656.png)

Transcription:

**W6. Why a wing slope of 2 is invalid**

For `w = 2k`:

```math
\begin{aligned} d_+ &= -\frac{k}{\sqrt{2k}} + \frac{\sqrt{2k}}{2} \\ &= \frac{-2k + 2k}{2\sqrt{2k}} = 0 \end{aligned}
```

The undiscounted call price is:

```math
C(K) = F[N(d_+) - e^k N(d_-)]
```

Since `d_+ = 0`, `d_- = -\sqrt{2k}` and `N(0) = 1/2`:

```math
\frac{C(K)}{F} = \frac{1}{2} - e^k N(-\sqrt{2k})
```

As `k \to \infty`, the second term tends to zero, giving:

```math
C(K) \to F/2
```

But `K = Fe^k \to \infty`, so a call at an endlessly high strike must become worthless, rather than retain half the forward's value.

To correct this, `w` must grow more slowly than `2k`. For a linear wing `w = \beta k` with `0 < \beta < 2`:

```math
d_+ = \frac{(\beta - 2)\sqrt{k}}{2\sqrt{\beta}} \to -\infty
```

**Conclusion:** A right-wing slope strictly below 2 ensures the far-out call tends to zero, whereas `w = 2k` gives the impossible limit `F/2`.

## W7 — sent 2026-12-19 17:04

![W7, as sent](worked/W7-2026-12-19-1704.png)

Transcription:

**W7. Why a density totalling 1 can still be invalid**

From W1:

```math
C''(K) = f(K)
```

Integrating over all positive strikes:

```math
\begin{aligned} \int_0^\infty f(K)\,dK &= \int_0^\infty C''(K)\,dK \\ &= C'(\infty) - C'(0) \end{aligned}
```

Since `C'(K) = -P(S_T > K)`, assuming `S_T > 0`:

```math
C'(\infty) = 0, \qquad C'(0) = -1
```

Therefore:

```math
\int_0^\infty f(K)\,dK = 0 - (-1) = 1
```

**However, totalling 1 is not sufficient.** Negative areas of a density could be offset by positive areas, leaving the total equal to 1.

A valid probability density must also satisfy:

```math
f(K) \ge 0 \quad \text{for every } K
```

From W3, `f(K)` has the same sign as `g(k)`, so the butterfly-arbitrage test checks:

```math
g(k) \ge 0 \quad \text{for every } k
```

**Conclusion:** A density integrating to 1 does not guarantee validity. It must also be non-negative everywhere.

## W8 — sent 2026-12-19 17:14

![W8, as sent](worked/W8-2026-12-19-1714.png)

Transcription:

**W8. Why wings below 2 and `noneFound` are insufficient**

A wing slope below 2 only constrains the density far from the forward. **Negative density can still occur elsewhere in the smile.**

Section G shows that with `b = 0.720`, the steeper wing slope is `1.296 < 2`, yet the minimum `g(k) = -0.0717`, indicating butterfly arbitrage.

The `noneFound` verdict means no negative `g(k)` was detected among the 2,001 scanned points between `k = -2.5` and `k = 2.5`. It does not guarantee that `g(k) \ge 0` everywhere.

Section H demonstrates this: at `b = 0.6409424`, the minimum scanned value is `+3.1 \times 10^{-7}`, but between sample points `g(k) = -3.1 \times 10^{-7}`.

**Conclusion:** Wings below 2 are necessary but not sufficient, and `noneFound` means no arbitrage was detected, not that its absence has been mathematically proved.
