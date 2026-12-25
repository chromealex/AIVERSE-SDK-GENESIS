# S24 · Which moon receives Saturn’s torque?

**Measuring the common orbital expansion alone cannot determine Enceladus’s heating.**
At a migration time of 9 Gyr the two resonant orbits expand by 2.65 and
4.20 cm per year in this model. The same drift is compatible with a wide range
of heat budgets because Saturn can supply angular momentum to either moon.

[Derivation and reproduction](../migration.md) · [Study design](../../tools/reproduce/migration/protocol.json)

## How much of the torque must act directly on Enceladus?

Each interval spans the **minimum shares** across 40 conductive rigid-interior
scenarios from [S22](../core/README.md). The left endpoint covers the least
demanding member. The right endpoint covers all 40. These are scenario
thresholds, with no weighting by probability.

| Common migration time | Dione uses 0 GW | Dione uses 5 GW | Dione uses 25 GW |
|---|---:|---:|---:|
| 5 Gyr | 12.5–17.8% | 13.9–19.1% | 19.2–24.4% |
| 9 Gyr | 16.7–26.2% | 19.1–28.6% | 28.7–38.1% |
| 20 Gyr | 28.3–49.2% | 33.7–54.6% | 55.0–75.9% |

For comparison, equal Saturn k₂/Q at both frequencies gives 13.46%
in [S23](../locking/README.md). At 9 Gyr it falls below even the lowest
rigid threshold. Sending all the torque to Enceladus would cover all 40.
In the more demanding 14-row rock scan, only four cases are possible at
20 Gyr and 25 GW for Dione, even with that maximum allocation.

[Ranges and drifts](ranges.csv) · [All 810 inverse budgets](thresholds.csv)

## What do the astrometric fits add?

The [Lainey et al. table](https://arxiv.org/abs/2006.06854) used four
assumed heat rates on Enceladus. Applying the S23 equations to their
central inverse Q values gives almost the same migration time in every
column. The inferred heat allocation changes substantially.

| Imposed Enceladus heat | Implied migration time | Pair power left over | Time range with 0 GW on Dione | With 5 GW |
|---|---:|---:|---:|---:|
| 3 GW | 13.02 Gyr | 2.40 GW | 8.55–20.27 Gyr | 9.73–27.24 Gyr |
| 10 GW | 13.18 Gyr | 3.70 GW | 8.67–17.24 Gyr | 8.97–28.51 Gyr |
| 33 GW | 13.11 Gyr | 1.11 GW | 8.53–28.11 Gyr | 10.36–27.06 Gyr |
| 55 GW | 13.20 Gyr | 1.17 GW | 8.57–28.16 Gyr | 10.37–27.49 Gyr |

The remainder is a difference between the simplified model and the imposed
power. It cannot be interpreted as measured heat on Dione. With 25 GW
assigned to Dione, none of the four rectangular parameter bounds admits
a solution at any positive migration time. With 0 GW all four admit
9 Gyr. These bounds ignore covariance, hold Saturn’s k₂ fixed and use
conditional fits. They cannot establish a preferred heating rate.

[All 12 conditional checks](fits.csv) · [Inputs and assumptions](../migration.md)

The next useful constraint is an independent estimate of differential
migration or dissipation in Dione. A tighter common drift would still
leave the torque split undetermined.
