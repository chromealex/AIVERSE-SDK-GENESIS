# S6 · Absorption through gas and water

[Methods and sources](../absorption.md) · [Protocol](../../tools/reproduce/absorption/protocol.json) · [All resolutions](scan.csv) · [Convergence](convergence.csv)

The solar control is a 5772 K black body. Near and Miller use the S5 Kerr sky at r = 1.00057 and 1.0000379, respectively. All inputs are global surface means.

| Source | Total W/m² | <100 nm | UV 100–400 | PAR 400–700 | >700 nm | Outside model (%) | PAR photons/m²/s |
| --- | --- | --- | --- | --- | --- | --- | --- |
| solar | 340.25 | 1.3707e-05 | 41.432 | 124.66 | 174.16 | 51.185 | 3.4283e+20 |
| near | 334.14 | 99.11 | 198.18 | 23.752 | 13.093 | 33.58 | 6.1385e+19 |
| miller | 75618 | 74981 | 603.29 | 23.467 | 10.06 | 99.171 | 5.9914e+19 |

All wavelengths outside 100–700 nm remain unresolved. In particular, the shortwave component dominates at Miller. These results cannot give a complete underwater heat or radiation budget.

## UV energy through one metre of pure water

All columns are in W/m². The first six numerical columns sum to incident UV. Gas is the known absorption or its lower bound. Air gap and water gap retain the remaining energy where opacity is unknown. The final column also allows the missing gas opacity to be zero.

| Source | Column | Gas | Air gap | Reflected | Water | Water gap | At 1 m | Upper at 1 m |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| solar | bare | 0 | 0 | 2.976 | 0.9587 | 0 | 37.497 | 37.497 |
| solar | ozone30 | 9.975 | 0.39161 | 2.1026 | 0.16566 | 0 | 28.797 | 28.797 |
| solar | ozone300 | 14.185 | 0.39161 | 1.7986 | 0.042576 | 0 | 25.014 | 25.015 |
| solar | oxygen | 1.928 | 39.504 | 1.2011e-05 | 2.3492e-05 | 0 | 0.00036363 | 36.005 |
| solar | mixed | 14.307 | 27.125 | 2.6788e-18 | 1.0729e-17 | 0 | 7.1944e-17 | 25.013 |
| near | bare | 0 | 0 | 19.671 | 114.6 | 0 | 63.914 | 63.914 |
| near | ozone30 | 44.764 | 121.06 | 2.0524 | 3.2407 | 0 | 27.071 | 27.081 |
| near | ozone300 | 58.767 | 121.06 | 1.1913 | 0.13512 | 0 | 17.034 | 17.044 |
| near | oxygen | 74.079 | 124.1 | 8.4841e-05 | 0.00016621 | 0 | 0.0025689 | 46.375 |
| near | mixed | 111.24 | 86.948 | 4.5082e-17 | 1.8394e-16 | 0 | 1.2039e-15 | 17.014 |
| miller | bare | 0 | 0 | 66.398 | 438 | 0 | 98.888 | 98.888 |
| miller | ozone30 | 75.36 | 480.56 | 2.9528 | 6.6797 | 0 | 37.739 | 37.761 |
| miller | ozone300 | 100.13 | 480.56 | 1.4541 | 0.26005 | 0 | 20.893 | 20.914 |
| miller | oxygen | 205.99 | 397.29 | 0.00014481 | 0.00028376 | 0 | 0.0043847 | 66.46 |
| miller | mixed | 266.06 | 337.23 | 8.6738e-17 | 3.5479e-16 | 0 | 2.3146e-15 | 20.853 |

## UV at the water surface

These are upper bounds in W/m² on the air side, using the known absorbers. No atmosphere is assumed for bare. The ozone-only columns cover UVB and UVA fully.

