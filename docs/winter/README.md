# S16 · Regional dust, sea ice and survival

[Methods and CLI](../winter.md) · [Heat exchange](../winter-physics.md) · [Dormancy and food](../winter-web.md)

**The Pliocene screen passed, matching the constant +2 K baseline.** The new physics adds no predictive gain there. The repeated glacial and fossil screens both failed. The complete simulated freeze and the subsequent loss of every consumer conflict with the record.

## A new comparison and two repeats

The new PRISM3 holdout uses Pliocene warming. The repeated MARGO check uses glacial cooling. Both differences are positive in the expected direction. Bias is simulated minus reconstructed. Each mean absolute error (MAE) must be at most 2 K and below zero change.

![Model and reconstructed sea surface temperature differences](climate.svg)

| Sample | Region | Bins / cells | Bins with ice | Target K | S16 K | Bias K | S16 MAE | S15 MAE | Zero MAE | Constant MAE |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| PRISM | all | 83 / 61 | 0 | 2.339 | 2.000 | -0.339 | 1.823 | 1.824 | 2.530 | 1.823 |
| PRISM | high | 14 / 12 | 0 | 4.324 | 2.000 | -2.324 | 2.989 | 2.992 | 4.411 | 2.989 |
| PRISM | lower | 69 / 49 | 0 | 1.936 | 2.000 | 0.064 | 1.587 | 1.587 | 2.149 | 1.587 |
| MARGO | all | 307 / 124 | 307 | 2.063 | 22.473 | 20.410 | 20.540 | 3.992 | 2.323 | 4.096 |
| MARGO | high | 32 / 5 | 32 | 1.225 | 0.464 | -0.762 | 2.435 | 2.489 | 2.588 | 5.034 |
| MARGO | lower | 275 / 119 | 275 | 2.099 | 23.412 | 21.313 | 21.313 | 4.056 | 2.312 | 4.056 |

At |latitude| ≥60° the Pliocene warming is underestimated by 2.32 K. Neither the modern nor +2 K solution forms ice. Uniformly raising the input by 2 K shifts every liquid temperature by 2 K in the resulting linear system. The constant control therefore ties the model to rounding accuracy. The whole-grid freeze at −6 K raises the repeated glacial MAE from 3.99 to 20.54 K.

[PRISM3 sites](prism-residuals.csv) · [Scores](prism-scores.csv) · [MARGO sites](margo-residuals.csv) · [Scores](margo-scores.csv)

### Seymour Island · repeated check

The polar comparison pools 20 synthetic basal species × 4 runs. Of 80 reference occurrences, 0 remain after forcing. The predicted loss is 100%. The local benthic record has 13/25 last appearances (52%). The signed discrepancy is +48 percentage points, outside ±15. Restricting to at least five records gives 9/20 and +55 points.

S14 gave −52 points and S15 gave +48. The runs repeat species and forcing. Synthetic area-wide loss cannot distinguish local disappearance, fossil preservation and true extinction at one Antarctic section.

[Observed ranges](fossils.csv) · [Denominators by latitude](seymour.csv) · [Model rows](latitude.csv)

## Impact response

![Local dust, transmission, water, ice and food export](dust.svg)

The first interval spans 1/24 year. Patchiness preserves global mean optical depth but increases average transmission through the less obscured cells. Reversing the pattern shifts which cells receive this light.

| Dust | Mean first transmission | First export g C m⁻² yr⁻¹ | Final export |
|---|---:|---:|---:|
| full | 0.00733238 | 0.72214 | 0.00000 |
| opposite | 0.00733238 | 0.71900 | 0.00000 |
| uniform | 0.00000728 | 0.00000 | 0.00000 |

All 88 reference networks retained at least 128 species and top consumers in both habitats at 1 Myr. The table gives means of four seeds. Loss divides the difference in counts by 256 initial species. A weaker background can lower this contrast even when no forced species survives.

