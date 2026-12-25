# S7 · From light to food and oxygen

[Methods and sources](../production.md) · [Input light](../absorption/README.md) · [Protocol](../../tools/reproduce/production/protocol.json) · [All scenarios](scan.csv)

These are **maintenance ceilings for hypothetical resting animals** in isolated test patches. Each depth receives the full S6 photon budget at that depth. Never add the rows or depths. The model assumes liquid water and ignores UV injury. At Miller 99.17% of power was outside the S6 transfer range. None of the counts establishes that these environments support life.

## One metre with 300 DU of ozone alone

Each pair has the same 400–700 nm photons per model day. Constant light and twice the intensity for half the day test photosynthetic saturation. These are imposed illumination schedules, independent of the planet's rotation. Nutrient capacity is 100%, body mass is 10 g, and the background oxygen sink is zero.

| Source | Light hours | PAR photons/m²/s (mean) | Gross C | Net C | Food C | Net O₂ | Food ceiling | O₂ ceiling | Joint ceiling |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| solar | 24 | 2.6056e+20 | 1.92 | 1.8 | 1.7 | 4.7999 | 106.72 | 226.38 | 106.72 |
| solar | 12 | 2.6056e+20 | 0.96 | 0.84 | 0.74 | 2.24 | 46.455 | 105.85 | 46.455 |
| near | 24 | 4.9726e+19 | 1.547 | 1.427 | 1.327 | 3.8053 | 83.303 | 179.55 | 83.303 |
| near | 12 | 4.9726e+19 | 0.93803 | 0.81803 | 0.71803 | 2.1814 | 45.075 | 103.09 | 45.075 |
| miller | 24 | 4.91e+19 | 1.5374 | 1.4174 | 1.3174 | 3.7798 | 82.704 | 178.35 | 82.704 |
| miller | 12 | 4.91e+19 | 0.93678 | 0.81678 | 0.71678 | 2.1781 | 44.997 | 102.94 | 44.997 |

Daily flows are grams of C or O₂ per m². Ceilings are individuals per m². The initial plant stock is 1 g C/m², with daily replacement of 0.1 g C/m² reserved before allocating food. The next table converts the two flows to separate ten-day equivalents.

| Source | Replacement equivalent (g C/m²) | Available food equivalent (g C/m²) | O₂ used (g/m²/day) | Final O₂ (g/m³) | Vented (g O₂/m²/year) |
| --- | --- | --- | --- | --- | --- |
| solar | 18 | 17 | 2.2666 | 8 | 924.65 |
| near | 14.27 | 13.27 | 1.7693 | 8 | 743.13 |
| miller | 14.174 | 13.174 | 1.7566 | 8 | 738.48 |

## Depth comparison

Joint ceiling per m² with constant light and the same reference assumptions. A range propagates the two PAR endpoints. A zero lower limit under incomplete oxygen opacity does not establish darkness. Depth 0 means just beneath the water surface.

| Source | Gas column | 0 m | 0.1 m | 1 m | 10 m | 100 m |
| --- | --- | --- | --- | --- | --- | --- |
| solar | bare | 106.72 | 106.72 | 106.72 | 106.24 | 71.573 |
| solar | ozone30 | 106.72 | 106.72 | 106.72 | 106.23 | 71.557 |
| solar | ozone300 | 106.72 | 106.72 | 106.72 | 106.18 | 71.406 |
| solar | oxygen | 0–106.72 | 0–106.72 | 0–106.72 | 0–106.24 | 0–71.573 |
| solar | mixed | 0–106.72 | 0–106.72 | 0–106.72 | 0–106.18 | 0–71.406 |
| near | bare | 89.534 | 88.991 | 84.408 | 61.502 | 18.02 |
| near | ozone30 | 89.427 | 88.884 | 84.296 | 61.426 | 18.012 |
| near | ozone300 | 88.474 | 87.924 | 83.303 | 60.754 | 17.944 |
| near | oxygen | 0–89.534 | 0–88.991 | 0–84.408 | 0–61.502 | 0–18.02 |
| near | mixed | 0–88.474 | 0–87.924 | 0–83.303 | 0–60.754 | 0–17.944 |
| miller | bare | 88.522 | 88.013 | 83.756 | 62.686 | 19.983 |
| miller | ozone30 | 88.418 | 87.908 | 83.649 | 62.615 | 19.975 |
| miller | ozone300 | 87.492 | 86.978 | 82.704 | 61.985 | 19.906 |
| miller | oxygen | 0–88.522 | 0–88.013 | 0–83.756 | 0–62.686 | 0–19.983 |
| miller | mixed | 0–87.492 | 0–86.978 | 0–82.704 | 0–61.985 | 0–19.906 |

## Sensitivity at one metre on the near orbit

Ozone alone at 300 DU. The last two columns give joint ceilings per m² for different resting masses. The food and oxygen columns give the individual limits for 10 g animals.

| Capacity | Light hours | Sink (g O₂/m²/day) | Food limit | O₂ limit | 10 g | 100 g |
| --- | --- | --- | --- | --- | --- | --- |
| 100% | 24 | 0 | 83.303 | 179.55 | 83.303 | 13.203 |
| 100% | 24 | 0.37 | 83.303 | 162.13 | 83.303 | 13.203 |
| 100% | 12 | 0 | 45.075 | 103.09 | 45.075 | 7.144 |
| 100% | 12 | 0.37 | 45.075 | 85.672 | 45.075 | 7.144 |
| 25% | 24 | 0 | 16.314 | 45.57 | 16.314 | 2.5856 |
| 25% | 24 | 0.37 | 16.314 | 28.149 | 16.314 | 2.5856 |
| 25% | 12 | 0 | 1.2555 | 15.453 | 1.2555 | 0.19899 |
| 25% | 12 | 0.37 | 1.2555 | 0 | 0 | 0 |

## Which resource sets the ceiling?

Of 2400 rows, 1680 have positive food-limited density, 0 have positive oxygen-limited density and 0 have a positive tie. Of 720 zero rows, 480 represent the lower light endpoint where the S6 data are incomplete. In 420 of those cases the upper endpoint supports a positive ceiling. In the other 60 the ceiling remains zero at both endpoints.

The remaining 240 zero rows have food but cannot meet the oxygen reserve for 365 days. Under quarter capacity and half-day light the additional sediment demand alone exhausts the usable oxygen budget. The separate synthetic oxygen-limited control in [the animal tests](../../tools/reproduce/production/Animals.h) is outside the grid.

Both endpoints are kept even when equal. Counts describe rows of a deliberately selected grid and cannot be interpreted as probabilities. The food ceiling assumes all available food is consumed at the specified assimilation efficiency. No population dynamics, growth, competition, diel oxygen minima or habitat suitability are inferred.
