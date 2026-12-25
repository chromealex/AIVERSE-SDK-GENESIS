# S13 · Volcanic carbon, impact winter and marine losses

[Methods and CLI](../crises.md) · [Ocean](../crises-ocean.md) · [Food webs](../crises-cascades.md)

**The registered comparison failed.** The background lost all 256 lines before a fair comparison was possible. The synchronized sensitivity below retains every setting, including the failed one. It cannot replace the original tests.

## Synchronized organic supply

[All pairs](retention.csv) · [Mechanism contrasts](contrasts.csv) · [Ice energy budget](winter.csv)

Each row uses four seeds. Counts refer to one million years. The signed difference in survivor counts is divided by the original 256. Empty reference communities are unscorable. O₂ is initial mean concentration in mg/L. Retained material is a fraction of exported surplus. The remaining export sinks below the receiving layer.

| Event | Retained | O₂ | Control | Forced | Loss | Fine-grid shift |
|---|---:|---:|---:|---:|---:|---:|
| toarcian | 0% | 6.14 | 248.00 | 213.00 | 0.1367 | +0.0000 |
| toarcian | 10% | 4.70 | 231.00 | 165.00 | 0.2578 | +0.0000 |
| toarcian | 25% | 2.54 | 135.75 | 77.00 | 0.2295 | -0.0010 |
| toarcian | 50% | 0.21 | 4.00 | 1.00 | 0.0117 | +0.0000 |
| toarcian | 100% | 0.00 | 0.00 | 0.00 | — | — |
| petm | 0% | 7.88 | 255.00 | 190.00 | 0.2539 | +0.0000 |
| petm | 10% | 6.44 | 247.00 | 158.00 | 0.3477 | +0.0078 |
| petm | 25% | 4.28 | 223.75 | 108.00 | 0.4521 | +0.0078 |
| petm | 50% | 0.96 | 32.25 | 14.00 | 0.0713 | +0.0000 |
| petm | 100% | 0.00 | 0.00 | 0.00 | — | — |
| kpg | 0% | 7.84 | 250.00 | 28.50 | 0.8652 | +0.0000 |
| kpg | 10% | 6.40 | 245.50 | 22.75 | 0.8701 | +0.0000 |
| kpg | 25% | 4.24 | 213.25 | 14.00 | 0.7783 | -0.0039 |
| kpg | 50% | 0.93 | 29.00 | 14.00 | 0.0586 | +0.0000 |
| kpg | 100% | 0.00 | 0.00 | 0.00 | — | — |
| combined | 0% | 7.84 | 250.00 | 28.50 | 0.8652 | +0.0000 |
| combined | 10% | 6.40 | 245.50 | 15.00 | 0.9004 | +0.0000 |
| combined | 25% | 4.24 | 213.25 | 14.00 | 0.7783 | -0.0039 |
| combined | 50% | 0.93 | 29.00 | 13.00 | 0.0625 | +0.0000 |
| combined | 100% | 0.00 | 0.00 | 0.00 | — | — |

Of 16 comparisons with surviving controls, 0 exceeded the 0.05 refinement threshold. Maximum shift 0.00781. Maximum relative organic transfer residual 2.19e-15.

## External evidence used only for scoring

