# S19 · Where can a dark ocean access chemical energy?

**The model keeps liquid on all four icy moons for 100 Myr.** Only
Europa and Enceladus retain direct contact with rock in the nominal
case. Neither modeled shell agrees with the independent thickness
checks. The remaining liquid on Enceladus is particularly sensitive
to the salt assumption. [Methods, sources and reproduction](../abyss.md)

![Water columns and rock contact](columns.svg)

## Conditions through time

All durations are in millions of years. Power is the final rate of
chemical energy release before any biological conversion. The test
requires liquid at rock, current hydrothermal and oxidant supply and
at least 10⁻¹⁰ W/m² averaged over the body.

| Body | Liquid | Contact | Above threshold | Longest continuous | Last power W | Carbon ceiling kg/yr |
|---|---:|---:|---:|---:|---:|---:|
| Io | 0.00 | 0.00 | 0.00 | 0.00 | 0.0 | 0.0 |
| Europa | 100.00 | 100.00 | 100.00 | 100.00 | 32,211,462.5 | 3,811,936.7 |
| Ganymede | 100.00 | 0.00 | 0.00 | 0.00 | 0.0 | 0.0 |
| Callisto | 100.00 | 0.00 | 0.00 | 0.00 | 0.0 | 0.0 |
| Enceladus | 100.00 | 100.00 | 99.95 | 99.95 | 4,762.0 | 563.5 |

The first Europa interval already meets the conditions on the 50 kyr
grid. Enceladus first qualifies at 100 kyr. The experiment ends while
both still qualify. A longer lifetime cannot be inferred. Carbon is
a hypothetical production ceiling. We do not simulate organisms here.

| Variant | Europa Myr | Enceladus Myr | Europa final MW | Enceladus final kW |
|---|---:|---:|---:|---:|
| full | 100.00 | 99.95 | 32.211 | 4.762 |
| no_resonance | 29.30 | 32.85 | 0.000 | 0.000 |
| no_torque | 18.95 | 33.05 | 0.000 | 0.000 |
| weak_tides | 100.00 | 91.00 | 32.179 | 0.000 |
| strong_tides | 100.00 | 99.95 | 32.215 | 4.791 |
| low_rock | 100.00 | 99.95 | 32.211 | 4.762 |
| high_rock | 100.00 | 99.95 | 32.211 | 4.762 |
| no_radio | 100.00 | 98.90 | 31.236 | 0.000 |
| no_pressure | 100.00 | 95.55 | 32.174 | 0.000 |
| fresh | 100.00 | 87.35 | 32.189 | 0.000 |
| salty | 100.00 | 99.95 | 32.253 | 5.539 |
| no_volcanism | 100.00 | 99.95 | 32.211 | 4.762 |
| no_hydro | 0.00 | 0.00 | 0.000 | 0.000 |
| no_exchange | 0.00 | 0.00 | 0.000 | 0.000 |
| no_radiolysis | 0.00 | 0.00 | 0.000 | 0.000 |
| slow | 99.95 | 99.85 | 3.926 | 0.481 |
| fast | 100.00 | 100.00 | 114.968 | 43.209 |
| low_donors | 100.00 | 99.95 | 11.497 | 4.762 |
| high_donors | 100.00 | 99.95 | 32.211 | 4.762 |
| low_surface | 100.00 | 99.95 | 16.106 | 2.381 |
| high_surface | 100.00 | 99.95 | 48.317 | 7.143 |

The intervals above the threshold span 0–100 Myr in these switches,
including deliberate interruptions of the reaction. They carry no probability
weights. [All endpoints](endpoints.csv) · [Time series](paths.csv)

## Energy and rock contact

At 100 Myr Europa receives 4,156.38 GW from tides and 162.92 GW from
radioactive decay, or **4,319.30 GW** in total. The [S18 comparison](s18.csv)
with fixed eccentricity gave 4,410.59 GW. Over the full horizon Europa's
tidal work is 100.29% of that S18 requirement. Enceladus receives only
45.22% of its previous tidal work. The imposed locks and torque model
permit a transfer of orbital energy but do not demonstrate permanent capture.
See the [six-body orbital budget](orbits.csv) and [equations](../abyss-orbits.md).

Europa allocates half of tidal heat to the core and mantle by assumption.
Together with decay, rock accounts for 2,241.11 GW or 51.9% of the final
power. The circulation estimate uses 224.11 GW of that same heat. Water
on rock does not establish active volcanism. None of the four nominal
wet cases crosses the magmatic threshold. With tenfold tidal dissipation,
the estimate allows an early seafloor magmatic interval on Europa of
100 or 75 kyr, depending on step, and 50 kyr on Enceladus. Removing
magmatism alone in that test leaves cumulative reaction energy unchanged
at the reported precision. Removing circulation stops the modeled pathway.

