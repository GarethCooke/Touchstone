# `golden/` — committed known answers

Everything the C++ tests compare against that was produced somewhere other than this
library — and one that was: the record of the library's own fit, which the other builds of it
are held to. Ten files, ten different origins, and the difference matters when one of them
disagrees with the code.

| File | Origin | Read by | Documented in |
|---|---|---|---|
| `bs_vanilla.json` | Generated here by `generate_bs_vanilla.py` from QuantLib-Python (constitution I4: the oracle, never a dependency) | `tests/test_closed_form.cpp`, `tests/test_parity.cpp`, and from T3 `test_pde.cpp`, `test_implied_vol.cpp`, `test_bump_greeks.cpp`, `test_three_way.cpp` | [`SCHEMA.md`](SCHEMA.md) |
| `american_vanilla.json` | Generated here by `generate_american_vanilla.py` from QuantLib-Python: three lattices, and what they disagreed by | `tests/test_american.cpp` | [`AMERICAN-SCHEMA.md`](AMERICAN-SCHEMA.md) |
| `svi_slice.json` | Generated here by `generate_svi_slice.py` from QuantLib-Python's `SviSmileSection`: raw SVI slice volatilities | `tests/test_svi.cpp`; `wasm/smoke.test.mjs` | [`SVI-SCHEMA.md`](SVI-SCHEMA.md) |
| `heston_quotes_quantlib_2026-12-10.json` | Generated here by `generate_heston_quotes.py` from QuantLib-Python: a Heston model's out-of-the-money mid quotes, the market every Part 4 page fits; generated, not market data | `tests/test_svi.cpp`, for its market and its forwards, and in its suite `svi-fit` for its quotes; `wasm/smoke.test.mjs` | [`SVI-SCHEMA.md`](SVI-SCHEMA.md) |
| `svi_fit.json` | Generated here by `generate_svi_fit.py` from QuantLib-Python's `SviInterpolatedSmileSection`: QuantLib's own SVI fit of each expiry of the generated market, vega weighting off | `tests/test_svi.cpp`, suite `svi-fit`; `wasm/smoke.test.mjs` | [`SVI-SCHEMA.md`](SVI-SCHEMA.md) |
| `rng-known-answers.json` | Copied from `touchstone-learn`, where the TypeScript implementation generated it at L0 | `tests/test_rng.cpp` | [`../docs/rng.md`](../docs/rng.md) §5 |
| `paths-known-answers.json` | Generated here by `generate_paths.py`: `docs/rng.md` and the path sampling of the tutorial's `paths.ts`, which was retired at v1.1.0, transcribed into plain Python independently of the C++, checked against `rng-known-answers.json` before it writes | `tests/test_paths.cpp`; the tutorial's tests, since L5 | the generator's docstring, and the file's own `tolerance` and rule fields |
| `normal-known-answers.json` | Computed at 60 decimal digits with mpmath and rounded once; written here from the references `tests/test_normal.cpp` held in its source, so that the smoke test reads the same numbers; 23 further rows for N, at `x = -t·sqrt(2)` for `t` from −26 to 26, were computed the same way | `tests/test_normal.cpp`; `wasm/smoke.test.mjs` | the file's own `references` and `tolerance_rule` fields |
| `svi_fit_touchstone.json` | Written by this library's test executable on request (`touchstone_tests --write-fit-record=<path>`), as CI's gcc job on Linux returns it: the library's own fit of the generated market at its default settings, and the surface it joins into. Not an oracle's | `tests/test_svi.cpp`, suite `svi-fit`; `wasm/smoke.test.mjs` | [`SVI-SCHEMA.md`](SVI-SCHEMA.md) |
| `svi-known-answers.json` | Transcriptions into Python with scipy's `brentq` of the butterfly scan, the calendar scan and the join between expiries, independent of this library, with each scanned slice's wing slopes and, at each point of the join, `g` and the density formed at fifty digits from that point's total variance and derivatives; written here from the known answers `tests/test_svi.cpp` held in its source, so that the smoke test reads the same numbers. With them, the surfaces built to fail, two sets of quotes the fit refuses with the words of each refusal, and thirteen surfaces and expiries the surface refuses with the whole text of each refusal, its numbers written by Python as C's `%.17g` writes them | `tests/test_svi.cpp`; `wasm/smoke.test.mjs` | the file's own `references`, `conventions` and `tolerance_rule` fields |

