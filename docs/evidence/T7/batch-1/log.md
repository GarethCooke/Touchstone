### 2026-12-10 · claude-opus-5-5 · T7 batch 1: the generated market and the slice's reference file, with generators, verifiers, schema and CI

## Work order (P3)

**Goal.** Batch 1 of T7, Python only, from `docs/briefs/T7-batch-1-golden.md`. The orchestrating
session wrote the brief from the owner's T7 entry rulings of 2026-12-10, and it is committed
unedited (SHA-256 `ff7ce9d7…c459`). The batch produces the two committed files that batch 2's
C++ is tested against: the generated Heston market and the SVI slice reference. Each comes
with its generator, its verifier, the schema document and CI's checks. No file under
`include/`, `src/`, `tests/`, `wasm/`, `bench/` or `experiments/` changes. No pull request.

**Read first (P1):** `CONSTITUTION.md` (I4, I6, I7, I19, P5 and P7 as amended by A14, P6);
`ROADMAP.md`, "v2 — Part 4" and T7; `golden/README.md`, `SCHEMA.md`, `AMERICAN-SCHEMA.md`;
the two generators and two verifiers; the `golden` job of `ci.yml`; `T3a-design-rulings.md`,
"Standing rules".

**Steps.** Branch `m/T7` from `46183c7`; QuantLib 1.43 confirmed.

1. A: one module for what the generators share, `golden/generator_common.py`. Both existing
   generators use it, and both files regenerate byte for byte.
2. B: `generate_heston_quotes.py` → `heston_quotes_quantlib_2026-12-10.json`, and
   `verify_heston_quotes.py`.
3. C: `generate_svi_slice.py` → `svi_slice.json`, and `verify_svi_slice.py`.
4. D: what the verifiers share goes in one module, `golden/verifier_common.py`, which the two
   existing verifiers use too.
5. G: `golden/SVI-SCHEMA.md`, and `golden/README.md`'s rows and paragraph.
6. H: CI's `golden` job verifies and regenerates both new files, and uploads
   `regenerated-golden` when a regeneration differs.
7. F: commit the Windows bytes, push, take the Linux bytes from CI's artifact, and check
   section E's digests on them.

## Done

- **A.** `generator_common.py` holds the evaluation date, the day count, the calendar, the
  option types, `expiry_years`, `expiry_date`, `flat_curve`, the BSM process, the oracle
  block's shared keys, the one-row-a-line writer and the command line. The generators import
  it by name, from their own directory, so the workflow needed nothing for it. **It held on
  both platforms.** On this Windows machine, the original generators (from `HEAD`) and the
  refactored ones write identical bytes: `bs_vanilla.json` `dd8ac24f…`, `american_vanilla.json`
  `278c618b…`. Those bytes differ from the committed Linux bytes, which is the platform, so
  the two files were restored. In CI, at the first push, both "still produces the committed
  file" steps passed, and the artifact's copies of both files are identical to the committed
  ones.
- **B.** 81 quotes: 11, 16, 23 and 31 at 91, 182, 365 and 730 days. The counts, strike ranges
  and forwards are section E's, and every forward matches to the last digit on Windows too.
  The engines' largest difference is 1.05e-14 in the committed file. Black reprices every
  quote to 1.5e-14.
- **C.** 507 rows: 451 cases and 56 edge cases. QuantLib refused no slice. Volatilities run
  from 0.0083 to 2.55.
- **D.** `verifier_common.py` holds `N(x)` through `erfc`, the closed form, the
  `max(|ref|, 1)` comparison, the row checks (field set, finiteness, `expiry_years`) and the
  report. `verify_bs_vanilla.py` and `verify_american_vanilla.py` now use it, and both still
  pass. Both new verifiers were held against ten mutations, and each was caught (`outputs.txt`
  §2).
- **F.** Each new generator, run twice here, gives the same SHA-256. At the first push CI's
  `golden` job failed at the two new regenerate steps only, as expected, and uploaded
  `regenerated-golden`. **Section E's three digests match exactly** on CI's files. Both
  verifiers pass on them, and they are committed as Linux wrote them. The next run,
  48527693428 on `3342596`, passed every job: both compilers, the sanitizers, both WebAssembly
  jobs and `golden`, which uploaded nothing. In it, on Linux, the slice verifier's worst
  difference is zero and Black reprices the market to 1.26e-14.
- **G, H.** `SVI-SCHEMA.md` covers both files. The README gains its two rows and two
  sentences, and its count is now seven files. CI has the four new steps and the upload.

## Decisions (with why)

- **Two shared modules, not one.** The generators' module imports QuantLib and the verifiers
  must not, so the verifiers have their own, `verifier_common.py`. It imports neither QuantLib
  nor `generator_common`.
- **Black's formula is the shared closed form with the forward as spot and `q = r`.** This
  keeps it written once (section D). `S e^{-qT}` becomes `F e^{-rT}`, and `r − q` drops out of
  `d1`.
- **The forward is arithmetic too.** Section B.1 defines the forward as spot times a ratio of
  QuantLib's discount factors, so the file's `conventions`, the generator and `SVI-SCHEMA.md`
  say that "beside the forward", the division by `sqrt(T)` is the one piece of arithmetic on a
  QuantLib output. Without that qualifier, the brief's sentence would not be true of the
  file.
- **The file declares its tables.** `svi_slice.json` carries `strikes`,
  `edge_strike_multiples`, `slices` and `edge_slices`, so the verifier holds each block to be
  exactly their product, in order. The market file carries the ladder in `quoting_rule.strikes`,
  and `counts.by_expiry_days` keyed by the day count as a string.
- **The verifiers' tolerances.** The Black repricing is held to the file's own `black_reprice`,
  which is 1e-10. The forward tolerance (1e-14) and the re-derivation tolerance (1e-13) are
  the verifiers' own constants, as the brief states them.
- **The four new CI steps run even after an earlier failure** (`if: ${{ !cancelled() }}`),
  so one run checks both files and uploads both regenerated. Otherwise a differing slice file
  would hide the market until a second round. The existing steps are unchanged except for an
  `id` each, which the upload's condition names.
- **The market's regenerate step also checks for untracked files in `golden/`.** If the date
  constant changed, the file would be written under a new name, which `git diff` cannot see.
- **QuantLib's two guards were read in the 1.43 source**, `svismilesection.cpp`'s
  `volatilityImpl`: `sqrt(max(0, w(ln(max(K, 1e-6)/F))/T))`. The bound `b(1+|rho|) ≤ 4` was
  confirmed in `checkSviParameters` and by experiment: 4.0 is accepted, and 4.016 and 4.025
  are refused. QuantLib also refuses a slice whose least total variance is negative, so the
  zero guard can only act on rounding.
- **An extra commit, `3342596`.** `SVI-SCHEMA.md` said the slice verifier reproduces the
  committed file with a difference of zero. That was true of Windows' own bytes. On the Linux
  bytes, run here, the worst difference is 1.1e-16. The brief's commit list has no place for
  this correction, so it has its own commit.

## Not done

- No C++, and no pull request: that is batch 2.
- No `summary.md`: that is the milestone's close (A14).

## Exact next step

Batch 2 on `m/T7`: the library's slice (value and first two derivatives in `k`), the
butterfly test, the wing bound of 2 on each wing, and their C++ tests. The tests read
`svi_slice.json` at its `tolerances` and hold the derivatives to finite differences. Then
batch 2 opens the pull request.
