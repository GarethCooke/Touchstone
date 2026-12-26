# S14 — Teaching session · page 4.5 Across expiries · evidence pack

### 2026-12-19 → 2026-12-23 · claude-fable-5-2 · S14 taught in one session over five days; experiment run in the cloud and on the owner's workstation; the owner's result worked step by step with Copilot, audited and recorded; six check questions approved. No page drafted here.

Work order (P3): teach 4.5 per constitution §7, as S12 taught 4.2 and S13 taught 4.4; I2 as
amended by A19 has the page drafted afterwards by a Fable drafting session, from the result the
owner worked here and its committed experiment. Inputs: index §4.5 ("The calendar test, joining
slices in total variance, and a surface with the guarantee built in (SSVI)"; demo D13), the S14
handover in the owner's Project (`touchstone/S14-handover.md`), T8's entry rulings (slices
joined by a straight line in total variance at the same `k`; a surface refuses an expiry
outside its first and last; the calendar test is a scan with a bounded claim; SSVI is kept out
of the library), T7's (nothing about arbitrage is refused), release 1.2.0's
`include/touchstone/svi_surface.hpp`, the reference files `golden/svi_slice.json`,
`golden/svi-known-answers.json`, `golden/svi_fit.json` and the market's quotes, page 3.4 (the
rule stated in a sentence), page 2.9 (the formula and put–call parity), S12's
`experiments/4_2_svi.py` and S13's `experiments/4_4_no_free_butterflies.py`. Outputs:
`experiments/4_5_across_expiries.py` and its JSON; a change to
`experiments/4_4_no_free_butterflies.py` so that the two share code; this pack; the teaching
notes; the owner's worked result; six check questions for 4.5.

**Setup rulings (owner, by dialog, 2026-12-19 18:15, the recommendation on each).** (1) The
result he works has three parts: why a calendar spread cannot cost less than nothing and why
that is total variance not falling; why the straight line between two slices that do not cross
never falls, so that a test of neighbours is a test of the surface; and what each part of SSVI
does, with one condition checked on numbers and the conditions stated, not derived. Deriving
SSVI's calendar condition was offered and not chosen. (2) The surfaces are `reference`,
`crosses near the money` and `a later wing flatter, nothing on the range`; adding `later lower
everywhere` was offered and not chosen. (3) The test is shown two ways, as one measured claim.
(4) Whether a joined smile between two passing slices can fail the butterfly test is measured,
looked for and reported either way. (5) One SSVI surface on the generated market's total
variance at the forward at its four expiries, with a named `φ`, nothing fitted; a second
surface with a condition broken was offered and not chosen. (6) The generated market is met
once, the calendar gaps of QuantLib's four fitted slices.

**Two further rulings (owner, by dialog, 2026-12-19 22:20).** Claude Code "Not running" in his
Touchstone folder. And "Share one copy": `experiments/4_4_no_free_butterflies.py`, S13's
committed script, is changed so that 4.5 imports from it and repeats none of it (below). The
alternative put to him was to leave 4.4 alone and repeat those lines in 4.5.

