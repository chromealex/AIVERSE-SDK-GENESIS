# S8 · Daily light and long-run persistence

[Methods](../persistence.md) · [Frozen grid](../../tools/reproduce/persistence/protocol.json) · [Original trajectories](scan.csv) · [Additional runs](refined.csv) · [Step comparisons](steps.csv)

Each run covers **2,000 model years** of 365 local days. This is the chosen generation clock. Actual reproductive output is tracked separately. The samples are independent test patches at 1 m under an imposed 300 DU ozone column. These results cannot establish the habitability of a real planetary system.

## Prespecified grid at eight steps per day

Mean stocks cover the last 500 model years, in g C/m². The oxygen columns give the minimum over the full run and minimum during darkness, in mg/L. The last columns give the model year each grazer group fell below one animal equivalent per hectare.

| Case | Algae | 10 g | 100 g | O₂ min | Night min | Days <5 mg/L | 10 g loss | 100 g loss |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| solar | 1.3972 | 0 | 0 | 7.6968 | 7.6968 | 0 | 23.977 | 8.7473 |
| near | 1.255 | 0.20383 | 0 | 7.6972 | 7.6972 | 0 | present | 12.265 |
| miller | 1.3972 | 0 | 0 | 7.697 | 7.697 | 0 | 66.239 | 10.451 |
| steady | 1.2545 | 0.24605 | 0 | 7.9876 | no night | 0 | present | 12.598 |
| shield | 0.50974 | 1.2756 | 0 | 7.6983 | 7.6983 | 0 | present | 9.8397 |
| no_grazers | 1.2672 | 0 | 0 | 7.7009 | 7.7009 | 0 | omitted | omitted |
| single | 1.2552 | 0.11034 | 0 | 7.699 | 7.699 | 0 | present | omitted |
| low_n | 0.93198 | 0 | 0 | 7.8201 | 7.8201 | 0 | 29.867 | 7.6158 |
| low_p | 0.963 | 0 | 0 | 7.8122 | 7.8122 | 0 | 33.83 | 7.8942 |
| slow_decay | ≈0 | 0 | 0 | 7.9524 | 7.9524 | 0 | 1.8185 | 1.6558 |
| no_exchange | 1.255 | 0.20383 | 0 | 8 | 9.5733 | 0 | present | 12.265 |
| shock | 1.255 | 0.20383 | 0 | 6.9821 | 6.9821 | 0 | present | 12.265 |

## Step sensitivity

Relative changes use the finer mean with a floor of 0.001. The 5% screen applies to four long-run means and also requires matching survivor sets. Finer grids and the additional solar UV control were added after seeing the original results.

Cases outside the original step tolerance include near, steady, single, no_exchange, shock. The additional near-orbit calculations show how much the result changes with the time step.

| Case | 4 → 8 change | Mean at 16 | Mean at 32 | Mean at 64 | 32 → 64 change | Final screen |
| --- | --- | --- | --- | --- | --- | --- |
| near | 32.67% | 0.23508 | 0.25032 | 0.25784 | 2.92% | within |
| steady | 23.35% | 0.27486 | 0.28929 | 0.29652 | 2.44% | within |
| single | 60.20% | 0.14156 | 0.15675 | 0.16427 | 4.58% | within |
| no_exchange | 32.67% | 0.23508 | 0.25032 | 0.25784 | 2.92% | within |
| shock | 32.67% | 0.23508 | 0.25032 | 0.25784 | 2.92% | within |

Means and relative changes above refer to the 10 g group in g C/m². The final screen checks all four means and the survivor sets. It gives no error bound on disappearance or recovery times. The next table follows those times as the step shrinks.

| Steps/day | Near 10 g mean | Solar 10 g loss (yr) | Miller 10 g loss (yr) | Algae recovery (days) | 10 g recovery (yr) | 100 g recovery (yr) |
| --- | --- | --- | --- | --- | --- | --- |
| 4 | 0.13723 | 22.326 | 54.555 | 4.25 | 92.502 | absent |
| 8 | 0.20383 | 23.977 | 66.239 | 3.5 | 61.108 | absent |
| 16 | 0.23508 | 24.843 | 73.681 | 3.4375 | 52.475 | absent |
| 32 | 0.25032 | 25.291 | 77.983 | 3.375 | 49.069 | absent |
| 64 | 0.25784 | 25.518 | 80.297 | 3.3438 | 47.524 | absent |

The pulse transfers 90% of algae and animal carbon to detritus immediately after year 1,000. Recovery means the first sampled return to 90% of that group's pre-pulse stock. The 100 g group was already absent.

## Births and losses on the finer grid

The next table uses 64 steps/day. Births and deaths are cumulative g C/m² allocated to offspring and lost by mortality. Turnover sums offspring carbon divided by parent carbon at each step. This is a replacement measure, independent of the model clock.

