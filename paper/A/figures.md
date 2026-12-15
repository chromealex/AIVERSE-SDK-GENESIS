# Paper A: figures and their data

Every figure is written by `tools/reproduce/figures.py` (called from
`tools/reproduce/reproduce.sh`, which builds GENESIS against the pinned AIVERSE
engine and runs CTest in both numeric modes first). Names are fixed: the
manuscript includes `figures/<name>.pdf`, a `.png` sits next to it, and the data
behind it is `data/<name>.csv`. Fig. 1 is a schematic drawn by hand.

| # | name | what it shows | data comes from | CSV columns |
|---|---|---|---|---|
| 1 | fig1-pipeline | catalogue -> star/orbit -> body -> XUV/shoreline -> volatiles -> column climate -> zone -> solvents/habitats -> biosphere stage, with the reference each step is checked against | schematic (hand-drawn) | none |
| 2 | fig2-lbl-olr | column OLR vs PyRADS line by line, 85 airs; residual vs surface T, colour CO2 | `src/ExoplanetReference.h` cases through `genesis_column` | case, surface_k, co2_ppm, pressure_pa, wet, olr_model, olr_lbl |
| 3 | fig3-shortwave-teff | Bond albedo of an Earth twin at 288 K vs star Teff: clear, Earth clouds, locked deck | `genesis_exoplanet` with `surfaceAlbedo`/`locked` over Teff 2400..7200 K | star_k, albedo_clear, albedo_clouds, albedo_locked_deck |
| 4 | fig4-shoreline | escape velocity vs cumulative XUV / Earth's, fitted line s=2.0 n=2.5 q=2, 18 bodies + 2 lava worlds, leave-one-out misses | `genesis_shoreline` | body, group (jwst/solar/lava), vesc_kms, xuv_rel, pressure_bar, band_low_bar, band_high_bar, loo_right |
| 5 | fig5-hz-edges | Kopparapu 2014 runaway and max greenhouse vs Teff (lines), column edges (points) | `zone` rows of `genesis_exoplanet --validate` | star_k, k14_runaway, column_runaway, k14_maxgh, column_maxgh, twin_freeze |
| 6 | fig6-validation | every validation row: model vs reference with band, pass/known miss, by group | `genesis_exoplanet --validate` | group, check, model, reference, low, high, unit, result, source |
| 7 | fig7-verdicts | share of samples per climate and per stage for each catalogue planet | `genesis_exoplanet --uncertainty 256` | planet, kind (climate/stage), verdict, share |
| 8 | fig8-locked-clouds | locked aqua-planet albedo vs flux: model, SAM, CAM3, ExoCAM (Yang et al. 2023); fit points marked | `genesis_clouds` + literature points | source, star_k, flux_wm2, albedo, fitted |
| 9 | fig9-timelines | biosphere stage vs age per catalogue planet, measured age marked | `genesis_exoplanet '{"planet":ID,"timeline":true}'` | planet, age_gyr, luminosity_sun, surface_c, pressure_pa, oxygen_permille, climate, stage, measured_age_gyr |

Numbers quoted in `main.tex` must be re-read from these CSVs before submission;
places a pending change is expected to move are marked with a blue R.
