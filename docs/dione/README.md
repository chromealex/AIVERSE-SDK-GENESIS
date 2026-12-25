# S25 · Can the orbital budget keep Dione’s ocean liquid?

In the 120 km reference case the conductive shell loses **19.13 GW**.
With 2 GW of radiogenic heat, steady balance requires **17.13 GW** of
additional power. The most permissive S24 torque box supplies at most
**14.64 GW** to Dione after Enceladus receives its imposed heat. Even
allowing any positive common migration time leaves a gap of 2.49 GW.

This is a conditional energy test. A deficit permits cooling, freezing,
a different interior or a different orbit history. It cannot establish
whether Dione has an ocean.

## What changes the answer?

| Heat imposed on Enceladus (GW) | Maximum left for Dione at 9 Gyr (GW) | Maximum over all times (GW) | Required free drift difference for 120 km (Gyr⁻¹) |
|---:|---:|---:|---:|
| 3 | 3.86 | 13.34 | 0.159 |
| 10 | 5.04 | 14.64 | 0.215 |
| 33 | 3.01 | 12.52 | 0.397 |
| 55 | 3.00 | 12.58 | 0.571 |

The nominal 9 Gyr migration time limits the available power much more
tightly. At 90 km, the higher conductive loss would require 25.24 GW
after radiogenic heating. At 150 km the requirement falls to 12.27 GW
and all four boxes admit some migration times. Only the 10 GW fit admits
20 Gyr at that thickness. The 150 km end member changes the depth of
the interface. Holding the reference 411 km core radius fixed would
leave almost no liquid layer. This sensitivity case makes no prediction
of an ocean volume or an acceptable gravity fit.

[All power intervals](windows.csv) · [Shell cases and time intervals](shells.csv)

## Model and reproducibility

Use the conductive reference in [Zannoni et al., equation 8](https://cris.unibo.it/retrieve/38d8bf72-d829-4589-9356-3fa0eed494d2/DionePaper_v2.0_iris.pdf#page=23).
The spherical shell has radius R = 561.4 km, thickness d and thermal
conductivity 651/T in SI units. Integrating between 87 K and 270 K gives
the luminosity in watts for lengths in metres.

```
L = 4π × 651 × ln(270/87) × R(R−d)/d
```

All radiogenic and tidal heat is assumed available below the shell.
Convection, heat produced inside the ice, storage and latent heat
require a different thermal calculation.

Keep the four [S24 conditional fits](../migration.md) separate. They
share observations. The independent marginal error boxes ignore covariance
and are sensitivity ranges without a probability interpretation.
The [2026 review of Saturnian astrometry](https://link.springer.com/article/10.1007/s11214-026-01275-w)
discusses the degeneracy between dissipation within Saturn and Enceladus.

Write x and y for twice the direct Saturn torques divided by the **sum**
of the moons’ circular angular momenta, in inverse Gyr. At common time t
intersect the torque box with x + y = 1/t. With S24 neutral share f₀
and slope S, the power left for Dione is S[(1−f₀)x − f₀y] − P_E.
The extrema occur at the endpoints of the intersection, or at opposite
corners without a time constraint. Discard negative powers. Blank cells
mean no solution. The Saturn-only fractional drift difference required
by the heat pair is (P_E + P_D) / [S f₀(1−f₀)]. In the locked orbit the
actual fractional drifts are equal because the resonance exchanges momentum.

[Protocol](../../tools/reproduce/dione/protocol.json) · [Calculation](../../tools/reproduce/dione/budget.py) · [Checks](../../tests/dione.py)

After [configuring S24](../migration.md), run

```sh
cmake --build "$BUILD_ROOT" --target genesis_locking0 genesis_locking1
ctest --test-dir "$BUILD_ROOT" -R '^(locking_|migration_parity|dione_parity)' --output-on-failure
python3 -B tools/reproduce/dione/budget.py docs/locking/locking.csv "$BUILD_ROOT/dione"
```

The check compares both native modes, reconstructs the torque boundaries
from masses and orbits, integrates the radial thermal resistance in 4096
cells and checks both sides of finite interval endpoints. This is an
offline calculation with no change to the runtime API.

## S26 · What happens after a deficit?

[Follow the ice boundary and core heat storage](evolution.md) through
117 conditional histories. With the strongest S25 supply and a steady
core, an initial 30.4 km ocean shrinks to 16.73 km after 4.5 Gyr. All
36 cases at the 9 Gyr migration clock reach first freeze.
