# S12 · Geological crises on an evolving ocean

[Methods](../geologic.md) · [Climate and erosion](../geologic-climate.md) · [Consumers](../geologic-generations.md) · [Paired losses](summary.csv) · [Raw histories](series.csv)

## Held-out modern sea surface temperature

Training selected transport 0.75 and albedo 0.30. The five-band MAE comparison **passed**. All errors are in °C. Bias is prediction minus observation. The S11 marine production MAE criterion remains missed.

| Split | Cells | Model | MAE | RMSE | Bias |
|---|---:|---|---:|---:|---:|
| train | 165 | fitted | 2.183 | 2.738 | -1.224 |
| train | 165 | default | 2.951 | 3.360 | -1.094 |
| train | 165 | median | 9.066 | 11.203 | +3.165 |
| test | 77 | fitted | 2.538 | 3.200 | -0.422 |
| test | 77 | default | 3.387 | 3.985 | -0.701 |
| test | 77 | median | 8.137 | 9.593 | +1.597 |

[All 35 training scores](grid.csv) · [Cell residuals](residuals.csv) · [Score table](scores.csv)

## Matched trials

Survivor counts are four-seed means out of 256 at the end of the source window. Loss is control minus forced survivors divided by 256. The range spans the four seeds. It does not account for uncertainty in geological conditions or model structure.

| Event | kyr | Control | Forced | Loss | Seed range | Fixed loss | Fossil fraction |
|---|---:|---:|---:|---:|---:|---:|---:|
| ordovician | 227.29 | 256.00 | 139.00 | 0.4570 | 0.4570–0.4570 | 0.6133 | 0.60 |
| devonian | 90.04 | 256.00 | 206.00 | 0.1953 | 0.1953–0.1953 | 0.2852 | 0.57 |
| permian | 87.40 | 256.00 | 103.00 | 0.5977 | 0.5977–0.5977 | 0.8125 | 0.82 |
| triassic | 374.23 | 256.00 | 146.00 | 0.4297 | 0.4297–0.4297 | 0.6445 | 0.53 |
| kpg | 121.03 | 256.00 | 163.00 | 0.3633 | 0.3633–0.3633 | 0.4727 | 0.47 |

At nominal durations the fixed model **still has lower error**. The S11 one-year MAEs were 0.3644 with evolving traits and 0.2311 with fixed traits. The same historical targets were known before design. Synthetic lineages and fossil marine genera have different definitions.

### Mean absolute deviation across the five events

| Comparison | 1 kyr | Source duration | 1 Myr |
|---|---:|---:|---:|
| full | 0.2302 | 0.1894 | 0.1886 |
| fixed | 0.1087 | 0.0846 | 0.0846 |
| no_mutation | 0.1196 | 0.1589 | 0.1589 |
| no_cost | 0.2550 | 0.2146 | 0.2144 |
| no_drift | 0.2339 | 0.1894 | 0.1886 |
| slow | 0.2269 | 0.1886 | 0.1878 |
| fast | 0.2314 | 0.1894 | 0.1886 |
| no_erosion | — | 0.1894 | — |
| no_transport | — | 0.3964 | — |

At nominal durations scaling the inheritance clock to 0.5×, 1× and 2× gave MAEs of 0.1886, 0.1894 and 0.1894. The difference is small. Freezing all inherited change also removes mutation and drift. Its lower error does not establish that the evolving version adapts too quickly. All four seeds gave the same full-model loss for each of the five nominal runs. These equal endpoints do not rule out variation in traits, response at shorter durations, or uncertainty about the forcing and mechanisms.

### Resolution and sensitivity

0 of 580 matched background runs lost every lineage. Across 30 full and fixed contrasts the largest mean loss shift from 64 to 128 blocks was 0.01172 (ordovician, long, full). 0 exceeded the 0.05 screen. The [revised drift draw](drift.csv) changed 64- or 128-block losses by up to 0.01953 (triassic, short, no_mutation).

Up to 12.70% of the time-weighted area in a nominal full run used the endpoint of the 0–40 °C range for biology and oxygen solubility. The temperature comparison used the unclipped grid. Maximum heat residual 7.90e-13 W/m². Maximum carbon residual divided by max(1 g C, intake) 5.20e-15.

## One million years under a stationary wind

The area of a magnetic obstacle is a sensitivity test. A larger area intercepts more kinetic power at fixed efficiency. The calculation cannot infer net magnetic protection.

| Host | nPa | Efficiency | Field µT | Escape kg/s | Air lost % |
|---|---:|---:|---:|---:|---:|
| solar | 1.341 | 0.0000 | 0.0 | 0.0000 | 0.000000 |
| solar | 1.341 | 0.0001 | 0.0 | 0.0547 | 0.000034 |
| solar | 1.341 | 0.0100 | 0.0 | 5.4665 | 0.003351 |
| solar | 1.341 | 1.0000 | 0.0 | 546.6482 | 0.335099 |
| solar | 1.341 | 0.0100 | 3.1 | 123.0481 | 0.075429 |
| solar | 1.341 | 0.0100 | 31.0 | 571.1385 | 0.350112 |
| solar | 0.000 | 0.0100 | 0.0 | 0.0000 | 0.000000 |
| kepler16 | 5.830 | 0.0000 | 0.0 | 0.0000 | 0.000000 |
| kepler16 | 5.830 | 0.0001 | 0.0 | 0.2377 | 0.000146 |
| kepler16 | 5.830 | 0.0100 | 0.0 | 23.7653 | 0.014568 |
| kepler16 | 5.830 | 1.0000 | 0.0 | 2376.5336 | 1.456832 |
| kepler16 | 5.830 | 0.0100 | 3.1 | 327.7672 | 0.200924 |
| kepler16 | 5.830 | 0.0100 | 31.0 | 1521.3605 | 0.932605 |
| kepler16 | 0.000 | 0.0100 | 0.0 | 0.0000 | 0.000000 |

[Power and mass budgets](wind.csv)
