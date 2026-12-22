# Paper B figures

Data: `tools/reproduce/PaperB.cpp` (`genesis_paperb0/1 <dir>`), drawn by
`tools/reproduce/figures_b.py`; both run by `tools/reproduce/reproduce.sh --paper B`.
Model: `src/ExoplanetBiosphere.h`; test: `tests/ExoplanetBiosphere.cpp`.

| Figure | Shows | Data file (columns) |
|---|---|---|
| fig1-waits | posterior expected wait per chance step, gated vs hard | `fig1-waits.csv` (hypothesis, step, wait_gyr: one row per posterior draw) |
| fig2-earth | Earth: P(step by age), both readings, with the record | `fig2-earth.csv` (hypothesis, age_gyr, 7 steps; empty past the window), `fig2-record.csv`, `fig2-window.csv` (onset, end, delay medians) |
| fig3-holdout | each chance step predicted from the other four vs Earth's record | `fig3-holdout.csv` (hypothesis, step, record lo/hi, median/low/high, PIT lo/hi) |
| fig4-planets | catalogue planets: P(step by comparison age), P(animals ever) | `fig4-planets.csv` (planet, hypothesis, now, window, clocks, derived_stage, step, by_now with 16/84 %, ever, date median/16/84) |
| fig5-stars | Earth twin at 0.78 S_earth (1 Gyr) around 0.1-1.2 M_sun stars | `fig5-stars.csv` (mass, teff, a, window, clocks, hypothesis, step, by_4_57, ever, median) |
| Table 2 | Earth vs the prior's slowest wait | `tab1-prior.csv` (slowest_gyr, hypothesis, ESS, share_rare, Earth animals/intelligence) |
| Table 4 | Earth under older dates of life (4.1 Ga) and oxygenic photosynthesis (3.7 Ga) | `tab2-datings.csv` (scenario, hypothesis, ESS, share_rare, 5 wait medians, Earth oxidation/complex/animals medians, intelligence by now/ever, LOO passes, twin 0.4/1.0 M_sun animals ever) |
| Table 3 | Monte Carlo spread over eight seeds | `tab3-seeds.csv` (seed, draws, paths, hypothesis, quantity, value; long format). Not part of the default run: `genesis_paperb <dir> seeds`, ~25 min on four cores |

Table 1 (the chain and Earth's record) is `biosphere::Record` in the model header.

## Catalogue sensitivity

From the repository root, export `AIVERSE_ROOT` at the engine pin and `BUILD_ROOT`
for the packaged build. Use the same architecture for CTest, the C++ targets
and Python with NumPy. In particular, mixing an Intel build with an ARM
interpreter on macOS can change the reference mesh bytes.

```sh
bash tools/reproduce/reproduce.sh --paper B --tests all
bash tools/reproduce/sensitivity_b.sh
cmp "$BUILD_ROOT/sensitivity0.csv" paper/B/data/sensitivity.csv
```

The second command compiles `SensitivityB.cpp` against the package in both
numeric modes, compares the results byte for byte and checks all 30 baseline
rows against figure 4. To refresh after reviewing differences, copy
`$BUILD_ROOT/sensitivity0.csv` to `paper/B/data/sensitivity.csv`.
The supplementary file has 120 rows for 15 planets under two readings of
Earth's record. See `docs/validation.md` for the discrepancies that motivated
the experiments. The rate posterior stays fixed across all rows.

| Scenario | Change from baseline |
|---|---|
| `baseline` | Same catalogue and clocks as figure 4 |
| `without_ltt` | Hold LTT 1445 A b out of the fit and apply scale 2.24, exponent 3.25 and saturation exponent 1.5 to all planets |
| `thaw_flux`, `column_flux` | For stars below 4000 K, move an analogue inward by multiplying the orbital radius by the square root of 0.244/0.2695 or 0.244/0.2962 and derive its period again |
| `marginal_thaw` | For the same cool stars, omit increments on all three clocks where the planet is locked, CO₂ is at least 50% and the warmest patch is at most 298 K |

The orbital experiments also affect tides and irradiation history. The
25 K margin transfers a dry THAI Ben2 discrepancy to a wet planet as a
pessimistic assumption. It leaves the atmospheric lifetime unchanged.
None of these scenarios recalibrates the production model or estimates a
confidence interval. `ever` counts events by the end of the window or 20 Gyr,
whichever comes first. A zero means no events in this sample.

For the discussion in `minds.tex`, the probabilities and conditional dates
come from figure 4. The technology ceilings and fuel ratios are in
`$BUILD_ROOT/exoplanet-minds-0.txt`, written by the `exoplanet_minds_0` test.
The corresponding test in mode 1 and the parity test check the second build.
