# Coupled histories

The planetary scenarios end at stellar age 4570 Myr. For the moons, t = 0 represents
present-like conditions after thermal initialization. Positive times are projections.
Only t = 0 enters the moon comparisons. No observational target is assigned to m_earth.

## Water loss at 4570 Myr

Every entry gives the percentage of initial water lost. The first column uses the
archived S1 median at 100–4570 Myr. Late and full start at 100 and 10 Myr respectively.
Both disabled-process controls start at 10 Myr. All planets here use the same nominal
nitrogen background, including the Mars and Venus analogues.

| Body | S1 median (%) | Late (%) | Full (%) | No trap (%) | No photon limit (%) |
| --- | ---: | ---: | ---: | ---: | ---: |
| earth | 100 | 0.159225 | 0.160046 | 4.65493 | 0.160046 |
| venus | 100 | 7.16612 | 7.39267 | 10.2566 | 48.7576 |
| mars | 100 | 0.000113344 | 0.000113863 | 0.428712 | 0.000113863 |
| m_earth | — | 0.0576948 | 2.74231 | 17.2644 | 18.767 |

### Exposure and nominal water supply

Each row uses the full case. Doses run from 10 Myr. The mixing ratio refers to the model cold trap.

| Body | Dose by 100 Myr (J/m²) | Dose by 4570 Myr (J/m²) | Early share (%) | H₂O at 4570 Myr (ppmv) |
| --- | ---: | ---: | ---: | ---: |
| earth | 6.22054e+15 | 1.20787e+16 | 51.5 | 80.754 |
| venus | 1.18889e+16 | 2.30852e+16 | 51.5 | 28467 |
| mars | 2.69074e+15 | 5.22473e+15 | 51.5 | 0.054851 |
| m_earth | 3.38787e+15 | 4.54793e+16 | 7.449 | 1.8023 |

Earth's stratospheric entry estimate of [3.5 ppmv](https://doi.org/10.1029/2004JD005516)
is an order-of-magnitude comparison only. The model omits circulation and seasonal transport.

## Orbital projection from t = 0 to +100 Myr

Weak and strong vary the imposed torque on a locked pair. The free case omits resonant exchange.

| Case | t (Myr) | Enceladus a (km) | Dione a (km) | Enceladus e | Dione e | nE/nD | Power (GW) | Heat (J) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| locked | 0 | 238400 | 378436.4 | 0.005 | 0.002 | 2 | 16.60667 | 0 |
| locked | 1 | 238419.9 | 378468 | 0.003857172 | 0.001999958 | 2 | 9.876623 | 3.561616e+23 |
| locked | 10 | 238600.3 | 378754.3 | 0.003843088 | 0.00199958 | 2 | 9.749181 | 3.133469e+24 |
| locked | 50 | 239392.9 | 380012.6 | 0.003843088 | 0.001997923 | 2 | 9.509664 | 1.528756e+25 |
| locked | 100 | 240363.9 | 381553.9 | 0.003843088 | 0.001995902 | 2 | 9.225311 | 3.006621e+25 |
| free | 0 | 238400 | 378436.4 | 0.005 | 0.002 | 2 | 16.60667 | 0 |
| free | 1 | 238431.8 | 378466.2 | 0.001477487 | 0.001999961 | 1.999836 | 1.448622 | 1.960862e+23 |
| free | 10 | 238765.2 | 378733.4 | 2.680542e-08 | 0.001999608 | 1.997763 | 4.718483e-10 | 2.148431e+23 |
| free | 50 | 240218.8 | 379908.5 | 7.284237e-29 | 0.00199806 | 1.988877 | 3.329315e-51 | 2.148431e+23 |
| free | 100 | 241970.4 | 381349.9 | 1.762347e-53 | 0.001996169 | 1.978527 | 1.845463e-100 | 2.148431e+23 |
| weak | 0 | 238400 | 378436.4 | 0.005 | 0.002 | 2 | 16.60667 | 0 |
| weak | 1 | 238410.4 | 378453 | 0.00284197 | 0.001999978 | 2 | 5.363382 | 2.434861e+23 |
| weak | 10 | 238507 | 378606.2 | 0.002809908 | 0.001999776 | 2 | 5.227158 | 1.731185e+24 |
| weak | 50 | 238933.4 | 379283.2 | 0.002809908 | 0.001998883 | 2 | 5.15759 | 8.285357e+24 |
| weak | 100 | 239460.7 | 380120.2 | 0.002809908 | 0.001997782 | 2 | 5.073026 | 1.635636e+25 |
| strong | 0 | 238400 | 378436.4 | 0.005 | 0.002 | 2 | 16.60667 | 0 |
| strong | 1 | 238429.4 | 378483 | 0.00465603 | 0.001999938 | 2 | 14.38708 | 4.68794e+23 |
| strong | 10 | 238693.4 | 378902.1 | 0.004652205 | 0.001999385 | 2 | 14.24474 | 4.531541e+24 |
| strong | 50 | 239847.6 | 380734.4 | 0.004652205 | 0.001996975 | 2 | 13.73856 | 2.218966e+25 |
| strong | 100 | 241248.8 | 382958.6 | 0.004652205 | 0.001994069 | 2 | 13.15129 | 4.339785e+25 |