| World | Pressure at rock MPa | Upper ice km | Liquid km | Deep ice km | Salt g/kg water |
|---|---:|---:|---:|---:|---:|
| Europa | 91.3 | 4.016 | 63.838 | 0.000 | 3.73 |
| Ganymede | 1066.2 | 124.063 | 120.668 | 432.774 | 17.37 |
| Callisto | 944.2 | 135.423 | 162.742 | 393.442 | 13.29 |
| Enceladus | 11.2 | 87.655 | 2.499 | 0.000 | 35.00 |

At about 1 GPa the modeled basal ice on Ganymede and Callisto
isolates the ocean from silicate. The model excludes transport through
that barrier. Suppressing pressure effects on melting removes it. Even
with matched initial stored energy the two then qualify for about
99.9 Myr each. This artificial comparison shows sensitivity to the phase
model. It cannot establish that the real moons lack chemical transport.

**Enceladus approaches the salt limit.** The 35 g/kg cap removes
83.0% of its salt from solution into an inactive reservoir. Keeping it
all dissolved at that same liquid mass would imply about 206 g/kg, well
outside the dilute approximation. With fresh water this moon loses
liquid at about 87.4 Myr. The nominal remnant is therefore conditional.
A [direct solve without interpolation](edge.csv) gives minimum liquid
depths of 2,500.09, 2,500.24 and 2,500.32 m at 50, 25 and 12.5 kyr.
All three retain contact. Spatially resolved phase chemistry remains
a larger uncertainty than table interpolation.

## Delivery through the upper ice

The Europa surface input of 12 kg O₂/s is prescribed. Of 3.787 × 10¹⁶ kg
formed in 100 Myr, 7.439 × 10¹⁵ kg reach its ocean (19.6%) and
6.756 × 10¹⁵ kg react. At the end 2.392 kg/s reach the water.
Donors could supply 126.46 MW, but restricted oxygen delivery and competing
losses limit the reaction to 32.21 MW. Both availability and chemistry
depend on the assumed circulation and turnover. [Supply model](../abyss-vents.md)

The [path-only test](transport.csv) freezes each final environment
and restarts the chemical stores empty for 100 Myr. Only the transport
distance changes. The first row per moon uses its modeled shell.

| Body | Path km | Delivered O₂ kg/s | Reaction W | Relative power |
|---|---:|---:|---:|---:|
| Europa | 4.016 | 2.39223 | 32,212,829.8 | 1.000 |
| Europa | 19.000 | 0.6 | 8,079,368.7 | 0.251 |
| Europa | 29.000 | 0.4 | 5,386,245.8 | 0.167 |
| Europa | 39.000 | 0.3 | 4,039,684.4 | 0.125 |
| Enceladus | 87.655 | 0.000353487 | 4,759.9 | 1.000 |
| Enceladus | 14.000 | 0.00208923 | 28,132.8 | 5.910 |
| Enceladus | 20.000 | 0.00149231 | 20,094.8 | 4.222 |
| Enceladus | 26.000 | 0.00116068 | 15,629.3 | 3.284 |
| Enceladus | 25.000 | 0.00120533 | 16,230.5 | 3.410 |
| Enceladus | 27.000 | 0.00111923 | 15,071.1 | 3.166 |
| Enceladus | 29.000 | 0.00104462 | 14,066.4 | 2.955 |

These lengths diagnose the effect of uncertain transport. The study keeps
the original ice predictions and their discrepancies.

## Observational comparisons

The score uses the initial Io heat and the final ice or ocean thickness
on the other bodies. Both temporal grids give the same pass/fail results.

| Body and screen | Initial | Final | Reference | Units | Result |
|---|---:|---:|---:|---|---|
| Io · thermal | 59.424 | 57.188 | 93–117 | TW | outside |
| Europa · Juno | 33.927 | 4.016 | 19–39 | km | outside |
| Ganymede · HST_depth | 72.009 | 124.063 | 0–330 | km | inside |
| Callisto · Galileo_depth | 83.149 | 135.423 | 0–300 | km | inside |
| Callisto · Galileo_reanalysis | 83.149 | 135.423 | 10–120 | km | outside |
| Enceladus · libration | 45.077 | 87.655 | 14–26 | km | outside |
| Enceladus · Cassini_shell | 45.077 | 87.655 | 25–29 | km | outside |
| Enceladus · Cassini_water | 45.077 | 2.499 | 26–30 | km | outside |

The two broad depth bounds are necessary geometric conditions under
conducting-ocean interpretations. They do not test conductivity. Callisto
misses the narrower 2026 estimate. Present-day measurements cannot validate
a 100 Myr forecast. The shell checks are comparisons of scale with
conditional inversions. [Scores and distances](holdouts.csv)

## Numerical checks

The [refinement table](convergence.csv) covers 26 variants on five bodies
and five additional thermal grid pairs. All endpoint classes agree.
The largest change in water, contact or qualifying duration is 25 kyr,
0.025% of the horizon. The largest change in cumulative reaction energy
is 0.147% or less. Neither resolution nor the duration criterion constrains
the accuracy of short magmatic episodes or the physical priors.
