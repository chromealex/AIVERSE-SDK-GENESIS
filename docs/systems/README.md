# S11 · From stellar forcing to local light

[Methods and CLI](../systems.md) · [Grid cells](map.csv) · [Time series](series.csv) · [Stars](stars.csv) · [Ages](ages.csv) · [Diagnostics](scan.csv)

![Annual illumination, UV, PAR and peak shadow for all three cases](surface.svg)

## Spatial and tidal forcing

Top-of-atmosphere means in W/m². S10b averages ten years with a massless target. S11 integrates a massive rotating target for one year. Its F/4 reference uses quiet stars seen from the center, with eclipses. Tidal power is target heat divided by duration.

| System | S10b F/4 | Quiet F/4 | Surface | UV | Eclipse loss | Tidal TW |
|---|---:|---:|---:|---:|---:|---:|
| solar | 340.291 | 340.291 | 340.460 | 41.458 | 0.0000 | 0.769 |
| kepler16 | 109.617 | 109.255 | 109.328 | 3.911 | 0.0874 | 3.926 |
| multi | — | 339.894 | 340.338 | 41.443 | 0.1303 | 4.310 |

## Separate weather probes

The wind pulse is delayed. Neither its presence nor the assumed dipole follows from a particular flare observation. Standoff distances use target radii.

| System | Annual extra UV, J/m² | Peak ram pressure, nPa | 31 µT minimum | 3.1 µT minimum |
|---|---:|---:|---:|
| solar | 36.025 | 5.352 | 8.116 | 3.767 |
| kepler16 | 156.169 | 18.351 | 6.609 | 3.068 |
| multi | 36.028 | 5.353 | 8.116 | 3.767 |

## 96 versus 192 steps per day

Δposition in AU, Δspin in radians per day. All other differences are fractions. PAR uses the largest cell difference divided by the finer map mean. Energy includes dissipated heat. The last error checks emitted flare energy.

| System | Δposition | Δspin | Δheat | Energy drift | Angular drift | Δflux | ΔPAR | Flare | Within |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| solar | 5.04e-08 | 6.8e-12 | 3.68e-08 | 4.19e-16 | 1.96e-15 | 2.75e-06 | 5.13e-05 | 1.84e-12 | True |
| kepler16 | 9.84e-07 | 1.3e-11 | 6.63e-07 | 4.79e-07 | 2.04e-14 | 2.41e-06 | 3.86e-05 | 4.68e-13 | True |
| multi | 5.44e-08 | 7.43e-12 | 5.61e-06 | 8.31e-14 | 3.87e-14 | 2.34e-06 | 5.04e-05 | 1.84e-12 | True |

## Diversity and transfer

Across 15,105 fresh trials in ten reports sharing 4 spatial groups, report-mean MAE was 0.602 for S11, 0.556 for S10 and 0.547 for the training median. The strict two-baseline improvement criterion was **missed**.

Paired consumer losses are background survivors minus forced survivors divided by 256. Residuals are target minus solar prediction. The solar comparison is descriptive. The other two worlds are transfer experiments.

| Forcing | Fossil fraction | S10 | Solar | Residual | Kepler-16 | Multi |
|---|---:|---:|---:|---:|---:|---:|
| ordovician | 0.60 | 0.00 | 0.2812 | +0.3187 | 0.2852 | 0.2812 |
| devonian | 0.57 | 0.00 | 0.1211 | +0.4489 | 0.1211 | 0.1211 |
| permian | 0.82 | 0.00 | 0.3633 | +0.4567 | 0.3633 | 0.3633 |
| triassic | 0.53 | 0.00 | 0.2656 | +0.2644 | 0.2656 | 0.2656 |
| kpg | 0.47 | 0.00 | 0.1367 | +0.3333 | 0.1445 | 0.1367 |

| Solar control | Five-event MAE |
|---|---:|
| S10 | 0.5980 |
| full | 0.3644 |
| fixed | 0.2311 |
| common | 0.5980 |
| no_thermal | 0.5980 |
| no_oxygen | 0.3738 |
| no_darkness | 0.3675 |
| low_floor | 0.3957 |
| high_floor | 0.3285 |

Each event is a one-year stress experiment. Species are synthetic, whereas the fossil fractions refer to marine genera. Event targets were known before design and were excluded from the simulation.

Secondary trial RMSE was 1.435 versus 1.457 for S10 and 1.855 for the median. The report-mean criterion remains primary.

[Production holdout](observations.csv) · [Model scores](observations.json) · [Residuals](diagnostics.csv) · [Solar](solar.csv) · [Kepler-16](kepler16.csv) · [Moon and giant](multi.csv)
