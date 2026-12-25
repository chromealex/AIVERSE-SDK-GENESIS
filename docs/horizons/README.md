# S18 · How long does liquid water persist?

**The assumed supply of orbital energy changes the answer.** With
maintained eccentricity both simulated moons have liquid at 100 Myr.
In the isolated two-body calculation their modeled water columns freeze
after about 30 Myr. The nominal ice thickness misses the observations for
both moons. [Methods, references and reproduction](../horizons.md)

## Climate scenarios

The 10th, 50th and 90th percentiles describe completed trajectories
at 100 Myr. They depend on the chosen input grid. Persistent means
liquid at the end of intervals covering more than 99% of the horizon.
The moon grid here assumes maintained forcing.

| World | Cases | Censored | Persistent | Endpoint | P10 | Median | P90 |
|---|---:|---:|---:|---|---:|---:|---:|
| earth | 27 | 0 | 27 | Surface K | 272.62 | 278.55 | 283.98 |
| snowball | 27 | 5 | 22 | Surface K | 241.67 | 262.74 | 276.22 |
| mars | 3 | 0 | 0 | Surface K | 215.42 | 215.83 | 216.14 |
| europa | 9 | 0 | 6 | Liquid km | 0.00 | 63.92 | 67.45 |
| enceladus | 9 | 0 | 6 | Liquid km | 0.00 | 59.56 | 86.69 |

Mars starts dry by construction. The experiment cannot address loss
of a martian ocean. Five snowball runs stop at 100 kPa CO₂. They bound
the number of persistent cases between 22 and 27. The open-water outcome
is more restrictive. At nominal strain, **9 of 27** snowball cases
finish with a majority of the ocean exposed, all at the largest ash flux.
The other 13 completed cases retain majority ice. No conclusions about
the final cover of the five censored cases follow.

![Effect of ash, outgassing and weathering](forcing.svg)

[All endpoints and trajectories](planets.csv) · [Ranges at both resolutions](uncertainty.csv)

## Carbon and ice

At nominal inputs the initially open Earth ends at 278.55 K and 104 Pa
CO₂. The snowball ends with 149 m of ice and only 0.045% exposed water.
It retains a large liquid reservoir below the ice. Conditioning the
silicate sink on open area assumes that exposure of land follows
exposure of water. The model has no map of continents.

| Snowball variant | End Myr | CO₂ Pa | Surface K | Ice m | Exposed % |
|---|---:|---:|---:|---:|---:|
| full | 100.00 | 54820.6 | 262.65 | 149.46 | 0.0445 |
| no_source | 0.07 limit | 1.0 | 239.10 | 448.71 | 0.0050 |
| no_weather | 33.77 limit | 100000.0 | 267.35 | 1.54 | 8.8993 |
| no_recycle | 100.00 | 1835.5 | 253.83 | 366.41 | 0.0074 |
| no_floor | 35.04 limit | 100000.0 | 267.35 | 1.54 | 8.8993 |
| fixed_gas | 100.00 | 68007.8 | 245.07 | 564.93 | 0.0031 |
| no_ash | 100.00 | 69865.2 | 243.27 | 596.14 | 0.0028 |
| no_leads | 100.00 | 55728.1 | 262.70 | 178.76 | 0.0000 |
| no_ash_or_leads | 100.00 | 70133.1 | 243.28 | 604.06 | 0.0000 |
| low_strain | 100.00 | 55649.5 | 262.69 | 176.27 | 0.0032 |
| high_strain | 100.00 | 186.1 | 274.18 | 0.00 | 100.0000 |

At 1/yr strain the opening of more than half the ocean persists from
about 2.50 Myr. The nominal strain is 0.1/yr. At 10 g ash/m²/yr with nominal
strain and carbon inputs the coarse grid first showed this opening at
its first 50 kyr output. An independent [1,000-year run](pulse.csv)
placed it at 17, 17 and 16.92 years on annual, quarterly and monthly
steps respectively. At year 1000 the open area was about 94%, but the
water was still near its saline freezing point. This rapid response
depends on continuous deposition and prescribed optical properties.

The first refinement from 50 to 25 kyr [missed the 5% timing test](convergence.csv)
in two source-off cases. The time to the 1 Pa calculation limit fell
from 39.44 to 34.73 kyr on Earth and 67.63 to 63.81 kyr on the snowball.
[Smaller steps](timing.csv) down to 12.21 yr gave 24.70 and 58.98 kyr.
The limit records the end of the model's pressure range.

## Tidal energy

| World | Nominal ice km | Liquid km | Maintained work / initial eccentricity energy | First frozen census without pumping, Myr |
|---|---:|---:|---:|---:|
| Europa | 3.94 | 63.92 | 36.53 | 29.825 |
| Enceladus | 30.59 | 59.56 | 244.00 | 31.100 |

