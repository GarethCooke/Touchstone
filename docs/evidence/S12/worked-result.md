# S12 — the result as the owner worked it

Page 4.2 SVI, questions W1 to W7 of the teaching notes and the optional summary of section H.
The owner's two messages of 2026-12-14 follow, word for word: the first at 12:20, and at 12:23
his additions to W1, W4 and W6, sent after the audit of the first asked for the two lines as
equations, W4's algebra and W6's reasons. Each question's title is set in bold on a line of
its own; nothing else is changed. The audit, with the six flags he accepted, is in
[`summary.md`](summary.md).

## First message, 2026-12-14 12:20

**W1. The two lines**

Far from `m`, `\sqrt{(k-m)^2+\sigma^2}\approx |k-m|`, so the smile approaches two straight lines. The left-wing slope is `-b(1-\rho)` and the right-wing slope is `b(1+\rho)`. For the base slice these are `-0.081` and `0.009`, so the left wing is much steeper because `\rho=-0.8`. Since volatility is the square root of total variance, it keeps rising on the wings but only like `\sqrt{|k|}`.

**W2. Above the line**

The gap above the asymptotic line is

```math
\sqrt{x^2+\sigma^2}-|x|
=\frac{\sigma^2}{\sqrt{x^2+\sigma^2}+|x|},
```

which is always positive. Therefore the smile always sits above its wing lines. Far from `m`, the gap is approximately

```math
\frac{b\sigma^2}{2|x|},
```

so it shrinks like `1/|x|`.

**W3. The slope**

Differentiating gives

```math
\frac{dw}{dk}=b\left(\rho+\frac{x}{\sqrt{x^2+\sigma^2}}\right).
```

As `x` runs from `-\infty` to `+\infty`, the slope runs from `-b(1-\rho)` to `b(1+\rho)`. Because `x/\sqrt{x^2+\sigma^2}` increases smoothly from `-1` to `+1`, the slope increases continuously and crosses zero exactly once when `|\rho|<1`.

**W4. The lowest point**

Setting the slope to zero gives

```math
k_{\min}
=
m-\frac{\rho\sigma}{\sqrt{1-\rho^2}},
```

and

```math
w_{\min}
=
a+b\sigma\sqrt{1-\rho^2}.
```

For the base slice this gives `k=0.44` and `w=0.02086`. The minimum lies to the right of `m` because `\rho` is negative.

**W5. At `k=m`**

At `k=m`,

```math
w=a+b\sigma,\qquad
\frac{dw}{dk}=b\rho,\qquad
\frac{d^2w}{dk^2}=\frac{b}{\sigma}.
```

For the base slice these are `0.0241`, `-0.036`, and `0.25`. The parameter `\sigma` controls how rounded the centre is: larger `\sigma` means lower curvature. It is not a volatility parameter, but a width measured in log-moneyness.

**W6. Parameter by parameter**

`a` shifts total variance vertically by the same amount everywhere. `m` translates the whole smile left or right. `b` scales the shape, steepening both wings and raising the floor. `\rho` controls asymmetry; changing its sign reflects the smile about `k=m` rather than shifting it. `\sigma` controls the width and roundness of the centre, moving the minimum and changing curvature, while leaving the wing slopes unchanged.

**W7. The overlap**

Strikes below the forward mainly see the left-wing slope `b(1-\rho)`, the line's level, and the rounding size `b\sigma^2`. They do not separately identify all five parameters. In particular, `b` and `\rho` can trade off against one another while producing almost identical volatilities below the forward. The missing information is the right wing, whose slope `b(1+\rho)` separates them.

**Optional Section H summary**

SVI is not purely empirical: the long-expiry Heston implied-variance smile converges to an SVI-form curve. That explains why the shape appears naturally in stochastic-volatility models, but it does not determine the five SVI parameters of a one-year market smile.

## Additions to W1, W4 and W6, 2026-12-14 12:23

**W1. The two lines**

Let `x=k-m`. Far from `m`,

```math
\sqrt{x^2+\sigma^2}\approx |x|.
```

For `k>m` (`x>0`):

```math
w(k)\approx a+b(\rho+1)(k-m).
```

