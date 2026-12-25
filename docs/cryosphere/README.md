# S15 · Sea ice, light and survival during impact winter

[Methods and CLI](../cryosphere.md) · [Ice physics](../cryosphere-ice.md) · [Consumer responses](../cryosphere-response.md)

**The new glacial test failed. The repeated Seymour comparison failed.** All synthetic consumers disappear in the main K–Pg scenario. The model overstates the polar loss. This is a failure of this experiment to reproduce the record. It does not imply a globally frozen ocean after the impact.

Before forcing, 48/48 registered and 32/32 additional reference networks retained at least 128 species with top consumers in both habitats at 1 Myr. Four seeds share the same physical forcing.

## New Last Glacial Maximum comparison

[MARGO S9](https://doi.org/10.25921/p03w-tf08) covers 23–19 thousand years before present. Cooling is modern minus glacial SST. Positive bias means too much cooling. A model must have area-weighted MAE ≤2 K and beat zero change. The imposed −6 K offset is external. The liquid comparison tests its translation into water temperature.

![Cooling and residuals at sampled cells](glacial.svg)

| Sample | Model | Mean measured K | Mean modeled K | Bias K | MAE K | RMSE K |
|---|---|---:|---:|---:|---:|---:|
| all | liquid | 2.0635 | 5.7639 | 3.7004 | 3.9917 | 4.3954 |
| all | clipped | 2.0635 | 5.7341 | 3.6706 | 3.9913 | 4.3892 |
| all | zero | 2.0635 | 0.0000 | -2.0635 | 2.3233 | 2.9949 |
| all | uniform | 2.0635 | 6.0000 | 3.9365 | 4.0958 | 4.4953 |
| high | liquid | 1.2252 | 0.2321 | -0.9931 | 2.4894 | 3.3092 |
| high | clipped | 1.2252 | 0.0000 | -1.2252 | 2.5878 | 3.3709 |
| high | zero | 1.2252 | 0.0000 | -1.2252 | 2.5878 | 3.3709 |
| high | uniform | 1.2252 | 6.0000 | 4.7748 | 5.0338 | 5.7149 |

The 307 paired grid centers fall in 124 model cells. All 32 centers at |latitude| ≥60° fall in only five cells. These 32 centers lie under modeled glacial ice, a cosine-weighted fraction of 4.09% of the sample. Ice covers 12.5% of the entire synthetic sphere. In the primary comparison the mandated −6 K offset overpredicts cooling by 3.70 K on average. The high-latitude comparison improves slightly over the old liquid floor. Overall, neither liquid model beats zero change. The 0.0004 K MAE difference between the two liquid models is negligible here.

[All scores and split steps](scores.csv) · [Individual residuals](margo-residuals.csv) · [Full climate grids](glacial.csv)

## Repeated Antarctic screen

The same [Seymour Island data and selection rule](../refugia.md) give 13/25 local benthic last appearances (52%). The primary model proxy is 20 synthetic basal species in polar anchor rows × four repeats. The 80 repeated exposures are dependent. Local last occurrences in stratigraphic bins differ from global absence at 1 Myr. Neither event nor fossil series is a new validation set here.

| Model | Polar basal control | Forced | Loss | Model minus observed |
|---|---:|---:|---:|---:|
| S14 | 80 | 80 | 0.0% | -52.0 pp |
| S15 | 80 | 0 | 100.0% | +48.0 pp |

The ±15 pp threshold is missed in both directions. S14 retained 41.25 species of all guilds on average. S15 replaces the artificial 0 °C liquid floor with salt-dependent freezing, latent heat and ice transport. It also changes ecology and light, so this comparison alone cannot attribute the reversal to ice. [Both latitude bands and proxy groups](seymour.csv).

## Light and food supply

![Winter evolution, 16 by 16 equal-area cells](winter.svg)

These are global area means. PAR is photosynthetically active radiation in 400–700 nm photons. Sub-ice gross fixation is the ice-covered contribution per unit total area. The export can fall to zero before gross production does because respiration and replacement are paid first.

| Year | Liquid °C | Ice m | Cover | PAR in /m²/s | PAR out /m²/s | Gross g C/m²/yr | Sub-ice gross | Export g C/m²/yr |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 16.86 | 0.000 | 0.0% | 3.43e+20 | 3.43e+20 | 350.352 | 0.000 | 54.010 |
| 1 | 12.41 | 0.120 | 12.5% | 6.65e+17 | 6.21e+17 | 4.144 | 0.028 | 0.000 |
| 2 | 3.48 | 0.560 | 28.3% | 1.39e+19 | 1.12e+19 | 72.874 | 0.814 | 2.895 |
| 5 | -1.94 | 6.009 | 100.0% | 2.22e+20 | 1.64e+16 | 0.109 | 0.109 | 0.000 |
| 10 | -1.95 | 7.253 | 100.0% | 3.37e+20 | 1.77e+16 | 0.118 | 0.118 | 0.000 |
| 20 | 12.26 | 1.127 | 15.5% | 3.43e+20 | 3.11e+20 | 302.992 | 6.951 | 46.546 |
| 1000000 | 16.86 | 0.000 | 0.0% | 3.43e+20 | 3.43e+20 | 350.352 | 0.000 | 54.010 |

## Survival, recovery and step sensitivity

Population counts are unique living species, including resting species. The active count requires at least one feeding population. Dormant counts are local populations out of 512. Figures are four-seed means.

| Year | Alive | Active | Dormant | Links | Live g C | Fuel g C | Cumulative wakes |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 256.0000 | 256.0000 | 0.0000 | 960.0000 | 14.4000 | 1.4400 | 0.0000 |
| 1 | 256.0000 | 128.0000 | 256.0000 | 448.0000 | 5.7052 | 0.5564 | 0.0000 |
| 2 | 242.0000 | 72.0000 | 342.0000 | 116.0000 | 3.9938 | 0.3297 | 0.0000 |
| 5 | 112.2500 | 22.0000 | 162.2500 | 52.0000 | 1.2148 | 0.0923 | 124.0000 |
| 10 | 63.7500 | 7.0000 | 94.2500 | 0.0000 | 0.5095 | 0.0487 | 124.0000 |
| 20 | 11.0000 | 11.0000 | 0.0000 | 0.0000 | 0.0146 | 0.0015 | 207.2500 |
| 1000000 | 0.0000 | 0.0000 | 0.0000 | 0.0000 | 0.0000 | 0.0000 | 207.2500 |

In the first seed, year 20 has four basal species and seven top predators but no intermediate prey. The remaining basal ranges still receive too little food at low temperatures for replacement. Top populations exhaust their remaining biomass without prey. The extinction floor is 0.1% of carrying capacity. Returning light cannot recreate globally absent species. Neither total biomass nor links sustained 90% of the matched control. [Per-seed recovery](recovery.csv).

### Transient numerical check

At the ten-year fuel boundary, a positive roundoff residue delayed some deaths. The [initial 576 checkpoints](../../tools/reproduce/cryosphere/initial.csv) retain that failure. The corrected test consumes fuel to numerical zero. The first run's year-10 values are shown separately for the two original grids. Refinements 4 and 8 subdivide the original intervals through the first endpoint past 40 years. Transfers stay on the original schedule.

| Refinement | Initial year 10 | Corrected year 10 | Year 20 | Year 20 g C | Peak ice m | Peak year | Last nonzero yr | First zero yr, seeds 1–4 |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| 1 | 95.75 | 63.75 | 11.00 | 0.01456 | 7.754 | 8.750 | 34.058 | 38.906, 38.906, 38.906, 38.906 |
| 2 | 63.00 | 63.00 | 11.00 | 0.02893 | 7.813 | 8.750 | 36.482 | 38.906, 38.906, 38.906, 38.906 |
| 4 | — | 63.00 | 11.75 | 0.03244 | 7.844 | 8.750 | 37.694 | 38.906, 38.906, 38.906, 38.906 |
| 8 | — | 64.00 | 12.00 | 0.03322 | 7.861 | 8.781 | 37.694 | 38.300, 38.300, 38.300, 38.300 |

The corrected first seed has 64, 63, 63 and 64 species at year 10 on these grids. The paired loss fraction is unchanged under bisection, within the 0.05 screen. The coarse year-20 biomass is less than half the finest value, so endpoint agreement alone overstates convergence. First-zero times are census bounds. The four equal values do not quantify uncertainty in the driver or rates.

## Paired model variants

Terminal outcomes refer to one million years. The timing column lists the earliest to latest first empty census across seeds. Empty timing means the run retains living species. The additional tests follow the observed collapse and cannot replace the registered comparison.

| Variant | Grid | Series | Control | Forced | Links | First zero yr | Transit g C | Thermal g C | Upkeep g C | Wakes |
|---|---:|---|---:|---:|---:|---|---:|---:|---:|---:|
| full | 1 | original | 256 | 0.00 | 0.00 | 38.906 | 0.00180 | 0.2060 | 0.2098 | 207.25 |
| no_drift | 1 | original | 256 | 0.00 | 0.00 | 38.906 | 0.00180 | 0.2064 | 0.2098 | 209.00 |
| transparent | 1 | original | 256 | 38.50 | 12.00 | — | 0.27298 | 195.5831 | 0.1688 | 256.00 |
| no_regulation | 1 | original | 256 | 0.00 | 0.00 | 38.906 | 0.00183 | 0.0000 | 0.2089 | 206.75 |
| no_rest | 1 | original | 256 | 0.00 | 0.00 | 38.906 | 0.00523 | 0.5620 | 0.0000 | 0.00 |
| no_migration | 1 | original | 256 | 0.00 | 0.00 | 38.906 | 0.00000 | 0.2065 | 0.2098 | 207.00 |
| no_access | 1 | original | 256 | 0.00 | 0.00 | 38.906 | 0.00002 | 0.1956 | 0.2190 | 192.00 |
| no_vent | 1 | original | 256 | 0.00 | 0.00 | 38.906 | 0.00403 | 0.1678 | 0.2034 | 204.25 |
| fixed_temperature | 1 | original | 256 | 81.25 | 0.00 | — | 0.06057 | 0.0000 | 0.1441 | 298.00 |
| no_adaptation | 1 | original | 256 | 0.00 | 0.00 | 38.906 | 0.00548 | 0.0000 | 0.0000 | 0.00 |
| full | 2 | original | 256 | 0.00 | 0.00 | 38.906 | 0.00182 | 0.2049 | 0.2086 | 211.50 |
| every_step | 2 | original | 256 | 0.00 | 0.00 | 38.906 | 0.00182 | 0.2049 | 0.2086 | 211.50 |
| full | 4 | extra | 256 | 0.00 | 0.00 | 38.906 | 0.00183 | 0.2042 | 0.2080 | 210.00 |
| full | 8 | extra | 256 | 0.00 | 0.00 | 38.300 | 0.00183 | 0.2037 | 0.2067 | 212.00 |
| thin_dust | 1 | extra | 256 | 0.00 | 0.00 | 38.906 | 0.00411 | 0.3567 | 0.0945 | 281.00 |
| thick_dust | 1 | extra | 256 | 0.00 | 0.00 | 38.906 | 0.00154 | 0.2013 | 0.2512 | 128.00 |
| short_dust | 1 | extra | 256 | 0.00 | 0.00 | 38.906 | 0.00447 | 0.3847 | 0.0718 | 317.25 |
| long_dust | 1 | extra | 256 | 0.00 | 0.00 | 38.906 | 0.00153 | 0.2069 | 0.2531 | 128.00 |
| clear_ice | 1 | extra | 256 | 0.00 | 0.00 | 38.906 | 0.00180 | 0.2059 | 0.2098 | 212.00 |
| dim_ice | 1 | extra | 256 | 0.00 | 0.00 | 38.906 | 0.00180 | 0.2061 | 0.2098 | 207.00 |

Making ice optically transparent permits 38.5 survivors on average. Freezing direct consumer temperatures at initial values yields 81.25 but no active feeding links. The latter intervention changes both thermal performance and metabolic oxygen demand. Halving or doubling dust optical depth, dust decay time or the ice attenuation coefficient one at a time leaves zero terminal survivors. These factors are perturbations, outside any fitted uncertainty model.

Each extra migration date creates a potential transfer after demography has changed the donor surplus. With the same 317 exchange dates, refining demography changes the unforced cost from 0.806392 to 0.806854 g C. Allowing all 634 exchanges increases that cost to 1.532292 g C. The fixed calendar stabilizes this comparison while the choice of dates remains influential.

| Demographic steps | Migration dates | Control transit g C | Forced transit g C |
|---:|---:|---:|---:|
| 317 | 317 | 0.806392 | 0.001799 |
| 634 | 317 | 0.806854 | 0.001818 |
| 634 | 634 | 1.532292 | 0.001821 |

Maximum scaled residuals were 1.65e-14 for ice energy, 2.64e-15 for salt, 1.01e-15 for ice mass and 6.84e-12 for ocean and organic transfer. The prescribed reservoir supplies or removes energy. There is no global coupled atmosphere–ocean energy closure.

[Physical budgets](physics.csv) · [Maps](maps.csv) · [Paths](paths.csv) · [Survival intervals](extinction.csv) · [Endpoints](trials.csv) · [Paired means](contrasts.csv).