| Case | Group | Born | Died | Tissue oxidized | Turnovers | Loss (yr) | Final g C/m² |
| --- | --- | --- | --- | --- | --- | --- | --- |
| solar | small | 0.30079 | 0.40079 | 0 | 22.904 | 25.518 | 0 |
| solar | large | 0.11038 | 0.21038 | 0 | 5.4858 | 8.9974 | 0 |
| near | small | 576.08 | 575.92 | 0 | 2247.1 | present | 0.25784 |
| near | large | 0.19253 | 0.29253 | 0 | 9.1721 | 12.675 | 0 |
| miller | small | 1.0259 | 1.1259 | 0 | 85.014 | 80.297 | 0 |
| miller | large | 0.14774 | 0.24774 | 0 | 7.3205 | 10.809 | 0 |
| steady | small | 662.64 | 662.44 | 0 | 2247.5 | present | 0.29652 |
| steady | large | 0.2014 | 0.3014 | 0 | 9.5096 | 12.985 | 0 |
| single | small | 367.51 | 367.44 | 0 | 2246.6 | present | 0.16426 |
| single | large | 0 | 0 | 0 | 0 | omitted | 0 |
| no_exchange | small | 576.08 | 575.92 | 0 | 2247.1 | present | 0.25784 |
| no_exchange | large | 0.19253 | 0.29253 | 0 | 9.1721 | 12.675 | 0 |
| shock | small | 568.99 | 568.83 | 6.7967e-05 | 2249.4 | present | 0.25784 |
| shock | large | 0.19253 | 0.29253 | 0 | 9.1721 | 12.675 | 0 |
| solar_shield | small | 2596.2 | 2595 | 0 | 2002.6 | present | 1.2989 |
| solar_shield | large | 0.31264 | 0.41264 | 0 | 5.2557 | 9.8608 | 0 |

## First year and post-pulse states

The first-year rows let us compare two solar runs at unchanged PAR, with and without the imposed UV response. The alternate solar run is a diagnostic. Damage is a dimensionless model variable. Oxygen is the minimum over the interval since the preceding sample.

| Case | Day | Algae | Detritus | Reducers | 10 g | 100 g | 10 g damage | O₂ min |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| solar | 1 | 1.541 | 0.34526 | 0.021315 | 0.10016 | 0.09998 | 0.096318 | 8 |
| solar | 10 | 0.75364 | 1.137 | 0.056572 | 0.099326 | 0.098541 | 0.20121 | 7.8946 |
| solar | 30 | 1.2735 | 0.14184 | 0.44358 | 0.096161 | 0.094489 | 0.20151 | 7.6875 |
| solar | 100 | 1.2158 | 0.069288 | 0.60441 | 0.09065 | 0.085292 | 0.20151 | 7.7193 |
| solar | 365 | 1.2442 | 0.068912 | 0.61899 | 0.072431 | 0.057836 | 0.20151 | 7.7352 |
| solar_shield | 1 | 1.5399 | 0.34621 | 0.021318 | 0.1003 | 0.10004 | 0 | 8 |
| solar_shield | 10 | 0.74848 | 1.138 | 0.056606 | 0.10234 | 0.099898 | 0 | 7.8943 |
| solar_shield | 30 | 1.2621 | 0.14098 | 0.443 | 0.10584 | 0.098741 | 0 | 7.6856 |
| solar_shield | 100 | 1.1782 | 0.068789 | 0.59466 | 0.12759 | 0.099884 | 0 | 7.7181 |
| solar_shield | 365 | 1.0922 | 0.068094 | 0.56577 | 0.25015 | 0.10161 | 0 | 7.7449 |
| near | 1 | 1.541 | 0.34517 | 0.021315 | 0.1002 | 0.099999 | 0.066637 | 8 |
| near | 10 | 0.75233 | 1.1371 | 0.056572 | 0.10016 | 0.098936 | 0.14707 | 7.8946 |
| near | 30 | 1.2705 | 0.14163 | 0.44337 | 0.098706 | 0.095694 | 0.14743 | 7.6873 |
| near | 100 | 1.2066 | 0.069174 | 0.60191 | 0.099421 | 0.089241 | 0.14743 | 7.7194 |
| near | 365 | 1.2174 | 0.068807 | 0.60917 | 0.1016 | 0.068195 | 0.14743 | 7.7397 |
| shock | 365000 | 1.1573 | 0.068688 | 0.58726 | 0.25784 | 0 | 0.14743 | 7.7502 |
| shock | 365001 | 0.20634 | 0.85813 | 0.66058 | 0.025647 | 0 | 0.14743 | 7.1417 |
| shock | 365010 | 1.2493 | 0.056975 | 0.72855 | 0.025525 | 0 | 0.14743 | 6.9422 |
| shock | 365030 | 1.2947 | 0.06504 | 0.67119 | 0.025614 | 0 | 0.14743 | 7.7245 |
| shock | 365100 | 1.312 | 0.068826 | 0.64821 | 0.026 | 0 | 0.14743 | 7.7221 |
| shock | 365365 | 1.3112 | 0.068876 | 0.64751 | 0.027546 | 0 | 0.14743 | 7.7221 |
| shock | 401500 | 1.1574 | 0.068688 | 0.58731 | 0.25767 | 0 | 0.14743 | 7.7222 |

The sunlight case in this experiment uses an ideal blackbody and an imposed unweighted UV response. It does not predict animal losses on Earth. The Miller calculation excludes the large unresolved shortwave input in S6. None of the runs simulates thermal balance, evolution, recolonization or individual genealogies.
