# S10 · 256 linked regions

[Methods](../regions.md) · [Observations](observations.csv) · [Forecast scores](observations.json) · [Geological series](history.csv) · [Regional summaries](summary.csv) · [Map data](cells.csv) · [Paired residuals](residuals.csv) · [Step checks](steps.csv)

## Modern production on nine held-out reports

Each report has equal weight. Errors and interval widths are in mg C per mg chlorophyll a per hour. Lower CRPS indicates a better distributional forecast.

| Forecast | MAE | RMSE | 90% interval coverage | Mean width | CRPS |
|---|---:|---:|---:|---:|---:|
| full | 0.7560 | 0.8339 | 100.0% | 3.4907 | 0.2176 |
| median | 0.4177 | 0.4633 | 100.0% | 1.4876 | 0.2777 |
| no_light | 1.3709 | 1.4465 | 100.0% | 4.1518 | 0.2777 |
| no_scaling | 1.6575 | 1.6945 | 100.0% | 5.7090 | 0.2334 |

## Marine loss contrasts at 32 steps per day

Observed losses refer to fossil marine genera. Each modeled global fraction has only three possible raw values, 0, 0.5 or 1. Local occupancy and proportional grazer carbon changes are separate stress diagnostics. Negative losses indicate improvement relative to background.

| Event | Fossil | Global excess | Residual | Empty / 512 background | Empty / 512 event | Local excess | Biomass loss |
|---|---:|---:|---:|---:|---:|---:|---:|
| ordovician | 60% | 0.0% | +60.0% | 212 | 116 | -18.8% | -494.0% |
| devonian | 57% | 0.0% | +57.0% | 64 | 0 | -12.5% | -212.9% |
| permian | 82% | 0.0% | +82.0% | 0 | 62 | +12.1% | 93.0% |
| triassic | 53% | 0.0% | +53.0% | 166 | 246 | +15.6% | 87.1% |
| kpg | 47% | 0.0% | +47.0% | 0 | 0 | +0.0% | 79.6% |

| Excess loss | MAE against fossil fractions | Spearman ρ |
|---|---:|---:|
| Two founders | 0.598 | undefined (tied) |
| Local proxy only | 0.605 | -0.200 |

## Paired diagnostic checks

Positive gains reduce the absolute residual. Counts include every improvement, including ties for the largest reduction. Event counts require improvement at both 4 and 8 steps. The comparisons are descriptive and do not identify causes.

| Target | Alternative | Improvements | Mean gain at original resolution |
|---|---|---:|---:|
| production | median | 7/9 | +0.33832 |
| production | no_light | 0/9 | -0.61485 |
| production | no_scaling | 0/9 | -0.90149 |
| global_8 | no_light | 0/5 | +0.00000 |
| global_8 | no_migration | 0/5 | +0.00000 |
| global_8 | no_oxygen | 0/5 | +0.00000 |
| global_8 | no_scaling | 0/5 | +0.00000 |
| global_8 | no_temperature | 0/5 | +0.00000 |
| local_proxy_8 | no_light | 0/5 | +0.00000 |
| local_proxy_8 | no_migration | 0/5 | -0.00234 |
| local_proxy_8 | no_oxygen | 2/5 | +0.00391 |
| local_proxy_8 | no_scaling | 0/5 | +0.00078 |
| local_proxy_8 | no_temperature | 2/5 | -0.01641 |

## Numerical sensitivity

| Daily steps | Misses / 45 | Max mean stock shift, g C/m² | Max occupancy shift |
|---|---:|---:|---:|
| 4 → 8 | 40 | 0.0389912 | 0.0078125 |
| 8 → 16 | 33 | 0.0213053 | 0.00390625 |
| 16 → 32 | 0 | 0.0109685 | 0 |

Maximum network mean budget residual 1.41e-13 g/m². Both numeric modes produced identical regional output locally.