A failure against the first means this library disagrees with QuantLib. A failure against the
second means it disagrees with three lattices by more than they disagree with each other —
which is a weaker statement than the first, deliberately, because an American value has no
closed form to be right about; `AMERICAN-SCHEMA.md` sets out what that file is worth and
where it can be checked against fifteen digits after all. A failure against the third means
the library's slice and QuantLib's disagree about the value of the same formula at the same
parameters, which is a fault in the evaluation and says nothing about arbitrage: the file
holds slices built to fail as well as slices that pass. A failure against the fourth means a
fit no longer reproduces the market it was given. A failure against the fifth means
the library's fit and QuantLib's, given the same quotes, land on smiles more than a basis point
of volatility apart at a quote. A failure against the sixth means the C++
and the browser would draw different numbers from the same seed, which is the one thing the
shared generator exists to prevent. A failure against the seventh means a path drawn
here and a path drawn by a demo have parted company, which is the same failure one step
further along. A failure against the eighth means `N(x)` or the density has lost accuracy,
in the module or out of it. A failure against the ninth means a build's fit of the generated
market, or the surface it joins into, is more than 10⁻⁸ in volatility from the build that wrote
the record: two builds of one library no longer agree. A failure against the tenth means a
scan's verdict, a stretch's ends, a least value or the join between expiries has moved from an
independent calculation's, in the module or out of it.

## Provenance of the RNG copy

Constitution amendment **A4** (2026-08-29) is the authority: the RNG specification and its
known-answer fixture originate in `touchstone-learn` at L0 and are copied **once** into
`touchstone` at T2, pinned to the L0 merge commit. From T2 onward `touchstone/docs/rng.md`
is the home and the site's copy is downstream. Both files were copied unchanged on
2026-08-29:

| Here | From `touchstone-learn` | SHA-256 |
|---|---|---|
| `../docs/rng.md` | `docs/rng.md` | `c0e39b7569a1cb0289be46b3638f4e250efab08c0d678be98fbb32adffdf69f6` |
| `rng-known-answers.json` | `src/demos/__fixtures__/rng-known-answers.json` | `6fe9c0a518ff1a5a5769a320e7bde4b147316deedfb58fad93043f226331fd6c` |

**Pin: `bd16b7189d535251634eaf6eb4f9ab26eb951581`** — `touchstone-learn` `main` as it stood
when L0's tollgate verdict was recorded, which is the state the copy was taken from. A4 says
"the L0 merge commit"; L0's history is linear, so there is no merge commit to name. The two
files themselves last changed at `dbd786d` ("L0 — scaffold the learn site") and neither has
been touched since, so the pin and that commit describe the same bytes. The digests above are
the check that matters either way: they were verified equal on both sides at the moment of
copying, and `cmp` reported the files identical.

The fixture is not regenerated, and no generator for it exists in either repository: the
TypeScript implementation that wrote it was retired at v1.1.0. `docs/rng.md` §5 is explicit
that replacing it is an amendment rather than maintenance — the fixture is what every build
of the generator agrees *on*, so a fixture regenerated to match a changed implementation proves
nothing. `tests/test_rng.cpp` therefore reads this file and never writes it, and checks the
metadata fields (`generator`, `seedExpansion`, `uniform`, `normal`, `spec`) before it compares
a single number, so a fixture swapped for one describing a different specification stops the
tests rather than being compared against as though it had not changed.
