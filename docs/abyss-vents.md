# Science S19 · Energy at the water–rock interface

The calculation asks when a liquid ocean in contact with silicates receives
both reducing material and surface oxygen. The physically distinct outputs
are a partition of **internal heat**, the potential chemical power of a
**prescribed external supply of reducing equivalents**, and the power
actually liberated in the assumed oxygen reaction. All are global in watts.
The last is conditional on both inventories and the reaction timescale.
A positive value alone gives no evidence of organisms.

[Protocol](../tools/reproduce/abyss/protocol-vents.json) and
[implementation with controls](../tools/reproduce/abyss/Vents.h).
This is an offline reference, exempt from the engine GPU twin requirement.
It has no feedback on the orbital and ice solvers.

## Heat and water

1. Set rock power P to core and mantle tidal dissipation plus radiogenic
   heating. The water calculation already accounts for this heat. The
   interface model only labels where a fraction could pass. Ice and ocean
   tides do not heat the rock a second time.
2. Let A be the area of the sphere below the entire water inventory.
   The dry solidus reference from [Katz et al. (2003), table 2](https://doi.org/10.1029/2002GC000433)
   is 1085.7 + 132.9 p − 5.1 p² in °C with pressure p in GPa at the
   silicate surface. We use a scenario lid 30 km thick, conductivity
   3 W m⁻¹ K⁻¹ and boundary temperature equal to the supplied water
   temperature when wet, 110 K otherwise. The conductive threshold K
   in watts is A times conductivity times the difference between the
   solidus and boundary temperatures in kelvin divided by lid thickness.
3. For enabled magmatism, X = max(0, P − K). Otherwise X = 0.
   The magmatic share is 0.8 X. Interpret this as a possible **seafloor**
   contribution only for direct liquid contact. Dry Io can have magmatic
   heat and has zero seafloor contribution. The hydrothermal share is
   0.1 min(P,K) + 0.2 X only when enabled and water touches rock. The
   unallocated remainder conducts. These disjoint shares sum to P including
   the remainder. Disabling eruptions leaves the low-temperature route
   intact. Disabling circulation leaves an unspent share in the remainder.
4. Circulating fluid in kg/s is hydrothermal watts divided by 4200 J kg⁻¹ K⁻¹
   and a prescribed 100 K contrast. Repeated circulation of water is
   possible. Any thickness of basal ice closes this pathway. Oxygen can
   still enter liquid **above** the barrier.

[Běhounková et al. (2021)](https://doi.org/10.1029/2020GL090077) study
the possibility of intermittent magmatism with a 3D mantle model.
Here the threshold is a steady conductive estimate. It does not resolve
melt volume, pulses, mantle convection, lithostatic pressure within the lid,
changing hydration or the thermal profile through basal ice. The partition
fractions and lid are assumptions. Volcanic watts cannot be interpreted as
observed eruptions.

## Chemical energy and oxygen

* [Cassini plume measurements](https://pubmed.ncbi.nlm.nih.gov/28408597/)
  motivate a reducing supply on Enceladus. This calculation assigns
  1 mmol of H₂ equivalents per kg of circulating fluid to all wet contacts.
  This yield is hypothetical. The material comes from outside the modeled
  reservoirs. Its supply follows circulation without converting heat to
  free energy. The model omits depletion of reactive rock.
* Oxidizing a mole of H₂ uses half a mole of O₂, about 0.016 kg. A
  [standard Gibbs reference](https://pubs.usgs.gov/bul/1452/report.pdf)
  gives about 237 kJ/mol at 298.15 K for liquid water formation.
  This convention gives 14.8125 MJ/kg O₂. Both reactants constrain the
  ledger. Ice pressure, salinity and temperature do not correct this
  reference energy. No anaerobic energy route is included.
* [Szalay et al. (2024)](https://doi.org/10.1038/s41550-024-02206-x)
  infer 12 ± 6 kg/s of O₂ formation near Europa's **surface**. The central
  value and factors 0.5 and 1.5 are input scenarios, excluded from
  validation. Ganymede, Callisto and Enceladus use one tenth of the same
  reference flux per area at a reference radius of 1560 km, scaled by
  body area. These are illustrative forcings without a measured local
  radiation environment. Production stops on ice-free surfaces and on Io.
* [Hesse et al. (2022)](https://doi.org/10.1029/2021GL095416) describe
  one possible route through brines and highly uncertain delivery. Our
  shell is a single reservoir. Its fractional transfer rate k per year
  equals the turnover multiplier divided by max(10,000 yr, shell thickness
  / 0.001 m yr⁻¹). Transfer requires liquid and enabled exchange. With
  constant production F and first-order loss d = 10⁻⁶ yr⁻¹, ice O₂ tends
  toward F/(k+d). A fraction k/(k+d) of removal reaches the ocean. This
  allows an immediate small flux, with no explicit transit front. It
  excludes local fractures and episodic drainage.

Each inventory starts empty. External inputs are constant over the supplied
time block. With a Julian year of 31,557,600 s, substeps last at most
5000 yr. Solve the linear shell budget analytically, then add delivered
oxygen to the water and donor energy to its own reservoir. Both undergo
a half step of first-order background removal at d. At functioning vents
the fraction 1 − exp(−Δt / 100,000 yr) of the limiting available pair
reacts. Apply the remaining half step of background removal. On complete
freezing, ocean and donor stocks go to explicit sinks. The shell stock
survives. Upper shell loss and ocean loss include material inaccessible
to this route. There is no solubility, pore-volume or finite ocean
concentration check.

Over an outer interval of length t years the reported quantities obey

```text
Δ(iceO2 + oceanO2) [kg] = t (producedO2 − demandO2 − lostO2)
ΔdonorJ [J]             = t × 31557600 (chemicalW − usableW − lostW)
```

All oxygen rates are kg O₂/yr. The internal transfer transportO2 cancels
in the first equation. The errors track maximum interval discrepancies
relative to inputs plus starting inventory, with floors of 1 kg and 1 J.
Usable power can draw on stored material. The separate fixedKgYear
estimate is the lesser of 15% of released energy at 40 MJ/kg C and
1 mmol of inorganic C per kg of fluid at 0.012 kg C/mol. This is a
conditional throughput ceiling. It credits no additional energy, oxygen,
standing biomass or carbon stock.

## Interpreting a suitable interval

The field habitable requires liquid directly over rock, positive circulation,
new donors, oxygen transfer, and reacted power averaging at least
10⁻¹⁰ W/m² of total body area, with water at 240–320 K and salinity at
most 150 g/kg. These are diagnostic scenario cutoffs. Consecutive and
longest durations sum qualifying sampled blocks. They cannot resolve
short interruptions inside a block. Failure of this particular aerobic
route cannot rule out other pathways.

## Numerical controls

The embedded verify() checks the shell's analytical solution, independent
oxygen and energy budgets, time refinement, a dry heated body, an intervening
basal layer, full freezing and thaw, zero exchange, zero surface production,
zero circulation, suppressed volcanism and scaling of both suppliers.
An artificial water–rock contact with 10.2 TW in rock and a constant
20 km shell over 100 Myr gives a time-mean 7.61455 MW of reacted power at
both 50 and 25 kyr output intervals. Both use the same internal 5 kyr
substeps. At 2.5 kyr the mean is 7.61458 MW, differing by about four
parts per million. The 50 kyr sampling counts the entire first interval
as suitable. At 2.5 kyr the first 7500 years fail the threshold. In
this synthetic case the late oxygen delivery approaches 12/21 kg/s.
These checks isolate numerical effects from varying orbital forcing.

## Coupled runs and the salinity assumption

The 50 kyr nominal run ends with delivery of about 2.392 kg O₂/s at
Europa and 0.3535 **g** O₂/s at Enceladus. Final reacted powers are
32.211 MW and 4.762 kW respectively. On Europa the surface source
variants 6 and 18 kg/s give 16.106 and 48.317 MW. The nominal Ganymede
and Callisto runs keep liquid above deep ice but have zero contact.
Hydrothermal shutdown, sealed transfer and removal of radiolysis each
prevent power release from empty inventories. Strong tides can cross
the modeled silicate threshold. In the corresponding paired Europa
run, suppressing magmatism leaves ample donors for the same oxygen
supply, and the total reacted energy stays unchanged.

Enceladus is especially sensitive to the water model. At 100 Myr the
nominal case retains only about 2.50 km of liquid. The imposed 35 g/kg
cap sequesters 1.43 × 10¹⁷ kg of salt out of 1.73 × 10¹⁷ kg, about 83%.
Putting the whole inventory into the same amount of liquid would imply
about 206 g/kg by the model's mass convention, above the 150 g/kg
screen. This quotient is a diagnostic only. Changing salt retention would
also change the phase boundary and the amount of liquid. The 35 g/kg
cap is a modeling choice, with no measured saturation equilibrium.
It makes the salinity screen nonbinding in this grid. The fresh-water
run freezes through and its powered duration is 87.35 Myr versus
99.95 Myr in the nominal case. Long-lived chemical power therefore
depends on both remaining water and assumptions about the brine.

## Secondary test of the oxygen path length

After the primary runs, the [secondary protocol](../tools/reproduce/abyss/protocol-path.json)
uses lengths from the [Juno pure-ice interpretation for Europa](https://doi.org/10.1038/s41550-025-02718-0)
and two Cassini analyses of Enceladus, [libration](https://doi.org/10.1016/j.icarus.2016.05.025)
and [shape, gravity and libration](https://doi.org/10.1029/2023JE008054).
These comparisons cannot count again as independent tests.

Freeze the final full environment at each time resolution. Restart
both oxygen reservoirs and the donor inventory empty and hold all
forcing constant for 100 Myr. Call pathProbe with the indicated path
instead of the upper shell thickness **only in k**. The modeled
geometry, pressure, contact, production and reducing supply stay fixed.
Every row is a stationary transport diagnostic. Changing the path here
does not produce a new physically coupled thermal trajectory.

| Body and path | Length (km) | O₂ delivered (kg/s) | Reacted power |
|---|---:|---:|---:|
| Europa modeled | 4.016 | 2.39223 | 32.213 MW |
| Europa Juno | 19 / 29 / 39 | 0.600 / 0.400 / 0.300 | 8.079 / 5.386 / 4.040 MW |
| Enceladus modeled | 87.655 | 0.00035349 | 4.760 kW |
| Enceladus libration | 14 / 20 / 26 | 0.002089 / 0.001492 / 0.001161 | 28.133 / 20.095 / 15.629 kW |
| Enceladus shape and gravity | 25 / 27 / 29 | 0.001205 / 0.001119 / 0.001045 | 16.230 / 15.071 / 14.066 kW |

The table shows 50 kyr intervals. The 25 kyr runs agree at the
displayed precision for the prescribed paths. Their final oxygen flows
agree with F k/(k+d). In this oxygen-limited regime, lengths informed by
Juno reduce Europa's power by about a factor of 4–8. The shorter
Cassini-based paths increase Enceladus's power by a factor of about 3–6.
Neither comparison constrains the actual turnover rate through ice.