## Ice response

The S2 reference held the present eccentricity fixed. The new columns give the solid upper
layer today and after 100 Myr. Melt equivalent includes all pressures and does not establish
connectivity. The two Enceladus controls begin in the same thermal state.

| Moon | Case | S2 maintained (km) | Upper ice now (km) | Deep ice now (km) | Melt now (km) | Upper ice +100 (km) | Melt +100 (km) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| europa | forced | 3.9305 | 5.5851 | 0 | 62.27 | 5.5873 | 62.267 |
| europa | salt | 3.9305 | 5.5742 | 0 | 62.28 | 5.5764 | 62.278 |
| europa | ammonia | 3.9305 | 5.5687 | 0 | 62.286 | 5.5709 | 62.284 |
| europa | stiff | 3.9305 | 5.5851 | 0 | 62.27 | 5.5873 | 62.267 |
| europa | conductive | 3.9305 | 5.5851 | 0 | 62.27 | 5.5873 | 62.267 |
| enceladus | locked | 30.52 | 40.343 | 0 | 49.811 | 90.155 | 0 |
| enceladus | free | 30.52 | 40.343 | 0 | 49.811 | 90.155 | 0 |
| enceladus | salt | 30.52 | 40.188 | 0 | 49.966 | 89.238 | 0.91627 |
| enceladus | ammonia | 30.52 | 40.106 | 0 | 50.048 | 86.37 | 3.7842 |
| enceladus | stiff | 30.52 | 40.343 | 0 | 49.811 | 61.381 | 28.774 |
| enceladus | conductive | 30.52 | 40.343 | 0 | 49.811 | 61.381 | 28.774 |
| titan | forced | 73.584 | 151.92 | 471.77 | 80.875 | 151.92 | 80.665 |
| titan | salt | 73.584 | 151.92 | 470.41 | 82.238 | 151.92 | 82.025 |
| titan | ammonia | 73.584 | 151.92 | 469.72 | 82.925 | 151.92 | 82.712 |
| titan | stiff | 73.584 | 140.01 | 433.99 | 130.57 | 140.08 | 129.77 |
| titan | conductive | 73.584 | 66.229 | 276.49 | 361.85 | 66.301 | 361.41 |

## Comparison to observations

The six earlier comparisons reuse known estimates. The additional Enceladus interval assumes
conduction and a specific conversion from polar measurements to global mean thickness.
The two estimates remain separate. A model above a minimum has met only that necessary condition.

| Body | Reference | Scenarios grouped by outcome |
| --- | --- | --- |
| earth | [≥ 1.332e+21 kg](https://tos.org/oceanography/assets/docs/23-2_charette.pdf) | at least (full, late, no_trap, no_photo_limit) |
| mars | [≥ 11 m](https://pubmed.ncbi.nlm.nih.gov/17363628/) | at least (full, late, no_trap, no_photo_limit) |
| venus | [> 0 kg](https://doi.org/10.1029/2009GL041770) | positive (full, late, no_trap, no_photo_limit) |
| europa | [19–39 km](https://www.nature.com/articles/s41550-025-02718-0) | below (forced, salt, ammonia, stiff, conductive) |
| enceladus | [18–22 km](https://doi.org/10.1002/2016GL068634) | above (locked, free, salt, ammonia, stiff, conductive) |
| titan | [3000–4000 GW](https://www.nature.com/articles/s41586-025-09818-x) | below (forced, salt, ammonia, stiff, conductive) |
| enceladus | [25–28 km](https://doi.org/10.1126/sciadv.adx4338) | above (locked, free, salt, ammonia, stiff, conductive) |

Full tables include [atmospheric histories](early.csv), [orbital exchange](orbit.csv),
[thermal histories](ice.csv) and [individual comparisons](comparisons.csv).