| Source | Column | 100–280 nm | 280–315 nm | 315–400 nm | Total resolved | Total upper |
| --- | --- | --- | --- | --- | --- | --- |
| solar | bare | 7.1485 | 6.9785 | 27.305 | 41.432 | 41.432 |
| solar | ozone30 | 0.78025 | 3.5196 | 27.157 | 31.066 | 31.457 |
| solar | ozone300 | 0.39991 | 0.70439 | 26.143 | 26.856 | 27.247 |
| solar | oxygen | 5.2205 | 6.9785 | 27.305 | 0.00039913 | 39.504 |
| solar | mixed | 0.27792 | 0.70439 | 26.143 | 8.5352e-17 | 27.125 |
| near | bare | 168.17 | 11.57 | 18.442 | 198.18 | 198.18 |
| near | ozone30 | 130 | 5.1381 | 18.283 | 32.365 | 153.42 |
| near | ozone300 | 121.3 | 0.91957 | 17.202 | 18.361 | 139.42 |
| near | oxygen | 94.094 | 11.57 | 18.442 | 0.0028199 | 124.11 |
| near | mixed | 68.827 | 0.91957 | 17.202 | 1.4329e-15 | 86.948 |
| miller | bare | 564.69 | 16.104 | 22.493 | 603.29 | 603.29 |
| miller | ozone30 | 498.64 | 7.0075 | 22.285 | 47.372 | 527.93 |
| miller | ozone300 | 481.05 | 1.2318 | 20.879 | 22.607 | 503.16 |
| miller | oxygen | 358.7 | 16.104 | 22.493 | 0.0048133 | 397.29 |
| miller | mixed | 315.12 | 1.2318 | 20.879 | 2.7561e-15 | 337.23 |

## UV by depth

Direct 100–400 nm power in W/m² below the interface. A range spans resolved and maximum transfer. A ≤ sign means the resolved term is negligible relative to the upper bound. Rounded endpoints can coincide after water absorbs the uncertain short wavelengths.

| Source | Column | 0 m | 0.1 m | 1 m | 10 m | 100 m |
| --- | --- | --- | --- | --- | --- | --- |
| solar | bare | 38.456 | 38.059 | 37.497 | 34.203 | 25.19 |
| solar | ozone30 | 28.963–29.317 | 28.94–28.968 | 28.797 | 28.115 | 23.876 |
| solar | ozone300 | 25.057–25.411 | 25.052–25.081 | 25.014–25.015 | 24.661 | 21.454 |
| solar | oxygen | 0.00038712–36.685 | 0.0003847–36.413 | 0.00036363–36.005 | 0.00020711–33.595 | 7.8042e-07–25.189 |
| solar | mixed | ≤ 25.302 | ≤ 25.079 | ≤ 25.013 | ≤ 24.661 | ≤ 21.454 |
| near | bare | 178.51 | 71.369 | 63.914 | 42.742 | 20.04 |
| near | ozone30 | 30.312–137.56 | 29.763–30.98 | 27.071–27.081 | 22.178 | 17.793 |
| near | ozone300 | 17.169–124.42 | 17.148–18.365 | 17.034–17.044 | 16.69 | 14.563 |
| near | oxygen | 0.0027351–111.8 | 0.002718–51.709 | 0.0025689–46.375 | 0.0014619–36.437 | 5.47e-06–20.035 |
| near | mixed | ≤ 77.586 | ≤ 18.328 | ≤ 17.014 | ≤ 16.685 | ≤ 14.563 |
| miller | bare | 536.89 | 113.7 | 98.888 | 60.988 | 25.279 |
| miller | ozone30 | 44.419–468.02 | 43.273–45.919 | 37.739–37.761 | 28.253 | 22.131 |
| miller | ozone300 | 21.153–444.75 | 21.111–23.756 | 20.893–20.914 | 20.378 | 17.78 |
| miller | oxygen | 0.0046685–351.87 | 0.0046393–77.264 | 0.0043847–66.46 | 0.002495–49.557 | 9.326e-06–25.27 |
| miller | mixed | ≤ 296.58 | ≤ 23.683 | ≤ 20.853 | ≤ 20.369 | ≤ 17.78 |

## Visible photon flux by depth

