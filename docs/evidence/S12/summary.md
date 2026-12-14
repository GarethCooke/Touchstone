# S12 — Teaching session · page 4.2 SVI · evidence pack

### 2026-12-12 → 2026-12-14 · claude-fable-5-2 · S12 taught in two sittings; experiment run in the cloud and on the owner's workstation, the two JSON files the same bytes; the owner's result worked, audited and recorded; six check questions approved. No page drafted here.

Work order (P3): teach 4.2 per constitution §7, numbers before theory, as S1 to S11 were
taught; I2 as amended by A19 has the page drafted afterwards by a Fable drafting session,
from the result the owner worked here and its committed experiment. Inputs: index §4.2 ("The
five parameters and what each does to the smile"; demo D12), the S12 handover in the owner's
Project (`touchstone/S12-handover.md`), T7's entry rulings (the coordinate `k = ln(K / F)`,
raw SVI with the papers' names and order, what a valid slice is, the generated market), the
reference files `golden/svi_slice.json`, `golden/heston_quotes_quantlib_2026-12-10.json` and
`golden/svi_fit.json`, page 3.4 (total variance, marks compared at the same distance from the
forward), the owner's predictions. Outputs: `experiments/4_2_svi.py` and its JSON; this pack;
the teaching notes; the owner's worked result; six check questions for 4.2.

**Two sittings.** The first, on 2026-12-12 (`touchstone` `main` at `11ae702`), took the setup
rulings and the predictions, read the sources, wrote the experiment, ran it in the cloud (122
checks) and published teaching notes v1. It wrote nothing to the owner's folder. The second,
on 2026-12-14 (`main` at `cf4ea1d`, after T9 and release 1.2.0), was opened from the same
handover in a new chat and could not reach the first's files. It rebuilt the script, the
notes' generator and its template from the first chat's transcript, and held the rebuild two
ways before using it: the script passed 122 of 122 on `cf4ea1d`, and the notes regenerated
from its JSON matched the published notes v1 character for character. Everything after that
is the second sitting's: ruling 6, the workstation run, the notes from v2 on, the sources
read again, the worked result and its audit, the check questions, this pack.

**Setup rulings (owner, by dialog, the recommendation on each).** On 2026-12-12, before the
predictions: (1) the result he works is the full shape from the formula: both wings' slopes,
the lowest point and its height, the level, slope and curvature at `k = m`, then parameter
by parameter what moves; (2) the base slice is the reference file's `skew-365d`,
`(a, b, rho, m, sigma) = (0.016, 0.045, −0.8, 0.2, 0.18)` at one year; (3) the five numbers'
overlap is shown as one measured claim with nothing fitted, and T8's finding on 20,000
random slices is left to 4.3; (4) the generated market is met once, at 365 days; (5) derive
in total variance, show volatility beside it. On 2026-12-14: (6) the claim the first sitting
added beyond the handover's six, C7, is kept, with the limit's own slice set against the
quotes at 365 days only; its comparison at 91, 182 and 730 days was removed.

**Predictions (owner, 2026-12-12 20:54, before any code), verbatim.**

```
p1 - curve upwards, set by all m, vol increases
p2 - at k= m, same as base vol at this point
p3 - wing slopes
p4 - smile shifts, maintaining shape, lowest point height does not change
p5 - sigma, no idea
```

The questions as posed are in the notes. Scored against the experiment: P1 part right (total
variance becomes a straight line each side, slopes −0.081 and 0.009 from `b` and `rho` alone;
the curvature is positive everywhere but dies away, 0.00082 at `k` = −1 against 0.25 at
`k = m`; volatility does keep rising); P2 wrong (lowest at `k` = 0.44, not at `m` = 0.2, where
the slope is still −0.036); P3 wrong, the reverse (the slopes are what doubling `sigma`
leaves alone, and the other three in the list move); P4 half right (the height is unchanged
at 0.02086, but the smile is the mirror image about `k = m`, not a shift); P5 part right
(`sigma` moves by about 1% along the combination those strikes feel least; it is mostly
`rho` against `b`). "set by all m" was read as "by all of them" and he did not say otherwise.
Each of the five supplies a wrong option in the check questions.

## Exit criteria (ROADMAP, Track S continued)

- [x] The owner's worked result in the session's evidence —
      [`worked-result.md`](worked-result.md), his two messages of 2026-12-14 word for word;
      audited below.
- [x] Experiment script and JSON in `touchstone/experiments/` — `4_2_svi.py` and
      `4_2_svi.json` (no seed: nothing in it is random; 121 checks; QuantLib 1.43) on the
      owner's disk, committed by the owner with this pack.
- No tollgate: the session is the review.

**Done**

- Experiment `experiments/4_2_svi.py`, claims C1 to C7 and D12's fixtures. 121 of 121
  checks (the base slice 1, C1 7, C2 24, C3 37, C4 13, C5 18, C6 10, C7 11); `--quick`, for
  the learn site's build, runs the 92 that are arithmetic without QuantLib or `golden/` and
  writes nothing. **C1 the formula is QuantLib's** — the script's `total_variance`
  reproduces all 507 volatilities of `golden/svi_slice.json` and a live `SviSmileSection`
  at the same points, largest difference 0 against the file's 1e-12; the five numbers go to
  QuantLib by name through the generator's own function, because QuantLib's order is
  `a, b, sigma, rho, m`. **C2 the closed forms** — on the base slice: wing slopes
  `−b (1 − rho)` = −0.081 and `b (1 + rho)` = 0.009 against a difference quotient at
  `k = m ∓ 1000` (7.4e-10); the lowest point `k = m − rho sigma / √(1 − rho²)` = 0.44 against
  a golden-section search (7.8e-9), where `w = a + b sigma √(1 − rho²)` = 0.02086; at
  `k = m` the level `a + b sigma` = 0.0241, the slope `b rho` = −0.036 (central difference,
  3.7e-14) and the curvature `b / sigma` = 0.25 (second difference, 5.7e-9); the same on
  each of the file's eleven slices, 5.1e-8 at worst (`flat`, with `b` = 0, has no single
  lowest point). The smile sits above each wing's line by a gap that shrinks like one over
  the distance from `m`: gap times distance tends to `b sigma² / 2` = 0.000729. Volatility
  0.18790 at the forward (`w` 0.03531), 0.15524 at `k = m`, 0.14443 at the lowest point.
  **C3 one parameter at a time** — six changes, each with what moves and what does not
  asserted on the closed forms: `a` + 0.01 lifts total variance by 0.01 everywhere and the
  volatility by 0.0178, 0.0250 and 0.0312 at `k` = −0.5, 0, 0.5; `b` doubled doubles both
  slopes and lifts the floor to 0.02572, the lowest point staying at 0.44; `rho` to +0.8
  exchanges the slopes and moves the lowest point to −0.04 with the floor unchanged, and
  `w(m + x; rho) = w(m − x; −rho)` holds at every `x` tried; `rho` to −0.4 (added to the
  handover's five so that the size of `rho` is seen apart from its sign) lifts the floor to
  0.02342; `m` + 0.1 slides everything by 0.1; `sigma` doubled leaves both slopes, lifts the
  floor to 0.02572, moves the lowest point to 0.68 and halves the curvature to 0.125.
  **C4 the limits** — as `sigma` goes from 0.18 to 1.8e-5 the largest gap from the two lines
  is `b sigma` at `k = m`, 0.0081 down to 8.1e-7: a V with its corner at `(m, a)`; as `b`
  goes from 0.045 to 4.5e-6 the largest distance from `a` goes 0.0978 to 9.78e-6, in
  proportion; as `rho` goes from −0.9 to −0.9999 the right wing's slope goes 0.0045 to
  4.5e-6 and the lowest point runs from `k` = 0.57 to 12.93. **C5 the five numbers
  overlap** — on the generated market's one-year ladder (strikes 50 to 160 by 5, forward
  105.13, twelve below it and eleven above), two other slices made by moving the base slice
  along the combination of parameters the twelve lower volatilities feel least until `rho`
  has moved 0.05, to −0.85 and −0.75: within 0.97 basis points of the base slice at every
  strike below the forward, 13.58 and 13.97 basis points from it above (at the strike of
  160). Their left-wing slopes are −0.08093 and −0.08094 against −0.081: what those strikes
  fix is `b (1 − rho)`, not `b` and `rho`. With each column of sensitivities scaled to
  length 1, the largest singular value is 90,191 times the smallest on the twelve strikes
  below, 358 times on the eleven above and 120 times on all 23. Nothing is fitted.
  **C6 on the generated market** — QuantLib's fitted slice at 365 days, read from
  `golden/svi_fit.json`, `(0.0165, 0.0433, −0.8116, 0.2171, 0.1797)`: 0.00038 of volatility
  from a quote at worst (the strike of 50), 0.00017 root-mean-square, both the fit file's
  own figures; the quotes pass its `k = m` at a strike of 130.6 and stop at 160, short of
  its lowest point at 167.7. The base slice is that fit in round numbers and is 0.0031 from
  the quotes at worst. **C7 where the shape comes from** — Gatheral and Jacquier's
  long-expiry limit of the Heston smile, computed from their formula for the market's Heston
  parameters (`kappa − rho sigma` = 2.28, above zero as the result needs): 0.04668 of
  variance at the forward; QuantLib's Heston implied variance at 2, 10, 20 and 50 years is
  0.01137, 0.00297, 0.00154 and 0.00063 from it at worst, the gap at the forward times the
  expiry settling near −0.02; the limit written as a raw slice in total variance is the
  same curve to 1e-17. At 365 days that slice, `(0.0119, 0.0934, −0.7, 0.175, 0.1785)`, is
  0.09522 of volatility from the quotes at worst and 0.04744 root-mean-square: the limit
  gives the form and not the five numbers. **D12 fixtures** — the base slice and each of
  the six changes on one grid of 41 `k` from −1 to 1.
