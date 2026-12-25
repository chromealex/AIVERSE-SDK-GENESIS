# Solar System histories

All scenarios share reporting ages in Myr. Solar age and each nominal moon age are distinct clocks.
Solar forcing starts at 100 Myr. The final water budget is at 4570 Myr.
An asterisk marks follow-up calculations proposed after the first seven solar cases.
The moon models end at 4500 Myr. A liquid equivalent does not establish an ocean.

See [solar.csv](solar.csv), [ice.csv](ice.csv) and [comparisons.csv](comparisons.csv) for the numerical series, units, estimates and sources.

## Evolution across scenarios

### Remaining water, m global equivalent

| Body | Scenario | 100 Myr | 1000 Myr | 4500 Myr |
| --- | --- | ---: | ---: | ---: |
| earth | slow | 11708 | 5131.9 | 0 |
| earth | median | 11708 | 4533.8 | 0 |
| earth | fast | 11708 | 3510.5 | 0 |
| earth | sealed | 11708 | 11708 | 11708 |
| earth | steam | 11708 | 0 | 0 |
| earth | poor | 1170.8 | 0 | 0 |
| earth | rich | 1.1708e+05 | 1.0991e+05 | 1.0384e+05 |
| earth | trace \* | 11708 | 11700 | 11668 |
| earth | slow_norm \* | 11708 | 6268.4 | 1598.6 |
| earth | median_norm \* | 11708 | 4677.5 | 0 |
| earth | fast_norm \* | 11708 | 3510.5 | 0 |
| mars | slow | 4443 | 1332.2 | 0 |
| mars | median | 4443 | 1332.2 | 0 |
| mars | fast | 4443 | 1332.2 | 0 |
| mars | sealed | 4443 | 4443 | 4443 |
| mars | steam | 4443 | 0 | 0 |
| mars | poor | 444.3 | 0 | 0 |
| mars | rich | 44430 | 41319 | 31610 |
| mars | trace \* | 4443 | 4439.9 | 4427.8 |
| mars | slow_norm \* | 4443 | 1332.2 | 0 |
| mars | median_norm \* | 4443 | 1332.2 | 0 |
| mars | fast_norm \* | 4443 | 1332.2 | 0 |
| venus | slow | 10575 | 3170.8 | 0 |
| venus | median | 10575 | 3170.8 | 0 |
| venus | fast | 10575 | 3170.8 | 0 |
| venus | sealed | 10575 | 10575 | 10575 |
| venus | steam | 10575 | 0 | 0 |
| venus | poor | 1057.5 | 0 | 0 |
| venus | rich | 1.0575e+05 | 98349 | 85099 |
| venus | trace \* | 10575 | 10568 | 10539 |
| venus | slow_norm \* | 10575 | 3305.6 | 0 |
| venus | median_norm \* | 10575 | 3170.8 | 0 |
| venus | fast_norm \* | 10575 | 3170.8 | 0 |

### Conductive ice, km

| Body | Scenario | 100 Myr | 1000 Myr | 4500 Myr |
| --- | --- | ---: | ---: | ---: |
| europa | maintained | 3.1901 | 3.4769 | 3.9305 |
| europa | damped | 9.5555 | 22.577 | 67.855 |
| europa | no_tides | 14.273 | 22.577 | 67.855 |
| enceladus | maintained | 28.58 | 29.378 | 30.52 |
| enceladus | damped | 63.05 | 90.155 | 90.155 |
| enceladus | no_tides | 90.155 | 90.155 | 90.155 |
| titan | maintained | 18.692 | 27.702 | 73.584 |
| titan | damped | 20.563 | 32.921 | 121.77 |
| titan | no_tides | 21.069 | 32.921 | 121.77 |

### Forcing and cumulative exposure at Earth

Each cell lists XUV irradiance in W/m² and accumulated dose in J/m² since 100 Myr.

| Solar track | 100 Myr | 1000 Myr | 4500 Myr |
| --- | ---: | ---: | ---: |
| slow | 0.3573 / 0 | 0.0378 / 2.668e+15 | 0.008763 / 4.5e+15 |
| median | 0.7534 / 0 | 0.04243 / 4.156e+15 | 0.006561 / 5.844e+15 |
| fast | 4.771 / 0 | 0.1773 / 4.232e+16 | 0.006569 / 4.622e+16 |
| slow_norm \* | 0.2578 / 0 | 0.02689 / 1.911e+15 | 0.00619 / 3.209e+15 |
| median_norm \* | 0.7145 / 0 | 0.0402 / 3.94e+15 | 0.006215 / 5.539e+15 |
| fast_norm \* | 4.588 / 0 | 0.1703 / 4.069e+16 | 0.006306 / 4.444e+16 |

