# S20 · Do the satellite measurements select a viable ice model?

**No case passed the four observational intervals.** The 36-member grid
preserved a liquid layer for 34 Europa endpoints and six Enceladus
endpoints at 100 Myr. All six wet Enceladus cases used the higher salt
inventory and lowest ice viscosity. Counts describe selected inputs.
They are not probabilities of water or life.

[Methods and reproduction](../mantle.md) · [Raw grid](endpoints.csv) · [Time and table refinement](refinement.csv)

## Inference and independent checks

At 25 kyr the conditional medians are as follows. Ice values are upper
shell thicknesses, including a fully frozen column when no liquid remains.

| Quantity | Equal prior | Galileo withheld | Cassini withheld | Reference |
|---|---:|---:|---:|---:|
| Initial Io heat, TW | 83.60 | 83.60 | 83.60 | 93–117 |
| Europa, km | 0.72 | 0.37 | 4.60 | 19–39 |
| Enceladus, km | 90.15 | 86.21 | 90.15 | 14–26 |
| Callisto, km | 131.95 | 130.43 | 131.95 | 10–120 |
| Enceladus liquid, km | 0 | 3.94 | 0 | — |
| Effective cases | 36 | 1.48 | 9.12 | — |

An additional fit using all four constraints gives the same rounded
medians as the Galileo-withheld column. Removing only Cassini from
that fit takes the median Enceladus liquid depth from 3.94 km to zero.
The observations shift weight between existing cases. Removing a
constraint does not change the liquid depth of any individual case.

The Galileo holdout has no mass inside the chosen 10–120 km interval.
The Cassini holdout also misses. Most weight in the first fit lies on
very few points. An apparently tight interval here is a warning about
the grid and shared parameters. There is no basis to pick the
highest-weight point as a validated interior. Io uses an initial heat
estimate. Present-day shell inversions only check the scale of a
simulated late state. See [input sources](../mantle.md).

[All weights](weights.csv) · [Percentiles, means and interval mass](summary.csv)

## Why the answer changes on Enceladus

The two estimates at fixed loss isolate the different freezing laws.
At an initial 3.5 g/kg and 50% accessible frozen depth, the old dilute
curve puts 83% of the salt outside the solution in the most concentrated
state. The measured section in case 36 retains essentially all salt.
In the reference Maxwell scenario, changing the liquidus alone cannot
preserve the ocean for 100 Myr.

| Case | Intervention | Time wet, Myr | Terminal liquid, km |
|---|---|---:|---:|
| 42 | S19 loss and dilute law | 100 | 2.50 |
| 36 | S19 loss and measured section | 100 | 4.18 |
| 18 | Maxwell, NaCl fraction 0.593 | 60.225 | 0 |
| 37 | Maxwell, dilute law | 55.725 | 0 |
| 38 | Maxwell, fresh water | 51.875 | 0 |
| 39 | Maxwell, isolated orbits | 36.500 | 0 |

Cases 0–35 enumerate the registered grid, starting at zero. Section 1
uses NaCl fraction 0.195, section 2 uses 0.593 and section 0 uses S19.
Case 18 uses 3 × 10¹⁵ Pa s for Io and 10¹⁵ Pa s at 260 K for ice.
Cases 40 and 41 remove basal transfer and the donor source separately.
The occupancy clock sums wet intervals, without interpolating event times.

## Chemical energy without oxygen

Case 18 has direct rock contact on Europa. At 100 Myr its conditional
methane energy ceiling is 37.78 MW. Ganymede and Callisto release
1.30 and 0.92 kW respectively in this sensitivity. Both become zero
when transport through deep ice is disabled. Switching off the donor
removes all chemical power without changing the thermal evolution.
These numbers are particularly sensitive to assumed donor abundance,
incorporation and transport through high-pressure ice. The sulfate and
methane columns show an **alternative split** of the same hydrogen.
Cumulative energy and instantaneous power must not be added.

## Ocean and ice flow

![Two vertical sections from the linked boxes](flow.svg)

The ocean warms locally at the base. Its roof heat flux supplies the
ice box in this additional experiment. Each local run spans only 0.03
diffusion times. Velocity scales differ by layer. The small ice signal
is enlarged for visibility. The volume is a pair of regional test boxes,
not global ocean circulation.

In the separate imposed-hotspot tests on Europa the ocean's centred
advective flux falls from 1.045 to 0.911 to 0.864 mW/m² on 8³, 12³ and
16³ meshes at the finer step. The corresponding upwind flux at 16³ is
3.55 mW/m². Numerical diffusion still materially affects the transported
heat. Do not extrapolate these velocities or fluxes to the whole ocean.

[Grid comparisons](flow.csv) · [Three-dimensional fields](volume.csv)

## Numerical limits

All 215 paired endpoint classifications agree across 50 and 25 kyr
steps with 1024 and 2048 lid intervals respectively. The largest
absolute change of liquid thickness is 43.61 m or less. Duration with
nonzero chemical power shifts by up to 75 kyr. Scaled ledger residuals
remain below 10⁻⁸. These checks do not resolve the observational misses.