The [Toarcian estimate](https://doi.org/10.1038/s41467-024-53000-2) is about 26% of marine genera. The [PETM](https://doi.org/10.1146/annurev-earth-040610-133431) is a qualitative check for smaller broad losses, with substantial deep benthic exceptions. K–Pg had already been used. The combined case is synthetic.

Quantified guilds in the [Cleveland Basin archive](https://doi.org/10.5281/zenodo.11400588) give this independent regional comparison. Geographic extent, sampling effort and taxonomy differ from the 256 synthetic lines.

| Guilds | Before | After | Early recovery | Late recovery |
|---|---:|---:|---:|---:|
| basal | 29 | 11 | 17 | 23 |
| predator | 8 | 6 | 7 | 12 |

Observed predator loss minus basal loss is -0.3707. The model comparison uses matched controls at 300 kyr. Each row below is post hoc.

| Retained | Toarcian within ±0.10 | Toarcian > PETM | Predator − basal loss | Same direction |
|---|---|---|---:|---|
| 0% | no | no | +0.4405 | no |
| 10% | yes | no | +0.6434 | no |
| 25% | yes | no | +0.5714 | no |
| 50% | no | no | — | — |
| 100% | — | — | — | — |

The ranking fails across all surviving backgrounds. Agreement with the Toarcian range in individual rows is sensitive to organic retention.

## Trophic mechanisms and recovery

For the two prespecified diagnostic fractions, the ecological comparison holds direct stress fixed and supplies predators in the control without requiring surviving prey. Primary and secondary are forced-run counts. The no-cascade column reports survivors.

| Event | Retained | Control | Forced | Primary | Secondary | No cascade | Bottlenecks | Mass back | Marker back |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| toarcian | 10% | 231.00 | 165.00 | 45.00 | 46.00 | 211.00 | 103.00 | 0.00 | 2.50 |
| toarcian | 25% | 135.75 | 77.00 | 152.00 | 27.00 | 104.00 | 186.00 | 0.00 | 1.75 |
| petm | 10% | 247.00 | 158.00 | 49.00 | 49.00 | 207.00 | 115.00 | 17.00 | 8.25 |
| petm | 25% | 223.75 | 108.00 | 114.00 | 34.00 | 142.00 | 163.00 | 14.00 | 7.25 |
| kpg | 10% | 245.50 | 22.75 | 202.25 | 31.00 | 53.75 | 241.00 | 2.00 | 2.25 |
| kpg | 25% | 213.25 | 14.00 | 222.00 | 20.00 | 34.00 | 244.00 | 2.00 | 1.25 |
| combined | 10% | 245.50 | 15.00 | 219.00 | 22.00 | 37.00 | 244.00 | 2.00 | 2.25 |
| combined | 25% | 213.25 | 14.00 | 224.00 | 18.00 | 32.00 | 244.00 | 2.00 | 1.25 |

The last two columns count living bottlenecked lines meeting their respective individual recovery criteria. The next table instead compares total biomass and founder-weighted marker diversity with a concurrent positive control. Entries are median elapsed years to the first 90% return after the trough. Mixed cases report the number of returns, excluding extinct groups and missing controls. A first crossing need not persist.

| Event | Retained | Biomass | Founder marker | Basal | Middle | Top |
|---|---:|---:|---:|---:|---:|---:|
| toarcian | 0% | 512,500.0 | 368,750.0 | 425,000.0 | absent | extinct |
| toarcian | 10% | absent | 1/4 returned | 487,500.0 | absent | no baseline |
| toarcian | 25% | absent | 1/4 returned | absent | extinct | no baseline |
| toarcian | 50% | absent | no baseline | absent | no baseline | no baseline |
| toarcian | 100% | no baseline | no baseline | no baseline | no baseline | no baseline |
| petm | 0% | absent | 3/4 returned | absent | absent | extinct |
| petm | 10% | absent | absent | absent | absent | extinct |
| petm | 25% | absent | absent | absent | extinct | no baseline |
| petm | 50% | absent | 3/4 returned | absent | no baseline | no baseline |
| petm | 100% | no baseline | no baseline | no baseline | no baseline | no baseline |
| kpg | 0% | absent | absent | absent | 0/4 returned | extinct |
| kpg | 10% | absent | absent | absent | extinct | extinct |
| kpg | 25% | absent | absent | absent | extinct | no baseline |
| kpg | 50% | absent | 86,455.1 | absent | no baseline | no baseline |
| kpg | 100% | no baseline | no baseline | no baseline | no baseline | no baseline |
| combined | 0% | absent | absent | absent | 0/4 returned | extinct |
| combined | 10% | absent | absent | absent | extinct | extinct |
| combined | 25% | absent | absent | absent | extinct | no baseline |
| combined | 50% | absent | 3/4 returned | absent | no baseline | no baseline |
| combined | 100% | no baseline | no baseline | no baseline | no baseline | no baseline |

### Combined scenario · forcing removed one component at a time

These extra diagnostic controls retain the same 66 Ma background. The entries are mean survivor counts. They were added after the retention analysis.

| Retained | Background | Carbon only | Dust only | Both |
|---|---:|---:|---:|---:|
| 10% | 245.50 | 199.00 | 22.75 | 15.00 |
| 25% | 213.25 | 134.00 | 14.00 | 14.00 |

## Impact winter · separate enthalpy test

| Steps/year | Minimum surface °C | Minimum water °C | Peak ice m | Max residual J/m² |
|---|---:|---:|---:|---:|
| 384 | -80.9018 | -1.80 | 11.085226 | 5.23e-05 |
| 768 | -80.9018 | -1.80 | 11.085224 | 6.14e-05 |

The simplified radiative law is extrapolated far outside its calibration. Mixed water stays at freezing beneath the ice. This energy check does not change the biological trajectories.

## Original lagged study · failed controls

[Forcing and ocean](lagged-profiles.csv) · [All original pairs](lagged-pairs.csv) · [Food-web checkpoints](lagged-paths.csv)

The 50 m receiver initially consumes the entire export using five-year ventilation. Oxygen reaches zero in every cell. Each subsequent step applies the preceding organic rate over a new duration, breaking exact transfer for changing light. Equal-time integration at 100% retention also fails. The zero contrasts cannot measure extinction, guild selectivity or recovery. Raw temperature below freezing is a radiative extrapolation.

| Event | Control | Forced | Peak CO₂ ppm | Min ΔT K | Max ΔT K | Min mean pH | Peak total sulfide mg S/L |
|---|---:|---:|---:|---:|---:|---:|---:|
| toarcian | 0 | 0 | 1918.8 | 0.00 | 1.66 | 6.582 | 4.214 |
| petm | 0 | 0 | 2019.5 | 0.00 | 2.76 | 6.570 | 3.454 |
| kpg | 0 | 0 | 755.2 | -68.95 | 0.00 | 6.685 | 3.280 |
| combined | 0 | 0 | 1470.8 | -68.95 | 1.66 | 6.608 | 3.391 |

For both impact cases transmission remains below 1% for 1.437 years and below 10% for 2.476 years. Those durations follow directly from the prescribed opacity.