### Heat balance and sensitivity at 4500 Myr

Heating and losses in GW. Each sensitivity varies one parameter at a time.
The last four columns give ice-equivalent depths in km within the modelled layer.

| Body | Scenario | Tides | Decay | Loss | Base | 3× transport | ½ tidal factor | 2× tidal factor |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| europa | maintained | 4247.7 | 168.47 | 4416.2 | 3.9305 | 11.686 | 7.5405 | 2.0079 |
| europa | damped | 3.4806e-36 | 168.47 | 170.03 | 67.855 | 67.855 | 67.855 | 67.855 |
| europa | no_tides | 0 | 168.47 | 170.03 | 67.855 | 67.855 | 67.855 | 67.855 |
| enceladus | maintained | 16.617 | 0.21503 | 16.833 | 30.52 | 73.634 | 53.861 | 16.349 |
| enceladus | damped | 1.3616e-38 | 0.21503 | 0.21575 | 90.155 | 90.155 | 90.155 | 90.155 |
| enceladus | no_tides | 0 | 0.21503 | 0.21575 | 90.155 | 90.155 | 90.155 | 90.155 |
| titan | maintained | 295.29 | 331.17 | 642.51 | 73.584 | 154 | 92.312 | 51.865 |
| titan | damped | 2.4196e-37 | 331.17 | 370.97 | 121.77 | 154 | 121.77 | 121.77 |
| titan | no_tides | 0 | 331.17 | 370.97 | 121.77 | 154 | 121.77 | 121.77 |

## Present-day comparisons

Original scenarios and follow-ups appear separately. Spans carry no probability weights.
The tests use the CSV values before display rounding. Matching a floor is a necessary condition only.

| Body | Reference | Model span | Scenarios by result |
| --- | --- | ---: | --- |
| earth | [≥ 1.332e+21 kg](https://tos.org/oceanography/assets/docs/23-2_charette.pdf) | 0–5.2938e+22 | below (slow, median, fast, steam, poor) · at least (sealed, rich) |
| mars | [≥ 11 m](https://pubmed.ncbi.nlm.nih.gov/17363628/) | 0–31499 | below (slow, median, fast, steam, poor) · at least (sealed, rich) |
| venus | [> 0 kg](https://doi.org/10.1029/2009GL041770) | 0–3.9113e+22 | depleted (slow, median, fast, steam, poor) · positive (sealed, rich) |
| europa | [19–39 km](https://www.nature.com/articles/s41550-025-02718-0) | 3.9305–67.855 | below (maintained) · above (damped, no_tides) |
| enceladus | [18–22 km](https://doi.org/10.1002/2016GL068634) | 30.52–90.155 | above (maintained, damped, no_tides) |
| titan | [3000–4000 GW](https://www.nature.com/articles/s41586-025-09818-x) | 0–295.29 | below (maintained, damped, no_tides) |
| earth \* | [≥ 1.332e+21 kg](https://tos.org/oceanography/assets/docs/23-2_charette.pdf) | 0–5.9512e+21 | at least (trace) · below (slow_norm, median_norm, fast_norm) |
| mars \* | [≥ 11 m](https://pubmed.ncbi.nlm.nih.gov/17363628/) | 0–4427.5 | at least (trace) · below (slow_norm, median_norm, fast_norm) |
| venus \* | [> 0 kg](https://doi.org/10.1029/2009GL041770) | 0–4.8503e+21 | positive (trace) · depleted (slow_norm, median_norm, fast_norm) |

- **earth**. Ocean volume converted at 1000 kg/m3, approximate floor for total water.
- **mars**. South polar radar inventory only, approximate floor.
- **venus**. VIRTIS detects vapour at 30–40 km. Only complete depletion is tested.
- **europa**. Juno flyby footprint, pure conductive ice with no convection. Regional comparison only.
- **enceladus**. Cassini gravity, shape and libration inversion, mean shell.
- **titan**. Cassini dissipation inversion. Melt equivalent does not determine ocean connectivity.

The isotope and MAVEN estimates in the CSV are context only. They refer to different reservoirs, escape channels or epochs.