**How the session ran (each the owner's).**

- **Reading first, no predictions.** As the S14 handover set out from his change of 2026-12-17:
  the setup rulings, then the experiment, then the notes as reading material, with the
  questions for his worked result at the end. No prediction was asked.
- **He read the notes on 2026-12-22 and asked three things of them**, each of which changed
  the notes. (i) Of the setup sentence that named the surfaces by their file labels: "i dont
  like this phrasing, not clear". The notes now call them the reference surface, the crossing
  surface and the flatter-wing surface throughout, each file label given once. (ii) Of section
  B, which cited put–call parity in a clause: "where is the put in all this". The notes now
  say that no put is traded, write parity for the held call and the put with its strike and
  expiry, and give the same floor without a put (the call plus the discounted strike in cash
  ends worth at least the share). (iii) Of "which is what you owe": "do you mean the exercise
  cost? i dont actually owe anything (has to be > 0)". A fuller wording of the sold call was
  published and, a minute later, withdrawn at his word: "ah sorry yes revert that last
  clarification in the notes".
- **Images are the record of W1 to W6; W7 and W8 came as pasted text.** The pack keeps what he
  sent. The typed transcription beside each is this session's.
- **How the result was worked (2026-12-23 14:57, his words): "copilot: yes".** Asked whether
  W1 to W4 were worked step by step with Copilot as S13's were, because the image of W4 ends
  with a line in italics, "This includes the required arithmetic and the arbitrage reasoning,
  without unnecessary detail." This session told him it would take the answer to cover W5 to
  W8 unless he said otherwise, and he did not. ROADMAP's exit for a study session is "the
  owner's worked result"; whether working it step by step with an assistant meets that is his
  to rule, and his tick is that ruling.
- **No unaided measure was taken.** As in S13, the check questions were offered for approval
  as posed, with the key folded, and he was not pressed to answer them.

## Exit criteria (ROADMAP, Track S continued)

- [x] The owner's worked result in the session's evidence — [`worked-result.md`](worked-result.md),
      the eight images and the pasted text in [`worked/`](worked/); worked step by step with
      Copilot by his own account; audited below.
- [x] Experiment script and JSON in `touchstone/experiments/` — `4_5_across_expiries.py` and
      `4_5_across_expiries.json` (seed 20261219 for one seeded search; 228 checks; no QuantLib
      needed) on the owner's disk, committed by the owner with this pack and with the changed
      `4_4_no_free_butterflies.py`.
- No tollgate: the session is the review.

**Done**

- Experiment `experiments/4_5_across_expiries.py`, claims C1 to C8. 228 of 228 checks (C1 8,
  C2 35, C3 16, C4 31, C5 27, C6 33, C7 62, C8 15, and one that the surfaces written out are
  the reference file's); `--quick`, for the learn site's build, runs the 188 that need no
  `golden/`, makes a shorter search and writes nothing. It imports the slice from `4_2_svi.py`,
  `g`, the scan and its walk and the far-strike call from `4_4_no_free_butterflies.py`, and
  the option formula from `1_4_options.py`, and writes none of them again. The share is at
  100, the rate 5%, no dividend; prices are today's. **C1 a price sees its expiry only
  through total variance** — 2.9's formula at expiries of 0.25, 0.5, 1 and 2 years, each with
  the volatility that gives the same `w` and the strike at the same `k`, gives one call over
  the share price at each of nine `(k, w)`, 1.7e-16 at worst; at the forward with `w` = 0.04
  it is 0.079656. The call rises with `w` at `n(d₊) / (2 √w)`, 0.9924 there, a central
  difference at all nine. **C2 a calendar spread** — on the reference surface from 182 to 365
  days at the forward, strikes 102.52 and 105.13, calls at 4.5146 and 7.4853, the spread
  costs 2.9707. On the crossing surface at the forward total variance is 0.030 at half a year
  and 0.027 at a year, the calls cost 6.9013 and 6.5479, and the spread costs −0.3533; it
  costs less than nothing at `k` of −0.05, 0 and 0.05 and more at ±0.1, −0.3 and 0.25. The
  further strike discounted to the nearer expiry is the nearer strike, and at the nearer
  expiry the further call is never worth less than the nearer pays, over 151 share prices and
  volatilities of 0.001, 0.05, 0.2, 0.8 and 3. **C3 the test two ways** — the sign of the gap
  against the sign of the further out-of-the-money option less the nearer, each over its own
  forward, at every scan point: no sign differs. On the reference file's six written-out
  surfaces, 14,007 points compared, 3,011 of them negative; the surface with the same five
  numbers twice has a gap of exactly zero at all 2,001 points, which are left out as rounding;
  with the market's fitted slices that is the v2 session's 22,011 points on 11 pairs. **C4
  where the surfaces built to fail, fail** — reference: least gaps 0.005094 at `k` = 0.25,
  0.007354 at 1.72 and 0.021996 at 0.915, `noneFound`. Crossing: least gap −0.003 at the
  forward, negative on ±0.0681, strikes 0.9341 to 1.0705 of the forward, the same wings,
  `slicesCross`. Flatter-wing: least gap 0.1640 at the range's lower end, nothing on the
  range, both later wings 0.04 against 0.05, `laterWingFlatter`; the slices meet at `k` =
  −18.90 and 19.10, a strike 197 million times the forward. Every one of the eight slices
  passes 4.4's butterfly scan on its own. The script's scan gives the library's numbers in
  `golden/svi-known-answers.json` on six surfaces, eight pairs and three stretches, 5.2e-13 at
  worst against the file's 1e-9, with the same verdict and flags on each; the library's own
  answers, not an independent oracle's. **C5 the join** — between two slices total variance at
  each `k` moves at one rate, the gap over the time between (1e-13), and falls at exactly the
  points where the later slice is lower: nowhere on the reference surface, 55 points on the
  crossing surface, where at the forward it falls by 0.006 a year. Across the reference
  surface a week at a time, 94 expiries, it rises from each to the next at every `k` (least
  rise 4.0e-5). At 273 days and the forward, 0.4973 of the way from 182 to 365, it is 0.02400
  and the volatility 0.1791. At `k` = −0.3 the volatility falls at each longer expiry (0.2452,
  0.2425, 0.2407, 0.2315) while total variance rises (0.01499 to 0.10722); over 6,003 points
  total variance rises at all and volatility falls at 5,250. The library's six numbers at
  nine points between expiries: 2.7e-16. **C6 the butterfly test between expiries** —
  reference: 27 joined smiles, none fails, least `g` 0.2745; the library's 0.2765, 0.3005 and
  0.3398 at 136, 273 and 547 days. The market's fitted slices: 27, none fails, least `g`
  0.3000. A pair written out for the purpose, `(0.05, 0.5, −0.8, −1.8, 0.02)` at half a year
  and `(0.02, 0.8, −0.3, 0, 0.7)` at a year: each slice's scan `noneFound` (least `g` 0.0794
  and 0.1355, steepest wing 1.04), the calendar scan `noneFound` (least gap 0.2969), and 72
  of 99 smiles between them fail, from 2% to 73% of the way, the lowest `g` −0.2842 at `k` =
  −2.0025, 31% of the way, negative from the range's lower end to −1.858. On a wider range
  the earlier slice has a negative density of its own from `k` = −6.434 to −2.558, beginning
  0.058 outside the range scanned: the join brings it inside. A seeded search (20261219):
  2,443 slices drawn until 1,500 had both wings below 2 and a positive `g` at 2,501 points
  from `k` = −30 to 30; 20,000 pairs that do not cross, ten smiles each; none fails, and no
  joined smile's least `g` is below the lesser of its two slices' (the closest by 1.4e-6).
  **C7 SSVI** — Gatheral and Jacquier's equation 4.1 with their power-law `φ` (4.5), `γ` =
  1/2, `η` = 0.5, `ρ` = −0.7 and `θ` = 0.007933, 0.01673, 0.03634, 0.07927 read from
  QuantLib's fitted slices at the forward: seven numbers against twenty. Each expiry is the
  raw slice of their Lemma 3.1 (1e-15), total variance at the forward is `θ`, the slope there
  `ρθφ`, the wings `θφ(1 ∓ ρ) / 2`. Corollary 4.1's conditions hold at the four `θ`
  (`θφ(1 + |ρ|)` 0.0754, 0.1090, 0.1592, 0.2304; `θφ²(1 + |ρ|)` 0.4217, 0.4180, 0.4101,
  0.3938) and on 401 `θ` from 0.0001 to 10 (slope of `θφ` above zero and at most 0.1429 of its
  bound; 0.8104 and 0.4250 at most); `η(1 + |ρ|)` is 0.85. Each slice passes the butterfly
  scan (least `g` 0.2816, 0.2958, 0.3174, 0.3497), the calendar scan finds nothing (least gaps
  0.003955, 0.008789, 0.019095), 27 slices at `θ` between pass, and over 201 `θ` total
  variance rises at every `k`. Not fitted, it is 0.0189 of volatility from one of the
  market's 81 quotes at worst (strike 70 at 91 days) and within 0.0083, 0.0072 and 0.0053 at
  the longer expiries. **C8 on the generated market** — QuantLib's four fitted slices: least
  gaps 0.005092 at `k` = 0.49, 0.011299 at 0.4625 and 0.021723 at 0.895, `noneFound`, no
  later wing flatter (the 91-day right wing's slope is 1.4e-8), no sign differing at 6,003
  points, rising a week at a time; the library's own fit's least gaps are within its file's
  tolerance of these.
- The change to `experiments/4_4_no_free_butterflies.py` (56 lines added and 31 removed; his
  ruling above; the dialog and the notes' early versions said 89, which counted the diff's two
  header lines).
  Six pieces that were inline become functions that the old ones call: `butterfly_from(k, w,
  slope, curvature)`, `density_from(k, w, g)`, `call_over_forward_at(k, w)`, `crossing(f, …)`
  now taking a function, `negative_stretches(f, k, values)` and `scan_of(g_of, slopes)`. Run
  before and after in the cloud it writes the same bytes (SHA-256 `701e9208…8686`, S13's cloud
  hash), and on the workstation it wrote the committed file byte for byte (`7ee58cf0…a239`),
  157 of 157 each time.
- The runs. In the cloud on `ef51c30` and again on `e34da0f`, the same bytes each time
  (SHA-256 `4841e311762d9fad849c3e83b08cb0bb4060bd94fe2a8ce18b1cc303f1157a20`; Python 3.12.3,
  numpy 2.5.2; 11 s), and on the owner's workstation on `ef51c30` on 2026-12-19 (the Linux
  VM, `uv run --frozen` with the environment under `~/tmp`; Python 3.12.16, numpy 2.5.2; 18
  s), SHA-256 `15f376e1f96d3c9ece422f4f9659915738e5eb1ddce0d5cc630519c4df1c8a8d`, the same
  bytes on a second run there. The two files differ in 2 of 8,526 values, each in its last
  bit (2.1e-16 of the value at most), and no check's result differs. The workstation's is the
  committed one. CI runs every experiment in full, so the script is covered from this commit.
- Teaching notes, a private artifact, "S14 expiries teaching notes": v1 2026-12-19 (the
  symbols; sections A to I with six figures; sources; decisions; found and left; eight
  questions W1 to W8; six proposed check questions with the key folded); v1.1 the same day
  ("What ran" after the workstation run, and the 4.4 ruling); v1.2 and v1.3 on 2026-12-22
  (the surfaces named plainly; no put is traded); v1.5 to v1.12 as his answers arrived; v2 at
  close is [`teaching-notes.html`](teaching-notes.html) beside this file. It shows the images
  from `worked/` by relative address.
- The owner's worked result, 2026-12-22 and 2026-12-23: W1 to W6 and two added lines as eight
  images, W7 and W8 as pasted text. Audited as each arrived, every formula by hand and every
  number against the JSON. **One number was wrong, and he corrected it**; nothing else in the
  eight is. Three flags:
  - F1, W1, closed by B (2026-12-22 15:45): the answer did not say which options `C` and `P`
    are. He sent: "C is the further call valued at T₁; P is the put struck at K₂, expiring at
    T₂, valued at T₁ and not part of the trade."
  - F2, W2, closed by B ("W2: B", 2026-12-23 14:45): his `C / S` for `k` = 0.25 and `w` =
    0.09 was 0.0476, with no working shown; it is 0.0383 (the experiment: 0.038259 at both
    expiries). His `d₊` = −0.6833 and `d₋` = −0.9833 were right. He sent the last line again
    as `0.2472 − 1.2840 (0.1627) ≈ 0.0383`; those three values are the ones the audit had
    given him. Where 0.0476 came from is not known.
  - F3, W3, accepted as A ("W3: A", 14:45; his text stands as sent, the working recorded
    here): `∂d±/∂w` is written as the notes print it, and part 3 goes from W1's `C₂ ≥ C₁`
    straight to the rule on `w`. The working: `d± = −k w^(−1/2) ± w^(1/2) / 2`, so the
    derivative is `k / (2 w^(3/2)) ± 1 / (4 √w)`. The link: at the same `k` both prices over
    `S` are the one function `c(k, ·)` (W2), so `C₂ ≥ C₁` is `c(k, w₂) ≥ c(k, w₁)`, and
    because `c` strictly rises that gives `w₂ ≥ w₁`.
  Reading notes, not flags. W1: asked what would go wrong if `K₂` were `K₁`, he answered that
  the same-`k` comparison is lost "although the lower bound is stronger for r > 0". That is
  right and better than the question, which wrongly implied the bound breaks. W2: the check as
  posed computes `d±` from `k` and `w`, which cannot differ between expiries; from 2.9's own
  `d₁` with each expiry's volatility, strike and time it is −0.6833 at both, and that is what
  the question should have asked. W4: the gap at `k` = 0.05 is −0.000795 unrounded, his
  −0.00079 the difference of rounded values; the slices meet at 0.0681, between his two
  points. W5: he adds, unasked, that the line does not guarantee the butterfly test. W6: his
  `w₁` of 0.00554 is right from 0.1490; section D's 0.00553 is from the unrounded volatility.
  W7: all of the 730-day row checks (`φ` 1.7094, `θφ` 0.1355, slope 0.7919, bound 5.9800,
  0.2304, 0.3938); two cells of his table lost their values in pasting and both are in his
  "Conditions" lines. W8, part 3: "the experiment demonstrates a limitation of the scans, not
  a proven counterexample involving two globally arbitrage-free slices". That is the reading
  the experiment supports. A fragment sent at 15:44 on 2026-12-23, "becasue they could still
  cross", came a minute before W6 and is not part of the result; which question it answered
  is not known.
- Checks: [`checks.md`](checks.md), Q1 to Q6, the questions and options approved by dialog on
  2026-12-23 as posed, the key folded. Seven wrong options are answers the handover said to
  listen for. None is his own guess, because no predictions were asked.
- Sources, read at source on 2026-12-19 through the fetch tool (A17), which returned a stored
  copy and caps a quotation at about 125 characters; each formula was then checked by
  calculation. Gatheral and Jacquier, "Arbitrage-free SVI volatility surfaces", arXiv
  1204.0646. Section 2.1: Lemma 2.1 and its proof (the share price over its forward is a
  martingale; the call's value is "strictly increasing in its second argument", total
  variance); Definition 2.2, "A volatility surface w is free of calendar spread arbitrage if"
  `∂ₜ w(k, t) ≥ 0` for all `k` and `t > 0`. Section 3: the natural form (3.2) and Lemma 3.1.
  Section 4: equation 4.1; Theorem 4.1 ("if and only if"); Theorem 4.2; Corollary 4.1, the
  surface "is free of static arbitrage if the following conditions are satisfied", with its
  four conditions; Remark 4.3 on the wings; Remark 4.4 with equation 4.5, "completely free of
  static arbitrage provided that" `η (1 + |ρ|) ≤ 2`. Section 5.3: Lemma 5.1, whose
  interpolation between two slices is in prices. The paper does not state a range of `γ` for
  4.5; with `γ` = 1/2 the experiment checks the four conditions numerically.

**Decisions (with why)**

- 4.4's script is changed, at his ruling, because 4.5 needs `g` for a smile that is not a
  slice, the scan's walk for a gap, and the call that is right far from the forward, and his
  standing rule is that common code is defined once.
- Prices are today's, where 4.4's were undiscounted, because the argument is about what a
  trade costs today. With no dividend a call over the share price is 4.4's undiscounted call
  over the forward.
- The sign test compares at every point, using 4.4's far-strike call (a put at `k` is `e^k`
  times a call at `−k`), and leaves a point out only where the gap is within 1e-9 of the
  larger total variance: the v2 session's rule, about rounding and not size.