- The runs. In the cloud and on the owner's workstation (the Linux VM, `uv run --frozen`
  with the environment under `~/tmp`, built in 11 s; Python 3.12.16, numpy 2.5.2, QuantLib
  1.43; 1.4 s), both on `main` at `cf4ea1d`. The two JSON files are the same bytes, SHA-256
  `c0d67713d9d9afc08ba884505b79dba89e4858c181d720dec3e81226f7436b94`, and two runs on each
  machine give the same bytes again. The workstation's is the committed one. Between
  `11ae702` and `cf4ea1d` none of the experiment's inputs changed (the three reference
  files, their generators, `pyproject.toml`, `uv.lock`).
- What ruling 6 changed. Against the first sitting's 122-check result: of 2,254 values
  2,137 are in both and one of those moved (the largest difference of the limit's raw
  slice from its curve, now measured at the one expiry); the four-expiry tables left and
  the one-year comparison came; four checks went and three came. No number the notes quote
  from sections A to G moved.
- Teaching notes, a private artifact, "S12 SVI teaching notes": v1 2026-12-12 (the summary,
  the setup rulings, the predictions as posed and answered, what ran, sections A to H with
  five figures, the reasoning in seven rungs after the numbers, the sources, the decisions,
  what was found, and seven questions W1 to W7); v2 2026-12-14 (section H at one expiry, the
  workstation run, six check questions, the sources read again); v2.1 (a table defining the
  five numbers, added when the owner asked where they are defined); v3 (his result typeset
  from the LaTeX he sent, and its audit); v4 at close is
  [`teaching-notes.html`](teaching-notes.html) beside this file.
