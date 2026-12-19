# S13 — Teaching session · page 4.4 No free butterflies · evidence pack

### 2026-12-14 → 2026-12-19 · claude-fable-5-2 · S13 taught in one session over six days; experiment run in the cloud and on the owner's workstation; the owner's result worked step by step with Copilot, audited and recorded; six check questions approved. No page drafted here.

Work order (P3): teach 4.4 per constitution §7, as S12 taught 4.2; I2 as amended by A19 has
the page drafted afterwards by a Fable drafting session, from the result the owner worked here
and its committed experiment. Inputs: index §4.4 ("The distribution a smile implies, the test
that it is never negative, and what the wings may do"; demo D12), the S13 handover in the
owner's Project (`touchstone/S13-handover.md`), T7's entry rulings (nothing about arbitrage is
refused; the butterfly test is a scan with a bounded claim; the wing bound is 2), the
reference files `golden/svi_slice.json`, `golden/svi-known-answers.json` and
`golden/svi_fit.json`, pages 3.4 (one butterfly by hand), 2.8 and 2.9 (a price as an average
against a density), S12's `experiments/4_2_svi.py`, the owner's predictions. Outputs:
`experiments/4_4_no_free_butterflies.py` and its JSON; this pack; the teaching notes; the
owner's worked result; six check questions for 4.4.

**Setup rulings (owner, by dialog, 2026-12-14, the recommendation on each).** (1) The result
he works has three parts, with the formula for `g` taken as given: from a call's price to the
density by differentiating twice in strike, and what a butterfly of three calls pays and
costs; why a negative `g` is a negative density, checked by numbers; why a wing's slope cannot
pass 2. Deriving `g` in full was offered and not chosen. (2) The slices are `skew-365d`, `vogt`
and `fails-near-the-money`. (3) The test is shown two ways, as one measured claim. (4) Lee's 2
is measured against QuantLib's 4 on the three `wing-slope` slices, with one sentence on the 4.
(5) "Below 2 is not enough" is one measured claim. (6) Derive in `k`, show both densities.
(7) The generated market is met once, QuantLib's fitted 365-day slice; nothing is fitted.
(8) The scan is said to be a bounded claim, in one sentence with one number.

**Predictions (owner, 2026-12-17 00:00, before any number was shown), verbatim.** P1 to P5
were posed on 2026-12-14 as the handover words them; the questions are in the notes.

```
the problem i'm now having with these questions is that i really, genuinely dont know the answers without first reading about the subject so here are guesses:

P1 - yes when very far in / out of the money???
P2 - yes it can be negative, dunno
P3 - no, you would short the 230 and long the 250
p4 - 1??  it breaks??? causes -ve vol??? dunno
p5 - dunno

i think we should change things - present and publish the learning materials so i can read and actually learn rather than guess
```

Scored against the experiment: P1 right on the yes and part right on where (Vogt's slice fails
at strikes 200 to 370 against a forward of 105, but `fails-near-the-money` fails beside the
forward, and at the far ends a slice with wings below 2 is safe); P2 not so (the butterfly
pays between 0 and 1); P3 part right (the "no" is right for a market; the trade is the other
way round); P4 not so (the bound is 2, and the volatility stays positive at any slope); P5 not
answered (no: `b` = 0.72 gives a steeper wing of 1.296 and a least `g` of −0.0717). Four of
them supply a wrong option in the check questions.

**How the session ran, where it differs from S12 (each the owner's).**

- **Reading before questions (2026-12-17).** He asked that the learning material be published
  first, to read and learn from and not guess at. The notes were rebuilt to teach first
  (sections A to I: the idea, the algebra, the numbers), score the guesses after, and ask for
  his worked result at the end. §7 does not prescribe predictions first, so no amendment.
  S14's handover says to work this way from the start.
- **Images are the record of his worked result (2026-12-18).** "accept the images, when i
  paste text the latex formatting always gets messed up". The pack keeps the images; the
  typed transcription beside each is this session's.
- **How the result was worked (2026-12-19 15:37, his words): "i worked step-by-step with
  copilot".** Said when this session asked, because the image of W3's addition ended "This is
  the additional working requested for W3, ready to screenshot." The session offered three
  ways on: record it as his with a tool for the typesetting, answer again in plain words, or
  record it as assisted. His answer is recorded as given. ROADMAP's exit for a study session
  is "the owner's worked result"; whether working it step by step with an assistant meets
  that is his to rule, and his tick is that ruling.
- **No unaided measure was taken.** The session proposed that he answer the check questions
  without the assistant before approving them. He declined: "why do i need to answer the qs
  now? i can do that when the page is deployed", then "i approve the qs, i'm not answering
  them right now". So that the deployed page can still be that measure, he was not shown the
  key.

## Exit criteria (ROADMAP, Track S continued)

- [x] The owner's worked result in the session's evidence — [`worked-result.md`](worked-result.md)
      and the nine images in [`worked/`](worked/); worked step by step with Copilot by his own
      account; audited below.
- [x] Experiment script and JSON in `touchstone/experiments/` —
      `4_4_no_free_butterflies.py` and `4_4_no_free_butterflies.json` (no seed: nothing in it
      is random; 157 checks; QuantLib 1.43) on the owner's disk, committed by the owner with
      this pack.
- No tollgate: the session is the review.

**Done**

- Experiment `experiments/4_4_no_free_butterflies.py`, claims C1 to C7 and D12's fixtures.
  157 of 157 checks (C1 18, C2 18, C3 16, C4 39, C5 34, C6 12, C7 3, D12 2, and 15 on the
  butterfly itself and the term-by-term tables); `--quick`, for the learn site's build, runs
  the 139 that need neither QuantLib nor `golden/` and writes nothing. It imports the slice
  and its two derivatives from `4_2_svi.py` and the option formula from `1_4_options.py` and
  writes neither again. Prices are undiscounted, 2.9's formula at the forward `100 e^0.05` =
  105.127 with a rate of zero. **The butterfly** — one call bought at 104 and at 106 and two
  sold at 105 pays between 0 and 1 and costs 0.02012 undiscounted, 0.01914 today.
  **C1 the density is the butterfly** — `p(k) / K` from Gatheral and Jacquier's equation 2.1
  against a butterfly's price over `h²`, with `h` 0.01% of the strike, at each of the scan's
  2,001 points: 4.7e-7 of the peak density at worst on the base slice, 4.3e-7 on Vogt's,
  3.1e-5 on `fails-near-the-money`, and 9.2e-5 at worst over the reference file's 19 slices
  (`sharp-vertex`), inside T7's 1e-4. On the base slice at strikes of 80, 105 and 130 the
  density is 0.007789, 0.020123 and 0.009863, and a butterfly's price over `h²` closes on each
  as `h` goes from 10 to 0.01; the chance of finishing above each strike, as minus the call's
  slope, is the density added up above it (0.8888, 0.5385, 0.0873). **C2 adding up to 1 is
  not the test** — all three worked slices have a density that totals 1 with a mean of the
  forward, the two built to fail included; the negative probability is 0, −0.0000428 (Vogt)
  and −0.3778 (`fails-near-the-money`). The three `wing-slope` slices total 1 as well, and
  their means of `S_T / F`, added up to `k` = ±600, are 0.511, 0 and 0: each is 1 less a call
  at that far strike over the forward. **C3 the test two ways** — the sign of `g` against the
  sign of a butterfly's price at every scan point where the density is at least 100 times
  what rounding can do to a second difference of three prices, and not within a scan step of
  where `g` crosses zero: no sign differs on any slice; 4,618 points on the three worked
  slices, 438 of them negative, and 24,979 points over the reference file's 19. **C4 where
  the slices built to fail, fail** — base slice: `g` 1.00297 at the forward and 0.31714 at
  least on the range, at `k` = −2.5. Vogt's: least `g` −0.03286 at `k` = 0.88, negative on
  [0.6424, 1.2569], strikes 199.85 to 369.48; its calls at 200, 230, 250, 300 and 370 cost
  0.00334, 0.00414, 0.00442, 0.00441 and 0.00370; the call is lowest at a strike of 173.8 and
  highest at 272.3; buying the 230 and selling the 250 brings in 0.00028 and pays between 0
  and 20; the chance of finishing above 240 comes out at −0.000014. `fails-near-the-money`:
  `g` 16 at the forward, least −0.93299 at ±0.035, negative on ±[0.0186, 0.2844], strikes
  79.11 to 103.19 and 107.10 to 139.71. The script's own scan gives the library's numbers in
  `golden/svi-known-answers.json` on all 19 slices, 4.4e-16 at worst against the file's 1e-9,
  with the same verdict on each; those are the library's own answers and not an independent
  oracle's. **C5 the wings** — far out on each wing of six slices `g` closes on
  `1/4 − β² / 16`, within 1e-3 at 10,000 from `m`: zero at a slope of 2, −0.3125 at 3, −0.75
  at 4. A call over the forward at `k` = 600 is nothing with wings below 2, 0.4886 with a
  wing of 2 (heading for a half) and 1.0000 with 3 or 4. QuantLib 1.43 values
  `b (1 + |rho|)` of 2, 3 and 4, with this script's volatility at the forward, and refuses
  4.5: "b(1+|rho|) must be less than or equal to 4, (b=3, rho=0.5)". **C6 below 2 is not
  enough** — the base slice with `b` raised and the rest held: least `g` 0.2914 at `b` =
  0.09, 0.2629 at 0.18, 0.2033 at 0.36, −0.0717 at 0.72 (steeper wing 1.296) and −0.3565 at
  1.0; the scan first finds a negative `g` at `b` = 0.6409, where the steeper wing's slope is
  1.154. Shrinking `sigma` from 0.18 to 0.005 leaves the least `g` between 0.3159 and 0.3171.
  The scan's points are 0.0025 apart in `k`; looked for between them, the first failure is
  at `b` = 0.640942007 against the scan's 0.640942714, and at `b` = 0.6409424 the scan says
  `noneFound` with a least `g` of +3.1e-7 while `g` is −3.1e-7 between two of its points.
  **C7 on the generated market** — QuantLib's fitted 365-day slice, read from
  `golden/svi_fit.json`: `noneFound`, least `g` 0.3225 at the range's lower end. **D12
  fixtures** — `g`, the density of `ln(S_T / F)` and the density of `S_T` for the base slice
  and each of 4.2's six changes on 4.2's grid of 41 `k`; all seven pass.
- The runs. In the cloud on `d96759b` and again on `8b4569f`, the same bytes both times
  (SHA-256 `701e9208a60ac4fd4f243f655f53daeab20da727bcfe0f03f127ae42498c8686`), and on the
  owner's workstation on `8b4569f` (the Linux VM, `uv run --frozen` with the environment
  under `~/tmp`; Python 3.12.16, numpy 2.5.2, QuantLib 1.43; 8 s), SHA-256
  `7ee58cf07a68e55cdb33ae0bd825b92ee1a65b7be058ae01b2d638a7ea6ca239`, the same bytes on a
  second run there. Unlike S12's, the two files are not the same bytes: 77 of 5,956 values
  differ, each in its last bit (3.5e-16 of the value at most, 2.8e-14 absolute at most), and
  no check's result differs. The workstation's is the committed one. Since pull request 17
  (`8b4569f`) CI runs every experiment in full; run as that job runs it, this one exits 0.
- Teaching notes, a private artifact, "S13 butterflies teaching notes": v1 2026-12-17 (the
  symbols; sections A to I with five figures; the guesses scored; sources; decisions; what
  was found; eight questions W1 to W8); v1.1 the same day ("What ran", after the workstation
  run); v2 at close, with his result as sent, its audit and the approved check questions, is
  [`teaching-notes.html`](teaching-notes.html) beside this file. It shows the images from
  `worked/` by relative address.
- The owner's worked result, 2026-12-18 and 2026-12-19: W1 to W8 and one addition, nine
  images. Audited as each arrived, every formula by hand and every number against the JSON:
  nothing in the eight is wrong. One gap, closed two minutes later: W3 quoted the notes'
  three terms without working them, and its addition works them from the six-figure inputs
  (0.533103, 0.021872, 0.0019305, `g` = 0.513162, the notes' 0.513159 being from unrounded
  inputs). Four flags, each accepted as A (his text stands as sent, the correction recorded
  here):
  - F1, W2 ("W2: A", 2026-12-19 17:17): `B` is the payoff in his section 1 and the price
    from section 2 on.
  - F2, W5 ("a", 16:40): "the wing slope cannot exceed 2" leaves exactly 2 undecided, since
    the limit of `g` there is zero. On `wing-slope-2` `g` is negative from `k` = 0.215
    outward and closes on zero from below; the library calls a wing too steep at 2 or above.
    His W6 settles the boundary from the price side.
  - F3, W6 ("W6: A", 17:04): "the second term tends to zero" is stated without its reason.
    For large `x`, `N(−x) ≈ φ(x) / x`, so `e^k N(−√(2k)) ≈ 1 / (2 √(πk))`: 0.0115 at `k` =
    600, which is why the far call there is 0.4886 and not yet a half.
  - F4, W7 ("W7: A", 17:05): `C′(∞) = 0` and `C′(0) = −1` are taken from
    `C′(K) = −P(S_T > K)`, which assumes `f` is already a real density. They come from the
    prices at the ends: a call struck near zero is worth `F − K`, and a call struck very high
    is worth nothing and stays there. So the total sees only the two ends of the price curve.
  Reading notes, not flags: W1's second box holds an identity and a requirement together;
  W3 names its terms A, B and D; in W3's addition the rounded factors shown for B multiply to
  0.021867, and 0.021872 is from the unrounded 0.00158332. A pasted text of W2 arrived a
  minute before its image with the LaTeX damaged and is superseded by the image ("use
  this:").
- Checks: [`checks.md`](checks.md), Q1 to Q6, the questions and options approved 2026-12-19
  17:18 as posed, the key not shown to him. Four wrong options are his own guesses; seven are
  answers the handover said to listen for.
- Sources, read at source through the fetch tool (A17), which returned stored copies; each
  formula was then checked by calculation. Gatheral and Jacquier, "Arbitrage-free SVI
  volatility surfaces", arXiv 1204.0646, 2026-12-14 (Definition 2.3: "A slice is said to be
  free of butterfly arbitrage if the corresponding density is non-negative."; equation 2.1;
  `d±`; the lemma that a slice is free of butterfly arbitrage if and only if `g(k) ≥ 0` for
  all `k` and `d₊(k) → −∞` as `k → +∞`; the density; Example 3.1 as equation 3.8 in the order
  `(a, b, m, ρ, σ)`). Lee, "The Moment Formula for Implied Volatility at Extreme Strikes",
  the preprint of 11 August 2003, 2026-12-14 (Lemma 3.1; Theorems 3.2 and 3.4: each tail
  slope lies in [0, 2]). Martini and Mingone, "No arbitrage SVI", arXiv 2005.03340,
  2026-12-17, for the boundary case only (section 2.3: at `b (1 + ρ) = 2` call prices do not
  go to zero, and "this does not necessarily lead to an arbitrage"). Breeden and
  Litzenberger, "Prices of State-Contingent Claims Implicit in Option Prices" (1978): the
  abstract only, from Stanford GSB's page for Working Paper 385, 2026-12-14; the paper itself
  was not reached.

**Decisions (with why)**

- The sign test in C3 leaves a point out by rounding, not by size. The handover's rule, 1e-4
  of the peak density, would have left out every negative point of Vogt's slice, whose
  negative density is far below that.
- C2 is reworded from the handover's "a density that passes totals 1 and has the forward as
  its mean": the slices that fail do too. The claim is that adding up is not the test.
- One slice the scan passes while `g` is negative between two of its points was added to C6,
  beyond the one sentence and one number of ruling 8.
- A cumulative normal that is right in its far tail is defined in the script, for C5's calls
  at very high strikes only; 1.4's is right to 1e-16 of 1, which is no use for a probability
  of 1e-40. The two are held to each other at ordinary strikes (3.6e-16).
- Every reference slice is priced at the market's forward, since `g` and the density in `k`
  do not depend on the forward; `tiny-forward` and `large-forward` therefore repeat the base
  slice's row.
- The owner's result is kept as the images he sent. The transcription is typed by this
  session and marked as such; where the two differ the image is right.
- Figures belong to the notes and to D12; the experiment writes numbers only.

**Found and left**

- The handover's arithmetic had a slope-3 wing's density totalling 0.9709 with a mean of
  0.2186. Those were the integral stopped short; carried to `k` = ±600 the total is 1 and the
  mean 0. It also gave `b` = 0.72 as where the base slice fails; that was a step tried, and
  the first failure is at 0.6409.
- Vogt's call rises with its strike from 173.8, before its negative density starts at
  199.85: the call's slope is minus the density added up above the strike, and that total is
  already negative there.
- No source was read for QuantLib's 4. The notes give the v2 session's reading (a bound on
  the slope of total variance at any one `k`, where Lee's 2 is the bound in the wings) and
  say it is not this session's. For the drafting session to read at source or leave out.
- Breeden and Litzenberger is cited from its abstract. The same.
- On `sharp-vertex` the formula's density and the butterflies' differ by 9.2e-5 of the peak,
  close to the 1e-4 tolerance. It is a slice with `sigma` = 0.005; a smaller strike step
  would widen the margin.
- On 2026-12-17 at 02:00 the linked shell could not download Python 3.12 (a certificate
  error in the VM); by 11:55 it could, with nothing changed by this session.

**Not done**

- The `touchstone` files are on the owner's disk, uncommitted:
  `experiments/4_4_no_free_butterflies.py` and `.json`, `docs/evidence/S13/` (this file,
  `teaching-notes.html`, `worked-result.md`, `checks.md`, `worked/` with nine images); the
  message in `.git/s13-commit-msg.txt`; the ROADMAP tick his, in the same commit.
- No unaided measure of what the notes taught was taken (above). The check questions on the
  deployed page are where it can be.
- The owner has not confirmed the typed transcriptions against his images. They are offered
  for it in the notes.
- Page 4.4 is not drafted. A Fable drafting session drafts it from `worked-result.md` with
  the four flags above, `checks.md` and the experiment, and the owner rules the draft. The
  key and feedback of the check questions come to him then. The title "No free butterflies"
  is a working title, his to rule then.
- The notes' generator is not committed: the notes are evidence as built.
- S14 (4.5 Across expiries) remains; its handover is `touchstone/S14-handover.md` in the
  owner's Project.

**Exact next step**

- Owner, on the workstation, `touchstone` on `main`: tick S13 in `ROADMAP.md`
  (`- ☑ S13 · 4.4 No free butterflies — evidence: ` then the path
  `docs/evidence/S13/summary.md` in backticks, the word "evidence:" outside them); commit
  `experiments/4_4_no_free_butterflies.py`, `experiments/4_4_no_free_butterflies.json`,
  `docs/evidence/S13/` and `ROADMAP.md` with `.git/s13-commit-msg.txt`; push. Then tell the
  v2 session that S13 is closed, and open S14 in a fresh Fable session from
  `touchstone/S14-handover.md`.
