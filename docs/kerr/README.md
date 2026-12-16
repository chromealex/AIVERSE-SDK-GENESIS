# S5 · Kerr survey

[Methods and sources](../kerr.md) · [Frozen grid](../../tools/reproduce/kerr/protocol.json) · [All samples](scan.csv) · [Reference checks](comparisons.csv)

## Two clocks

Circular orbits about a 10⁸ M☉ hole with 1 − a* = 1.3 × 10⁻¹⁴. The Boyer–Lindquist coordinate r is in GM/c². It does not measure local distance. The ship is a separate clock. Tides and temperatures in both rows refer to an Earth analogue.

| Orbit | r | dt/dτ | Far yr / local h | Local yr / far Gyr | Stretch / g | Φ (W/m²) | T₀ (K) | T₀.₃ (K) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Miller | 1.000037900 | 60935.2 | 6.95131 | 16410.9 | 8.022 | 302471 | 1075 | 982.9 |
| Ship | 5.000000000 | 1.43188 | 0.000163345 | 6.9838e+08 | 0.04956 | 3.9548e-05 | 3.634 | 3.324 |

One hour at Miller corresponds to 6.951 Julian years at infinity or 4.855 years on the control orbit. The billion-year columns extrapolate fixed rates. They predict neither orbit lifetimes nor transit times.

## Published controls

A, B and C use the computed marginally stable orbits at the three published spin deficits. The radius comparison uses r − 1. The tidal mass comparison uses the paper's approximate radius.

| Case | Quantity | Model | Reference | Error | Limit | Within |
| --- | --- | --- | --- | --- | --- | --- |
| A | isco_minus_one | 0.000869557 | 0.0009 | 3.38% | 5% | yes |
| A | incident_w_m2 | 574.474 | 589 | 2.47% | 10% | yes |
| B | isco_minus_one | 0.000564901 | 0.00057 | 0.89% | 5% | yes |
| B | incident_w_m2 | 1361.31 | 1366 | 0.34% | 10% | yes |
| C | isco_minus_one | 0.000412277 | 0.00042 | 1.84% | 5% | yes |
| C | incident_w_m2 | 2555.88 | 2611 | 2.11% | 10% | yes |
| Miller | incident_w_m2 | 302471 | 420000 | 27.98% | 10% | no |
| Miller | far_years_per_local_hour | 6.95131 | 7 | 0.70% | 2% | yes |
| Bakala | mass_solar_at_roche_radius_one | 1.63528e+08 | 1.63e+08 | 0.32% | 5% | yes |

## Radius scan

5,616 samples include sub-ISCO positions with blank output and the marginal ISCO. The stable count is per mass. The next column counts stable samples within the paper's incident flux bracket 589–2611 W/m². The final four columns also require stretching below surface gravity.

| 1 − a* | ISCO | Stable | In bracket | 1e+06 M☉ | 1e+08 M☉ | 1.63e+08 M☉ | 1e+09 M☉ |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 6.000000000 | 5 | 0 | 0 | 0 | 0 | 0 |
| 0.1 | 2.320883042 | 15 | 0 | 0 | 0 | 0 | 0 |
| 0.002 | 1.236970655 | 27 | 0 | 0 | 0 | 0 | 0 |
| 1e-06 | 1.016095438 | 45 | 0 | 0 | 0 | 0 | 0 |
| 1.64e-10 | 1.000869557 | 75 | 0 | 0 | 0 | 0 | 0 |
| 4.5e-11 | 1.000564901 | 108 | 32 | 0 | 0 | 0 | 32 |
| 1.75e-11 | 1.000412277 | 125 | 49 | 0 | 0 | 0 | 49 |
| 1e-12 | 1.000158762 | 134 | 50 | 0 | 0 | 0 | 50 |
| 1.3e-14 | 1.000037326 | 145 | 50 | 0 | 0 | 0 | 50 |

**181 samples pass the three screens.** The grid is nonuniform. Counts are neither probabilities nor continuous boundaries.

| Mass (M☉) | 1 − a* | Smallest sampled r | Largest sampled r | T₀ span (K) | Local yr / far Gyr |
| --- | --- | --- | --- | --- | --- |
| 1e+09 | 4.5e-11 | 1.000570000 | 1.000850000 | 226.88–277.09 | 2.4675e+05–3.6798e+05 |
| 1e+09 | 1.75e-11 | 1.000420000 | 1.000850000 | 226.87–322.8 | 1.8183e+05–3.68e+05 |
| 1e+09 | 1e-12 | 1.000410000 | 1.000850000 | 226.87–326.69 | 1.7752e+05–3.6801e+05 |
| 1e+09 | 1.3e-14 | 1.000410000 | 1.000850000 | 226.87–326.69 | 1.7752e+05–3.6801e+05 |

## Spectrum above the atmosphere

Surface means, before reflection or attenuation. Φ is four times the surface mean. The photon count alone says nothing about usable light at the ground.

| Orbit | Φ/4 (W/m²) | <100 nm (W/m²) | 100–400 nm (W/m²) | 400–700 nm (photons/m²/s) | Peak sky T (K) |
| --- | --- | --- | --- | --- | --- |
| Miller | 75618 | 74981 | 603.29 | 5.9914e+19 | 7.4748e+05 |
| Ship | 9.887e-06 | 0 | 0 | 0 | 6.2534 |
| A | 143.62 | 14.925 | 96.859 | 5.0562e+19 | 32577 |
| B | 340.33 | 102.66 | 200.74 | 6.1574e+19 | 50147 |
| C | 638.97 | 306.96 | 292.83 | 6.6823e+19 | 68712 |

No accretion emission, stellar background, atmosphere, internal heat, fluid disruption, evolution or biology is modeled. These diagnostics cannot establish habitability.