- Ruling 4 is met with more than a look: a pair written out, and a seeded search. The search
  draws from a recorded seed, as `experiments/README.md` requires of anything random.
- `θ` is read from QuantLib's fitted slices at the forward, to four figures, because the
  market has no quote exactly at the forward. `ρ` is the correlation of the model that
  generated the market; `η` and `γ` are round numbers chosen by eye.
- The experiment does not use QuantLib. It reads the reference files only.
- The notes call the three surfaces by plain names and give each file label once (his
  objection of 2026-12-22).
- The owner's result is kept as he sent it. The transcription is typed by this session and
  marked as such; where the two differ what he sent is right.
- Figures belong to the notes; the experiment writes numbers and the curves the figures use.

**Found and left**

- Whether a straight line in total variance between two sound slices that do not cross can
  fail the butterfly test is not settled. None was found in 20,000 pairs, and no proof is
  known to this session. Gatheral and Jacquier's own interpolation is in prices and has one.
- The pair of C6 is a limit of the scans, as his W8 says: `noneFound` on the default range is
  true of a slice whose density is negative 0.058 beyond it.
- The flatter-wing surface's verdict is right and, at a strike 197 million times the forward,
  of no practical consequence. The library reports it first because no range can show it.
- The handover gave SSVI and its conditions from recollection; read at source each was right.
  Its "fitted" least gaps (0.00509, 0.0113, 0.0217) are the library's own fit's; QuantLib's
  fitted slices give 0.005092, 0.011299 and 0.021723, the first at `k` = 0.49 where the
  library's is at 0.4975.