400–700 nm photons/(m² s). Surface is just above the interface, 0 m just below. A ≤ sign gives the upper limit where data are missing. The resolved part alone can be zero even if some photons could arrive.

| Source | Column | Surface | 0 m | 0.1 m | 1 m | 10 m | 100 m |
| --- | --- | --- | --- | --- | --- | --- | --- |
| solar | bare | 3.4283e+20 | 3.1989e+20 | 3.1376e+20 | 2.686e+20 | 1.3852e+20 | 3.9432e+19 |
| solar | ozone30 | 3.4158e+20 | 3.1885e+20 | 3.1275e+20 | 2.6777e+20 | 1.3824e+20 | 3.942e+19 |
| solar | ozone300 | 3.3104e+20 | 3.0988e+20 | 3.0398e+20 | 2.6056e+20 | 1.3588e+20 | 3.9308e+19 |
| solar | oxygen | ≤ 3.4283e+20 | ≤ 3.1989e+20 | ≤ 3.1376e+20 | ≤ 2.686e+20 | ≤ 1.3852e+20 | ≤ 3.9432e+19 |
| solar | mixed | ≤ 3.3104e+20 | ≤ 3.0988e+20 | ≤ 3.0398e+20 | ≤ 2.6056e+20 | ≤ 1.3588e+20 | ≤ 3.9308e+19 |
| near | bare | 6.1385e+19 | 5.7255e+19 | 5.6507e+19 | 5.0916e+19 | 3.2694e+19 | 1.2066e+19 |
| near | ozone30 | 6.1206e+19 | 5.7106e+19 | 5.6362e+19 | 5.0793e+19 | 3.2648e+19 | 1.2063e+19 |
| near | ozone300 | 5.9687e+19 | 5.5814e+19 | 5.5096e+19 | 4.9726e+19 | 3.2243e+19 | 1.2036e+19 |
| near | oxygen | ≤ 6.1385e+19 | ≤ 5.7255e+19 | ≤ 5.6507e+19 | ≤ 5.0916e+19 | ≤ 3.2694e+19 | ≤ 1.2066e+19 |
| near | mixed | ≤ 5.9687e+19 | ≤ 5.5814e+19 | ≤ 5.5096e+19 | ≤ 4.9726e+19 | ≤ 3.2243e+19 | ≤ 1.2036e+19 |
| miller | bare | 5.9914e+19 | 5.5878e+19 | 5.5211e+19 | 5.0207e+19 | 3.342e+19 | 1.2851e+19 |
| miller | ozone30 | 5.9748e+19 | 5.574e+19 | 5.5077e+19 | 5.0093e+19 | 3.3376e+19 | 1.2848e+19 |
| miller | ozone300 | 5.8343e+19 | 5.4546e+19 | 5.3906e+19 | 4.91e+19 | 3.2988e+19 | 1.282e+19 |
| miller | oxygen | ≤ 5.9914e+19 | ≤ 5.5878e+19 | ≤ 5.5211e+19 | ≤ 5.0207e+19 | ≤ 3.342e+19 | ≤ 1.2851e+19 |
| miller | mixed | ≤ 5.8343e+19 | ≤ 5.4546e+19 | ≤ 5.3906e+19 | ≤ 4.91e+19 | ≤ 3.2988e+19 | ≤ 1.282e+19 |

## Numerical checks

Each difference uses the incident energy in its own band or incident PAR photon number as denominator. The first comparison is diagnostic only.

| Refinement | Max fraction | Limit | Outside limit | Largest change |
| --- | --- | --- | --- | --- |
| 1 → 0.5 nm | 0.00010583 | — | — | miller / ozone300 / uva / gas_w_m2 |
| 0.5 → 0.25 nm | 2.6809e-05 | 0.01 | 0 | miller / ozone300 / uva / gas_w_m2 |
| 16 → 32 nodes | 2.2553e-06 | 0.001 | 0 | solar / ozone30 / par / reflected_photons_m2_s |

These checks address numerical integration only. The gas columns, optical data, temperature and flat water surface are prescribed. No scattering, climate response, chemical evolution or biological dose is inferred.