These census times use 25 kyr steps. Both moons freeze completely in the
active column by 100 Myr without pumping. The prescribed eccentricity
requires external replenishment. The two limits omit resonant evolution.
The measured ice properties cannot tell us which future trajectory will
occur. [Maintained](moons.csv) · [Isolated](isolated.csv)

### Where does Europa's heat come from?

| Time, Myr | Tidal GW | Radioactive decay GW | Total GW | Global input W/m² |
|---|---:|---:|---:|---:|
| 0 | 4,247.677 | 168.469 | 4,416.146 | 0.1443 |
| 100 | 4,247.677 | 162.914 | 4,410.592 | 0.1441 |

The table gives instantaneous inputs at the start and end. The energy
solver uses the mean radioactive power over each interval. Both inputs
share one budget. At the start the modeled shell loses about 1,157 GW,
less than the incoming power, so ice melts. By 100 Myr the loss nearly
balances the input. The large tidal term follows from the imposed
eccentricity and dissipation factor of 0.01. The thin shell compared
with Juno is a reason for caution about this estimate.

[NASA describes the 4:2:1 resonance](https://science.nasa.gov/jupiter/jupiter-moons/europa/europa-facts/)
of Io, Europa and Ganymede. Their interactions help maintain Europa's
eccentricity and periodic deformation. S18 does not calculate the power
supplied by the resonance. When isolated, the final 50 kyr interval has
only 0.00057 **watts** of tidal heating. Radioactive decay still supplies
about 163 **gigawatts**. This remaining power does not keep liquid in
the modeled column.

The heat budget gives no location or confirmation of hydrothermal vents.
The ecology model separately assumes an incoming chemical donor flux
scaled to interior power. That assumption supplies free energy for
chemosynthesis without extracting heat from the column a second time.

## Observational screens

| Body | Quantity | Model | Comparison interval | Simple model | Result |
|---|---|---:|---:|---:|---|
| earth | OLR (W/m2) | 238.265 | 236.4–243 | 238.17 | in |
| earth | temperature (K) | 276.151 | 283–293 | 254.58 | outside |
| mars | OLR (W/m2) | 109.875 | 109.3–114.1 | 109.88 | in |
| mars | temperature (K) | 215.224 | 209–219 | 209.81 | in |
| europa | Juno (km) | 3.935 | 19–39 | — | outside |
| enceladus | libration (km) | 30.590 | 14–26 | — | outside |
| enceladus | north_pole_proxy (km) | 30.590 | 25–28 | — | outside |
| enceladus | upper_bound (GW) | 16.789 | 0–54 | — | in |

The simple planet estimates use absorbed sunlight and blackbody
equilibrium. Earth's outgoing longwave radiation (OLR) differs from this
energy balance by the imposed 0.09 W/m² basal heating. Mars reproduces
the balance exactly to display precision. Both pass the flux screens
even with this simple estimate. Earth's surface temperature is **11.85 K
too cold** against the 288 K reference. These comparisons do little to
validate a high-CO₂ spectrum. The moon controls test global modeled
columns against conditional inversions. The Enceladus 54 GW upper limit
is a weak check. Neither a fresh measurement of globally averaged thickness
nor a detection of life follows from any of these screens.

[Planet snapshots](benchmark.csv) · [All comparisons](holdouts.csv)

## Fate of a feeding role

The patches receive hypothetical consumers only where liquid is present. Each count is a number of runs out of four seeds at year 1200. A vacated role requires prior use. Replacement requires 50 years of actual predation by a new descendant, and the final link requires sustained flow from that descendant to a surviving apex consumer.

| Patch | Vacated | Descendants alive | Role filled | Apex link | Half-step role | No branching | No donor energy |
|---|---:|---:|---:|---:|---:|---:|---:|
| earth | 4 | 4 | 0 | 0 | 0 | 0 | 0 |
| snowball | 4 | 4 | 4 | 4 | 4 | 0 | 4 |
| mars | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| europa | 4 | 4 | 4 | 4 | 4 | 0 | 0 |
| enceladus | 4 | 4 | 4 | 3 | 4 | 0 | 0 |

Halving the step changes the number of qualifying lines in 2/20 paired runs. A missing aquatic habitat is outside the occupancy test. No row constitutes evidence of life. See [the feeding and descent criteria](../horizons-web.md).

The [habitats](environments.csv) use the nominal endpoint, with tides
maintained for the moons. Oxygen, chemical donors and founders are external
assumptions on one square metre. Both moon patches have the same carbon
supply because the oxygen cap binds. The ecological clock runs for 1,200
years separately from the geological experiment. The frozen isolated
endpoints would not admit these aquatic patches. See [all controls and
lineage histories](web.csv).
