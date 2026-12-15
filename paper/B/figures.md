# Paper B figures

Data: `tools/reproduce/PaperB.cpp` (`genesis_paperb0/1 <dir>`), drawn by
`tools/reproduce/figures_b.py`; both run by `tools/reproduce/reproduce.sh --paper B`.
Model: `src/ExoplanetBiosphere.h`; test: `tests/ExoplanetBiosphere.cpp`.

| Figure | Shows | Data file (columns) |
|---|---|---|
| fig1-waits | posterior expected wait per chance step, gated vs hard | `fig1-waits.csv` (hypothesis, step, wait_gyr: one row per posterior draw) |
| fig2-earth | Earth: P(step by age), both readings, with the record | `fig2-earth.csv` (hypothesis, age_gyr, 7 steps; empty past the window), `fig2-record.csv`, `fig2-window.csv` (onset, end, delay medians) |
| fig3-holdout | each chance step predicted from the other four vs Earth's record | `fig3-holdout.csv` (hypothesis, step, record lo/hi, median/low/high, PIT lo/hi) |
| fig4-planets | catalogue planets: P(step by measured age), P(animals ever) | `fig4-planets.csv` (planet, hypothesis, now, window, clocks, derived_stage, step, by_now with 16/84 %, ever, date median/16/84) |
| fig5-stars | Earth twin at 0.78 S_earth (1 Gyr) around 0.1-1.2 M_sun stars | `fig5-stars.csv` (mass, teff, a, window, clocks, hypothesis, step, by_4_57, ever, median) |
| Table 2 | Earth vs the prior's slowest wait | `tab1-prior.csv` (slowest_gyr, hypothesis, ESS, share_rare, Earth animals/intelligence) |

Table 1 (the chain and Earth's record) is `biosphere::Record` in the model header.
