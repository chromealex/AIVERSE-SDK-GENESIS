# S22 · Rock tides and planetary torque after S21

**The Enceladus orbital shortfall of S21 depends on one number.** With
the merged Saturn k₂/Q that S19 used, no conductive case is paid for,
with or without a dissipating rock core. Using the measured k₂/Q at the
Enceladus frequency, one sigma above its centre, pays for all 40
conductive S21 cases. The astrometric error at that frequency is almost
as large as the value, so this neither confirms nor rules out the S21
result.

[Physics, checks and reproduction](../core.md) · [Full grid](interior.csv) · [Torque scenarios](torque.csv)

## Planetary torque

The steady chain excess at setup for each set of k₂/Q values, with the
whole excess credited to the tested moon as in S21. The last column
counts the 40 conductive Enceladus or 20 conductive Europa cases of the
rigid interior whose tidal requirement fits inside it ([coverage](coverage.csv)).

| Chain | k₂/Q values (10⁻⁵) | Excess (GW) | Covered |
|---|---|---:|---:|
| Enceladus–Dione | merged 15.9 (S19) | 9.81 | 0/40 |
| Enceladus–Dione | merged +1σ / +2σ | 14.38 / 18.94 | 0/40 |
| Enceladus–Dione | per member, 20.70 and 16.02 | 15.70 | 0/40 |
| Enceladus–Dione | Dione −1σ / −2σ (3.30 / 0) | 23.64 / 25.70 | 12/40 |
| Enceladus–Dione | Enceladus +1σ (40.61) | 40.42 | 40/40 |
| Enceladus–Dione | Enceladus +2σ, Dione 0 | 75.14 | 40/40 |
| Io–Europa–Ganymede | 1.102 −2σ … +2σ | 40 511–87 774 | 20/20 |

The rigid Enceladus requirement is 19.78–39.38 GW. Dione sits outside the
chain mean motion, so a smaller Dione k₂/Q helps. The values are
rectangular one-sigma ranges and ignore covariance. They are not a
probability.

## A deformable, dissipating interior

Each row covers two salt inventories, two brine mixtures and four ice
viscosities at 128 cells ([summary](summary.csv)). "Closed" counts
conductive cases whose rock and radiogenic power cover the basal need.
Orbit checks use the S19 excess and the best case of the table above.

| Body | Rock μ (Pa) | Rock η (Pa s) | Valid | Rock power (GW) | Closed | Within S19 / best torque |
|---|---|---|---:|---:|---:|---:|
| Enceladus | rigid | – | 48 | 0 | 0/40 | 0 / 0 |
| Enceladus | 10⁷ | 10¹² | 48 | 6.24–6.41 | 0/40 | 0 / 0 |
| Enceladus | 10⁸ | 10¹² | 48 | 17.91–18.38 | 0/40 | 0 / 0 |
| Enceladus | 10⁹–6 × 10¹⁰ | 10¹² | 48 | 20.66–21.55 | 12/40 each | 0 / 12 |
| Enceladus | any | ≥ 10¹⁴ | 48 | ≤ 0.22 | 0/40 | 0 / 0 |
| Europa | rigid | – | 40 | 0 | 0/20 | 0 / 0 |
| Europa | 10⁷–10⁸ | 10¹²–10¹⁶ | 22 | 0.32–13 830 | 1–18/18 | all / all |
| Europa | 10⁷ | 10²⁰ | 22 | < 10⁻⁴ | 2/18 | 2 / 2 |
| Europa | 10⁸–6 × 10¹⁰ | 10²⁰ | 22–38 | ≤ 0.13 | 0 | 0 / 0 |
| Europa | 10⁹–6 × 10¹⁰ | 10¹⁶ | 30–38 | 492–1 314 | 12–20/20 | all / all |
| Europa | 10⁹–6 × 10¹⁰ | 10¹² or 10¹⁴ | 21–36 | 13 824–120 518 | 17–20 | 0–20 / 0–20 |

**Enceladus.** Rock dissipation in the grid saturates near 21.6 GW at the
lowest viscosity. It closes the basal budget for all twelve conductive
26 km cases, never for 14 or 20 km. Those twelve then ask the orbit for
20.67–21.71 GW, more than the S19 excess and the per-member central value.
An unconsolidated rock with 10⁷ Pa and 10¹² Pa s gives 6.2–6.4 GW, below
the more than 10 GW that Choblet et al. find with porous flow.

[A follow-up scan of rock viscosity](ceiling.csv), chosen after seeing the
grid, finds 36–68 GW near 10¹¹–1.8 × 10¹¹ Pa s. It was run for one ice
viscosity (10¹⁶ Pa s) and one salt case. That rock would close every shell
except the 14 km case at 10⁷ Pa, but the orbit would then have to pay
36–68 GW. The softest rocks fit inside the Enceladus +1σ excess, the
stiffer ones need about two sigma.
The scan is not part of the protocol score.

**Europa.** The Laplace chain pays for every conductive case at every
k₂/Q in the table, as in S21, so only the basal budget is in question.
A cold elastic interior (10²⁰ Pa s) changes it little. Rock at 10¹⁶ Pa s
and 1–60 GPa adds 0.49–1.31 TW and closes 12–20 of 20 conductive cases.
That is several times the radiogenic power and implies a warm, partly
yielding silicate interior. Rock at 10¹² or 10¹⁴ Pa s dissipates Io-like
power. At 10¹⁰ Pa or stiffer and 10¹⁴ Pa s it exceeds the whole chain
excess even at +2σ, so the orbit cannot sustain it. A very soft elastic
interior (10⁷ Pa) closes two 29 km cases only by flexing the ice more.

A more deformable interior also lets the ice flex more. On Europa this
heats the ice enough that more profiles invert: 22–38 of 48 remain valid,
against 40 for the rigid limit.

## Rigid limit and numerical checks

With rigid rock, all 96 S21 combinations keep their validity and convection
flags. The radial model differs from the S21 membrane by up to 6.4 % in
Re(k₂) and 3.0 % in loss on Enceladus, where the 26 km shell is 10 % of
the radius, and by up to 14.6 GW in basal power on Europa. These are the
membrane's finite-thickness errors, not new physics.

The [64 and 256 cell runs](resolution.csv) of the rigid limit and two rock
interiors agree with the 128 cell grid on rejection for all 576 rows.
From 128 to 256 cells the largest change in base, ice, rock or surface
power is 0.53 % of the surface loss (3.1 GW on a Europa case with soft,
heavily dissipating rock). The energy identity holds to 2.2 × 10⁻⁹ in
every accepted and rejected run. These bounds measure numerical error,
not physical uncertainty.

## Reading the archive

`interior.csv` repeats the S21 columns and adds `rock_mu`, `rock_eta`
(0 for rigid), `rock_gw` and `identity`. `missing_gw` now subtracts rock
power as well as radiogenic power. `chain_ratio` divides the tidal
requirement (ice, rock and any positive shortfall) by the S19 excess.
`closing.csv` lists, for each conductive rigid case, how many rock
interiors close it and the one with least rock power.