This is the right-wing line, with slope `b(1+\rho)`.
For `k` (`x<0`):

```math
w(k)\approx a-b(1-\rho)(k-m).
```

This is the left-wing line, with slope `-b(1-\rho)`.
For the base slice,

```math
-b(1-\rho)=-0.081,
\qquad
b(1+\rho)=0.009.
```

The left wing is steeper because `\rho=-0.8` makes `1-\rho=1.8` while `1+\rho=0.2`. Since volatility is

```math
\sqrt{w/T},
```

a straight line in total variance becomes a square-root curve in volatility, so volatility keeps rising but more slowly as `|k|` grows.

**W4. The lowest point**

Starting from

```math
w=a+b(\rho x+h),
\qquad
h=\sqrt{x^2+\sigma^2},
```

the slope is

```math
\frac{dw}{dk}
=
b\left(\rho+\frac{x}{h}\right).
```

Set the slope to zero:

```math
\rho+\frac{x}{h}=0
```

so

```math
\frac{x}{h}=-\rho.
```

Squaring:

```math
x^2=\rho^2 h^2
=\rho^2(x^2+\sigma^2).
```

Therefore

```math
x^2(1-\rho^2)=\rho^2\sigma^2
```

and

```math
x=\pm\frac{\rho\sigma}{\sqrt{1-\rho^2}}.
```

After squaring we have lost the sign information, so we go back to

```math
\frac{x}{h}=-\rho.
```

Since `h>0`, `x` must have the opposite sign to `\rho`. Therefore

```math
x=-\frac{\rho\sigma}{\sqrt{1-\rho^2}}.
```

Hence

```math
k_{\min}
=
m-\frac{\rho\sigma}{\sqrt{1-\rho^2}}.
```

To get the height, substitute this `x`. From

```math
\frac{x}{h}=-\rho,
```

we have

```math
h=\frac{x}{-\rho}
=
\frac{\sigma}{\sqrt{1-\rho^2}}.
```

Then

```math
w_{\min}
=
a+b(\rho x+h)
```

```math
=
a+b\left(
-\frac{\rho^2\sigma}{\sqrt{1-\rho^2}}
+\frac{\sigma}{\sqrt{1-\rho^2}}
\right)
```

```math
=
a+b\sigma
\frac{1-\rho^2}{\sqrt{1-\rho^2}}
```

```math
=
a+b\sigma\sqrt{1-\rho^2}.
```

For the base slice,

```math
k_{\min}=0.44,
\qquad
w_{\min}=0.02086.
```

Because `\rho=-0.8`, the displacement `-\rho\sigma/\sqrt{1-\rho^2}` is positive, so the minimum lies to the right of `m`.

**W6. Parameter by parameter**

`a`. Appears only as an additive constant:

```math
w=a+b(\rho x+h).
```

It adds the same amount of total variance at every strike. Wing slopes, curvature and the minimum's location do not move. It does not add the same volatility everywhere because volatility is `\sqrt{w/T}`, and equal changes in variance become unequal changes after the square root.
`b`. Multiplies the whole shape above `a`. Increasing `b` steepens both wings, raises the minimum, raises the level at `k=m`, and increases curvature. The minimum's location does not move because `b` cancels from the slope equation.
`\rho`. Appears only in the term `\rho(k-m)`. It changes the balance between the two wings, moves the minimum, and changes the slope at `k=m`. The sign flip `(x,\rho)\to(-x,-\rho)` leaves the formula unchanged, so changing the sign of `\rho` reflects the smile about `k=m`. It does not translate the smile.
`m`. Appears only inside `k-m`. Changing `m` shifts the entire smile left or right without altering slopes, curvature, floor height, or shape. It is a pure horizontal translation.
`\sigma`. Appears only inside

```math
\sqrt{(k-m)^2+\sigma^2}.
```

Increasing `\sigma` broadens the rounded centre, raises the floor, moves the minimum farther from `m`, and reduces curvature at `k=m`. The wing slopes do not move because far from `m`,

```math
\sqrt{(k-m)^2+\sigma^2}\approx |k-m|,
```

so `\sigma` disappears from the wing formulas.