- The owner's worked result, 2026-12-14. W1 to W7 and a summary of section H at 12:20; the
  audit of that message found every formula and all seven quoted numbers right and three
  answers short of their questions (W1 gave the slopes and not the lines; W4 stated both
  formulas without the algebra; W6 said what each parameter does and not why). His
  additions to W1, W4 and W6 came at 12:23 and closed all three: both lines as equations
  through `(m, a)`; the root's sign chosen from `x / h = −rho` after squaring; each
  parameter with its reason from the formula. Audited again, every formula by hand and
  every number against the JSON: nothing wrong. Six flags, each with A (his text stands as
  sent, the correction recorded here) recommended; "flags accepted" 2026-12-14 12:28:
  - F1, W2: the first display is `h − |x|`, the gap inside the bracket; the gap in total
    variance is `b` times it, as his second display has it.
  - F2, W2 and W3: "always above its wing lines" and "crosses zero exactly once" need `b`
    above zero; with `b` = 0 the smile is flat and is its own line.
  - F3, section H: "the shape appears naturally in stochastic-volatility models" reads "in
    the Heston model"; the limit is proved for that model.
  - F4, W4: `h = x / (−rho)` needs `rho` not zero; at `rho` = 0 the slope is zero at `x` = 0,
    where `h = sigma`, and both formulas still hold.
  - F5, W6 on `rho`: "moves the minimum" is true of where it is; its height depends on the
    size of `rho` and not its sign (0.02086 at −0.8 and +0.8, 0.02342 at −0.4). What `rho`
    leaves alone is the level `a + b sigma` and the curvature `b / sigma` at `k = m`.
  - T1, W1's addition: "For k (x<0):" arrived without its condition and is read as "For
    k < m (x < 0):".