| Variant | Grid | Control | Forced | Loss | Active | Links | Live g C |
|---|---:|---:|---:|---:|---:|---:|---:|
| full | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| uniform | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| opposite | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| no_feedback | 1× | 256 | 64 | 0.75 | 64 | 0 | 3.143 |
| no_currents | 1× | 230 | 0 | 0.8984 | 0 | 0 | 0 |
| no_diffusion | 1× | 183 | 0 | 0.7148 | 0 | 0 | 0 |
| no_coupling | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| no_stagger | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| no_detritus | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| no_alternative | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| no_rest | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| no_migration | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| no_regulation | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| full | 2× | 256 | 0 | 1 | 0 | 0 | 0 |
| full | 4× | 256 | 0 | 1 | 0 | 0 | 0 |
| no_feedback | 2× | 256 | 64 | 0.75 | 64 | 0 | 3.143 |
| no_feedback | 4× | 256 | 64 | 0.75 | 64 | 0 | 3.143 |
| legacy_exit | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| fixed_legacy_exit | 1× | 256 | 0 | 1 | 0 | 0 | 0 |
| fixed_no_stagger | 1× | 256 | 59 | 0.7695 | 59 | 0 | 2.922 |
| fixed_no_detritus | 1× | 256 | 64 | 0.75 | 64 | 0 | 2.509 |
| fixed_no_alternative | 1× | 256 | 64 | 0.75 | 64 | 0 | 3.143 |

The full simulation loses explicit feeding links at year 10. Removing all detrital food advances this to 6.5 years. Removing only its microbial route gives 7 years. Dormant reserves delay the first census without survivors from 44.44 to 219.47 years on the main grid. S15 lost all species by 38.91 years. Longer retention of reserves offers little protection under persistent ice.

With fixed albedo (no_feedback), surface food returns. Only basal consumers survive. Staggered release preserves 64, simultaneous release at the median threshold 58–60 and the old S15 cue none. These fixed_* combinations are diagnostics. Detritus increases biomass here. Its oxygen cost is tracked outside the ocean balance.

## Timing and resolution

First observed zeroes and lasting food return in years. A dash means not observed. Food must remain at ≥90% of concurrent control through the endpoint for at least 10 further observed years. Biomass and links miss this threshold in both regimes.

| Albedo | Grid | Active zero | Last positive | Living zero | Food return | Final ice % |
|---|---:|---:|---:|---:|---:|---:|
| full | 1× | 44.44 | 192.12 | 219.47 | — | 100 |
| full | 2× | 41.67 | 192.12 | 205.79 | — | 100 |
| full | 4× | 40.29 | 192.12 | 219.47 | — | 100 |
| no_feedback | 1× | — | — | — | 19.25 | 0 |
| no_feedback | 2× | — | — | — | 19.0 | 0 |
| no_feedback | 4× | — | — | — | 18.8125 | 0 |

After year 40 the 4× run resumes the original calendar at the next boundary. Final loss is unchanged across resolutions, passing the 0.05 test. Last detection dates stay interval-censored and the 4× series adds no late-time precision. For instance, four awakenings occur on the fine early grid in the full simulation versus zero on the base grid.

## Diagnostic · persistence of ice

Starting at age zero, cool by 6 K for 10,000 years then restore modern forcing for 10,000 years. A separate modern control starts without cooling. Both 100-year and 50-year steps give the displayed outcomes. Mean fluxes are W/m² in the last interval.

| Feedback | Phase | Water °C | Ice m | Cover % | Albedo | Absorbed | Outgoing | Basal |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 0 | modern | 16.76 | 0.00 | 0.0 | 0.30 | 238.32 | 238.32 | 0.00 |
| 0 | cooled | 11.33 | 0.46 | 12.5 | 0.30 | 238.32 | 238.57 | 0.25 |
| 0 | restored | 16.76 | 0.00 | 0.0 | 0.30 | 238.32 | 238.32 | 0.00 |
| 1 | modern | 16.76 | 0.00 | 0.0 | 0.30 | 238.32 | 238.32 | 0.00 |
| 1 | cooled | -2.03 | 27.38 | 100.0 | 0.55 | 153.21 | 155.21 | 2.00 |
| 1 | restored | -2.00 | 21.31 | 100.0 | 0.55 | 153.21 | 155.21 | 2.00 |

An ice-covered surface reflects an extra 85.11 W/m² compared with the ice-free control. This exceeds the imposed cooling term of 6 × 2.09 = 12.54 W/m². Restoring the forcing alone leaves the system on a cold branch. Fixing albedo removes this persistence. This result depends on the specified reflectivity, heat transport and linear cooling law. It provides no evidence of a globally frozen Earth at the impact.

The first background test missed the 10⁻⁸ local gas-exchange tolerance. After chemistry subdivision the largest recorded normalized errors are energy 1.05e-15, salt 0, ice 1.05e-15, ocean 1.54e-09, light quadrature 3.08e-10.

[Restart](restart.csv) · [Maps](maps.csv) · [Climate](glacial.csv) · [Physics](physics.csv) · [Census](trials.csv) · [Paths](paths.csv) · [Contrasts](contrasts.csv) · [Extinction](extinction.csv) · [Recovery](recovery.csv)
