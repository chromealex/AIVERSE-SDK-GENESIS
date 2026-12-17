# S21 · Can tides in the ice sustain the ocean?

**Enceladus needs more heat than the fixed S19 resonance supplies.**
Even if all of the chain's steady excess power were available to Enceladus,
the smallest nonradiogenic demand in these scenarios is 2.02 times that
amount. This tests the chosen torque and ice model. It does not show
that a real ocean must freeze.

[Physics, observations and reproduction](../shell.md) · [Full archive](budgets.csv)

![Power still required at the bottom of the ice](power.svg)

## A thermal snapshot of two moons

Each row spans two salt inventories, two brine mixtures and four viscosity
values at the finest depth resolution. Negative shortfall means radioactive
power plus the shell's own heating would be excessive. Range endpoints in
different columns can belong to different runs.

| Body | Ice (km) | Valid | Ice dissipation (GW) | Surface loss (GW) | Additional basal power (GW) |
|---|---:|---:|---:|---:|---:|
| Europa | 19 | 16/16 | 8.10–320.02 | 891.49–953.60 | 447.80–720.83 |
| Europa | 29 | 16/16 | 9.66–632.33 | 576.34–719.90 | −140.81–401.55 |
| Europa | 39 | 8/16 | 9.50–168.65 | 421.75–435.22 | 98.10–245.69 |
| Enceladus | 14 | 16/16 | 0.02–1.77 | 39.19–39.60 | 37.38–39.20 |
| Enceladus | 20 | 16/16 | 0.01–1.24 | 26.72–27.02 | 25.38–26.67 |
| Enceladus | 26 | 16/16 | 0.01–0.94 | 20.00–20.24 | 18.93–19.93 |

**Enceladus.** The 9.81 GW steady orbital allowance belongs to Enceladus
and Dione together. Supplying the whole surface loss after radiogenic
heat would require 2.02–4.01 times that power. The 20–35 GW conductive
comparison accepts 30 of 48 cases before rounding. Sixteen thin shells
exceed the upper power limit and two thick shells fall
just below the lower limit. Plume and fracture losses are excluded.

**Europa.** Six profiles give an excess at 29 km. The earlier convection
screen flags all six. At 39 km the iteration encountered an inverted
profile for eight inputs, all with the two lowest reference viscosities.
The rejected rows preserve the last trial values for diagnostics only.

## Sensitivity to convection

Of 88 valid cases, the existing stagnant-lid model flags 20 on Europa and
eight on Enceladus. Restricting the comparison to the other 60 leaves
a positive shortfall in every case. The result depends on the assumptions
of both heat transport models.

| Conductive subset | Cases | Missing power (GW) | Equivalent freezing (mm/yr) |
|---|---:|---:|---:|
| Europa | 20 | 243.78–720.83 | 0.79–2.28 |
| Enceladus | 40 | 19.20–39.20 | 2.83–5.21 |

Only 22 of those 40 Enceladus cases fall within the conductive comparison.
The speeds describe an instantaneous energy imbalance. Extrapolating them
for millions of years would ignore changes in ice geometry, heat storage,
viscosity and orbital forcing.

## Io as a separate check

Two of the [20 grid points](io.csv) satisfy both components of the
tidal response. They give 77.97 and 46.92 TW including radioactivity.
Neither meets the thermal interval of 93–117 TW.

The [exploratory inverse example](inverse.csv) shows why the miss does
not exclude the homogeneous model. The required and observed loss
intervals overlap from 0.01568 to 0.01630. At the observed central real
response, a constructed material with 13.39 GPa and 2.33 × 10¹⁵ Pa s
gives 94.83 TW. Its modulus is outside the initial grid. This example
uses the measured heat in its construction and has no predictive score.

## Reading the archive

Each of 96 parameter combinations has 64, 128 and 256 cell records.
Use `valid=1` for physics and `screen_nu=1` for the more restrictive
conductive subset. The last three status strings refer to the central,
thinner and thicker profiles. The signed `missing_gw` excludes ice
dissipation and radiogenic heat. In contrast, `chain_ratio` includes the
power spent heating the ice. All accepted profiles have a negative
local derivative of required basal power with thickness.

The three grids agree on rejection for all 96 combinations. From 128
to 256 cells the largest changes in basal requirement, ice heating and
surface loss are below 0.075, 0.088 and 0.032 GW respectively. Scaled
energy residuals are below 10⁻¹². These bounds measure numerical error
in the stated experiment. They do not bound physical uncertainty.