- Two questions he asked while reading, answered in the session and for the drafting session
  to weigh: how the smile is got and whether QuantLib is assumed right (the slice is the
  script's own formula, with QuantLib a second opinion at 507 points; the generated market
  is QuantLib's Heston prices, checked by two of its integrations and by Black's formula
  and not by an independent Heston pricer; C7 is the one place its Heston engine meets the
  paper's closed form); and where the formula comes from and where the five are defined
  (the notes had no table of definitions until v2.1).
- Checks: [`checks.md`](checks.md), Q1 to Q6, "checks approved" 2026-12-14 12:28 as
  proposed. Five wrong options are his predictions; six are answers the handover said to
  listen for, one of them also his; one is what the handover itself expected.
- Sources, read at source (A17). By the first sitting on 2026-12-12, through the fetch tool:
  Gatheral and Jacquier, "Arbitrage-free SVI volatility surfaces", arXiv 1204.0646 (raw SVI
  is equation 3.1 with its four conditions; section 3.1 on what each parameter does; that
  SVI was devised at Merrill Lynch in 1999 and made public in 2004; Example 3.1 in the
  order `(a, b, m, rho, sigma)`); Gatheral and Jacquier, "Convergence of Heston to SVI",
  arXiv 1002.3633 (Proposition 1, under `kappa − rho sigma > 0`); Gatheral's Madrid slides
  of 26 May 2004 (the name "stochastic volatility inspired" and the date; no formula was
  taken from them); Lee, "The moment formula for implied volatility at extreme strikes",
  *Mathematical Finance* 14(3), 2004, abstract only (a wing slope of at most 2 in total
  variance, named here and belonging to 4.4). The two arXiv papers were read again by the
  second sitting on 2026-12-14 from arXiv's HTML copies (`ar5iv.arxiv.org`), and each
  statement the notes quote from them was found there. The Heston paper's stock has no
  drift and its strike is `S0 exp(x T)`; the market here has a 5% rate, so the experiment
  puts the forward where the paper has the spot, and C7's convergence is the check on that
  reading. None of the four says in a sentence why the word "inspired" was chosen.

**Decisions (with why)**

- C7 was added by the first sitting, beyond the handover's six claims, so that where the
  shape comes from rests on a calculation and not on a citation alone. The owner kept it and
  narrowed it (ruling 6). No page prices with Heston: the experiment measures, a page quotes.
- A sixth change in C3, `rho` to −0.4, beside the handover's five: with only the sign
  changed, nothing shows that the size of `rho` sets the floor's height.
- "Least felt" in C5 is the direction of the smallest singular value of the sensitivities
  of the twelve lower volatilities to the five parameters, each column scaled to length 1,
  stepped until `rho` has moved 0.05. A measurement of the base slice; no fit is run.
- The script evaluates the formula as written (equation 3.1), not the library's rearranged
  form: every slice it uses is far from the cancellation the handover warns of, and C1
  holds it to QuantLib's values to the last bit.
- QuantLib's 91-day fit, where `rho` ends at −0.999999, is not in S12. It is in
  `golden/svi_fit.json` for 4.3.
- The owner's result is kept in the LaTeX he sent, in its own file, and typeset from that
  source in the notes, so that nothing is re-keyed.
- Figures belong to the notes and to D12; the experiment writes numbers only.

**Found and left**

- `experiments/3_7_reading_quantlib.py` no longer runs in full on `main`: since `f3dea9b`
  (T7) the golden generators import `generator_common` by name and 3.7's loader does not
  put `golden/` on the import path (`ModuleNotFoundError`). Still so on `cf4ea1d`.
  `--quick` runs and the committed JSON is unaffected. A one-line fix, for the v2 session
  to brief.
- QuantLib catches the papers' parameter order only by luck. Handed the base slice by
  position as `(a, b, rho, m, sigma)` it refuses, because `rho` is negative; handed the
  same slice with `rho` = +0.8 it returns a volatility of 0.2265 at the forward where
  0.1446 is right.
- The paper's one-line roles are each parameter's first effect, not its only one:
  "tightening" by `b` also lifts the floor, and "ATM curvature" is the curvature at
  `k = m`, which is the forward only when `m` = 0.
- The handover expected P5's answer to be that `rho`, `m` and `sigma` trade against one
  another. Measured on the one-year ladder it is mostly `rho` against `b`, holding
  `b (1 − rho)`; `a`, `m` and `sigma` each move by about 1%.
- The generated market's Heston prices are not held by a pricer independent of QuantLib.
  Offered to the owner as about forty lines and a further claim; not taken up in S12.

**Not done**

- The `touchstone` files are on the owner's disk, uncommitted: `experiments/4_2_svi.py` and
  `.json`, `docs/evidence/S12/` (this file, `teaching-notes.html`, `worked-result.md`,
  `checks.md`); the message in `.git/s12-commit-msg.txt`; the ROADMAP tick his, in the same
  commit.
- Page 4.2 is not drafted. A Fable drafting session drafts it from `worked-result.md` with
  the six flags above, `checks.md` and the experiment, and the owner rules the draft. The
  title "SVI" is a working title, his to rule then.
- The notes' generator (`make_notes.py`, its template and the KaTeX step) is not committed:
  the notes are evidence as built, and the site draws its own figures.
- S13 (4.4 No free butterflies) and S14 (4.5 Across expiries) remain; S13's handover is
  `touchstone/S13-handover.md` in the owner's Project.

**Exact next step**

- Owner, on the workstation, `touchstone` on `main` at `cf4ea1d`: tick S12 in `ROADMAP.md`
  (`- ☑ S12 · 4.2 SVI — evidence: ` then the path `docs/evidence/S12/summary.md` in
  backticks, the word "evidence:" outside them); commit `experiments/4_2_svi.py`,
  `experiments/4_2_svi.json`, `docs/evidence/S12/` and `ROADMAP.md` with
  `.git/s12-commit-msg.txt`; push. Then tell the v2 session that S12 is closed, and open S13
  in a fresh Fable session from `touchstone/S13-handover.md`.