- The fitted market passes the calendar test as it passed the butterfly test, so D13 has no
  failure of either kind to mark without a mark mistyped on purpose. His to rule at L7.
- For the 4.5 drafting session: do not use the reference file's labels as names in running
  text; say that the put is in the argument and not in the trade, or use the cash argument;
  W1's question about `K₂ = K₁` should not suggest that the bound breaks; W2's numerical
  check should go through 2.9's own `d₁` at each expiry; the 0.0009 in his W8 is the notes'
  rounding of QuantLib's largest fit error, 0.00082 at 91 days in `golden/svi_fit.json`, and
  is not a number this experiment computes.
- The eight images in `worked/` are not byte for byte what he sent. The file store that
  carries a file from this session to his disk adds one chunk to a PNG, a content credential
  (C2PA, `caBX`, 5,758 bytes, signed by Anthropic) whose text says "Claude provided this file
  at the request of a user and may have created or modified the file contents". Read back
  from his disk, every chunk of each image he sent is there unchanged and in order, the pixel
  data included, with that one chunk added after the header. S13's nine committed images
  carry the same chunk. This session did not alter an image. The pasted text and every other
  file read back the same bytes.
- **The owner's Touchstone folder was cloned afresh on 2026-12-23 at 12:39** (its `.git` log
  begins "clone: from https://github.com/GarethCooke/Touchstone.git"), and the three files this
  session had left there uncommitted on 2026-12-19 were gone: the script, its JSON and the
  changed 4.4 script. They were put back on 2026-12-23 from this session's copies, each read
  back from his disk and compared by SHA-256. The JSON put back is the workstation's run of
  2026-12-19, the same bytes. That run could not be repeated on 2026-12-23, because the linked
  shell was not on offer; between `ef51c30` and `e34da0f` only `ROADMAP.md`, `CONSTITUTION.md`
  and `docs/briefs/` changed, so nothing the experiment reads did, and the cloud's run on
  `e34da0f` writes the cloud's earlier bytes.

**Not done**

- The `touchstone` files are on the owner's disk, uncommitted, on `main` at `e34da0f`:
  `experiments/4_5_across_expiries.py` and `.json`, `experiments/4_4_no_free_butterflies.py`
  (changed), `docs/evidence/S14/` (this file, `teaching-notes.html`, `worked-result.md`,
  `checks.md`, `worked/` with eight images and one text file); the message in
  `out/s14-commit-msg.txt`, a folder git ignores, because the linked tools may not write under
  `.git`; the ROADMAP tick his, in the same commit.
- No unaided measure of what the notes taught was taken. The check questions on the deployed
  page are where it can be.
- The owner has not confirmed the typed transcriptions against what he sent.
- Page 4.5 is not drafted. A Fable drafting session drafts it from `worked-result.md` with
  the three flags and the reading notes above, `checks.md` and the experiment, and the owner
  rules the draft. The key and feedback of the check questions come to him then. The title
  "Across expiries" is a working title, his to rule then.
- The notes' generator is not committed: the notes are evidence as built.
- S12 to S14 are now all done, which with T9 is what L7 asks of the study track for any
  batch holding 4.2, 4.4 or 4.5.

**Exact next step**

- Owner, on the workstation, `touchstone` on `main`: tick S14 in `ROADMAP.md`
  (`- ☑ S14 · 4.5 Across expiries — evidence: ` then the path `docs/evidence/S14/summary.md`
  in backticks, the word "evidence:" outside them); commit
  `experiments/4_5_across_expiries.py`, `experiments/4_5_across_expiries.json`,
  `experiments/4_4_no_free_butterflies.py`, `docs/evidence/S14/` and `ROADMAP.md` with
  `out/s14-commit-msg.txt`; push. Then tell the v2 session that S14 is closed.

**Closed, added 2026-12-26.** The owner ticked S14 and committed these files in one commit,
`b065e59`, on 2026-12-23, and pushed it to `main`. "Not done" and "Exact next step" above are
left as they were written that day. Page 4.5 has since been drafted, ruled and published
(ROADMAP, L7 and L8).
