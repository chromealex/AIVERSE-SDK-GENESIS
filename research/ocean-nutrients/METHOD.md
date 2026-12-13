# C4 · Finite local nutrient budgets

This is an external, scalar, offline experiment on schema 25. No change
to the plugin, Earth history, engine, persistence format or planetary
inventory. The owner of a liquid region may run a shadow copy with allocated
stocks. None of the example forcings are SDK defaults.

## Boundary of the ledger

* [Elements](../../src/Elements.h) allocates accessible atoms from the
  [118-element table](../../src/ElementData.h). Inaccessible material,
  solvents and [reserved oxides](../../src/Minerals.cpp) cannot be spent
  again. Inventory and the geochemical ledgers use mmol. Divide by 1000
  once for mol. The examples start with separate hypothetical allocations.
* [Geochemistry](../../src/Geochemistry.cpp) and
  [SpatialChemistry](../../src/SpatialChemistry.h) already transfer and
  apportion P in integer mmol. [ElementCycle](../../src/ElementCycle.h)
  holds mobile and deposited residuals. Refine the same labels. In
  particular, retag Si in a rock allocation only after the parent releases
  it. Never add regional dissolved stocks to their planetary sum.
  [NutrientCycles](../../src/NutrientCycles.h) labels mobile N/S.
  [Redox](../../src/Redox.h), [OxygenSinks](../../src/OxygenSinks.cpp)
  and C2 own the associated material, energy and work in a live simulation.
  C4's offline mechanisms are proposed replacements for overlapping fluxes.
* [EarthProcesses](../../src/EarthProcesses.h) apportions volumes in L
  and uses a wet area and activity index. An activity, wet fraction or
  integer region number cannot substitute for kg of actual solution.
  [MarineLedger](../../src/MarineLedger.h) converts volume via density
  for surface carbon. C4 consumes kg at the same time and place. A sample
  may be passed to [MarineAlkalinity](../../src/MarineAlkalinity.h)
  through the existing optional pair. No alternate carbonate solve.

Each state contains year and a box of element.pool amounts. Totals sum
over all pools including buried and trapped matter. N.n2 counts N atoms.
H2 and O2 are separately conserved molecular equivalents including spent
labels. This is not a full solvent, hydrogen or oxygen atom inventory.
The change of a stock equals all credits less debits. A single move has
equal positive and negative legs. Operate on a copy, reject an invalid
step in full. All transfers in results.json are accumulated mol, divided
by elapsed years for mean mol/yr. Instantaneous transfers are the log
returned by advance divided by dt. First-order losses use
f(k) = 1 − exp(−k dt), k in yr⁻¹. Time, env, forcing and stocks together
form the replay checkpoint, serialized with finite JSON numbers.

| Material | Path |
|---|---|
| P | apatite-bearing rock → exposed regolith → river → total dissolved orthophosphate ↔ Fe/Al surfaces or Ca-P → buried solids |
| Si | silicate rock → regolith → river or vent stock → dissolved silicic species ↔ opal, also → secondary clay → buried solids |
| Fe, S, N | atmospheric N₂, rainout, inherited organic N, aqueous species, Fe/S vents, Fe oxides and sulfides, pyrite, burial. See [balances](REDOX.md) |
| Trace allocation | rock → dissolved pool → sediment → buried. [Species and possible constraints](TRACE.md) are qualitative, no arbitrary speciation constants |
| C2 | explicit demands only, aqueous → living cohort → detritus → dissolved or organic burial. [Allocation](C2.md) |
| Phase | mobile species ↔ retained inventory through ice or desiccation. No imposed restart composition |

Reaction order after C3 phase assignment is release or retention, atmospheric
oxygen allocation, geology, redox, [mineral exchange](MINERALS.md), trace,
then C2. Products can feed a later stage once. Redox resolves competing
demands simultaneously within its stage. Order matters at finite dt.
Only C3 may determine water fluxes and final masses.

## Weathering and river delivery

For a closed catchment of area A and ice fraction g, contact throughput
Q = A (1−g) runoff, in m³/yr. Supplied runoff must lie between 0 and
rainfall. Rain here constrains runoff and is never applied twice.
A positive exposed area enables fresh rock supply. Transfer f(renewal +
volcanic + erosion) of the assigned rock to regolith, then mobilize

    W = min(regolith, dt Q c B exp[(Ea/R)(1/288.15 − 1/T)]
            × 10^((7−pH) h) × (pCO2/40)^b / (1 + age/ageScale)).

W is mol/step. This is a dimensioned sensitivity law. It separates kinetic
and supply limits following the qualitative reasoning of
[West et al.](https://www.sciencedirect.com/science/article/pii/S0012821X05002116)
and the [continental P synthesis](https://doi.org/10.1038/s43017-024-00603-4).
The response product and coefficients were **assumed**, without parameter
estimation. Weathering uses catchment pH and temperature independently of
ocean pH and temperature. CO₂ and acidity may be correlated. Vary only one
for interpretation. No dissolved carbon, cation or acidity flux can be
inferred from this expression. The rock composition is represented by
finite element inventories and effective element-specific yields, without
a mineral abundance inversion.

The baseline adds W to river amount L and exports (L+W)(1−exp(−x)),
x = flushPerM × runoff × dt. The secondary test integrates
dL/dt = W/dt − (x/dt)L over one step, exporting
L(1−exp(−x)) + W[1−(1−exp(−x))/x], zero at x=0.
For x ≤ 1e−5 the second fraction uses x/2 − x²/6 + x³/24
to avoid subtraction error. Vent Si release is f(ventSiYr) of
the remaining vent stock, independent of land. Full ice cover of a
catchment prevents continental supply. No hydrology or ice motion is solved.

### Forcing register

[scenarios.py](scenarios.py) defines all changes. The complete numerical
register per run is initial, cfg and schedule in [results.json](results.json).
All entries below are **synthetic assumptions with unknown uncertainty**,
valid solely for these stress tests. Values and ranges are choices to
exercise limits and timescales, including deliberate zeros. No ages or
rates prescribe life. Rate labels ending Yr denote per year except
ageYr and ageScaleYr. Guards in model.py are numerical limits, not empirical
domains. Module-specific registers and sources are linked in the table above.

| Field | Physical meaning and unit | Baseline and exercised range |
|---|---|---|
| landM2, glacier | contributing m², fraction covered | 1, 0. Include zero land and complete cover |
| rainMyr, runoffMyr | rain and runoff m/yr | 1 and 0.5. Sensitivity 0.25–1 runoff |
| renewalYr, erosionYr, volcanicYr | fresh supply hazards yr⁻¹ | 0.01, 0.01, 0.001. Include 0 and volcanic 0.3 |
| ageYr, ageScaleYr | prescribed surface age and yield half-age, yr | 1e5 to 1e8, half-age 1e6. Static boundary for each interval |
| tempC, pH, co2Pa | catchment °C, acidity index, CO₂ Pa | 15–30, 5–7, 40–1000. Lower T slows release |
| molM3 | assumed export yield per m³ (P, Si) | 0.001, 0.1. Low-P 1e−12 and competition 1e−5 P |
| eaJmol, order, co2Order | activation energy J/mol, H and CO₂ exponents | 40000, 0.25, 0.2. R=8.314462618 J/mol/K from [CODATA](https://physics.nist.gov/cgi-bin/cuu/Value?r) |
| bioticFactor | externally assigned enhancement ratio B | 1 neutral. Factor 2 only in a direction test, no automatic biological effect |
| flushPerM, ventSiYr | flush per m runoff and vent yr⁻¹ | 4, 0.02. Vent 0–0.4 |
| oxygenMolYr | C1-prescribed transfer cap from finite atmospheric O₂ to water | 0 except oxygenation 0.03 mol/yr. No prediction of atmospheric evolution |
| trace inputYr, lossYr, burialYr | transfer hazards yr⁻¹ | 0.01, 0.1, 0.01 for a common accounting test only. Per-element chemistry unresolved |
| box and schedule | local mol and C3 snapshot | 10 mol rock and 0.2 mol regolith per P and Si, empty river, 0.1 mol vent Si. 1000 kg, 15 °C, SP 35, SWS pH 8, 0 sea dbar. Region 47 is a fixture ID |
| TA, DIC, time | laboratory control in µmol charge or C/kg, yr | 2300 and 2100 from the SDK numerical control. Year 1 with 64 steps, 100 yr ice pause, other resolutions per protocols |

The present analogue tests growth requests from a supplied C2 fixture.
The sterile case omits them and all metabolic redox capabilities.
It retains a hypothetical inherited organic N stock. The anoxic,
ferruginous, euxinic and oxygenation pairs test response to prescribed
forcing. They are neither dated reconstructions nor estimates of ancient
ocean composition. The other cases isolate input and phase boundaries.
Drying is a prescribed decline in solution mass. Salt precipitation,
solute rejection during partial freezing, ice chemistry and realistic
leaching after thaw are unknown. All mobile matter stays in any remaining
brine, then is retained at zero liquid and released at rewetting.
Dry states carry the prior SP as a forcing label only.

## C3 and C2 contracts

Supply one env per (region, reservoir, interval), with kg of liquid solution
including salts, tempC, sp, dbar sea pressure, phase, source, and pH SWS
for reactions. Preallocate disjoint air, rock and vent shares. To transport
dissolved solute, supply directed tuples (donor, receiver, kg solution)
and explicit stock keys to model.transport. From the opening snapshots
credit and debit nᵢ × transferredKg / donorKg. No re-export in that round.
Aggregate outgoing kg may not exceed opening kg. C3 must replace the env
masses with the closing snapshot before sampling when flows are unbalanced.
C4 never advances the water inventory. [Transport](transport.csv) uses
synthetic balanced edges. [Evaporation](water.csv) instead uses the actual
[C3 water controls](../column-scaling/water.csv) and volume-independent
solution mass (H2O_mg + salt_mg − evaporated_mg) / 10⁶ kg with conservative
tracers initially 1 and 3 µmol/kg. C3's 290 K plus delta sets T. SP scaled
by opening/final mass assumes constant salt. No open-ocean currents were
available. The mesh checks the prescribed tracer integral only.

For C2, expose available mol from the selected chemical label times
its supplied accessible fraction. Require an explicit fraction for trace
targets. It is an upper bound per request round. A permanently inaccessible
fraction needs an additional bound stock before repeated biological use.
Use cohort-specific energy ceilings and quotas. Commit returned gross C
grants in C2 only after joint acceptance. Neither C2 births nor new
metabolisms are inferred here.

## Observations and external estimates

[Section metadata and extraction](observations/README.md) distinguish
sample means, station contrasts and pH comparisons. The two-band MAE
weights the means equally. A separate global steady failure control uses
M=1.37×10²¹ kg, a [rounded ocean mass](https://science.whoi.edu/users/mcgillic/cruises/TN376/cruiseshare/Morton%20lab/Texts/Isotope%20Geology%20%28Allegre%29.pdf#page=513)
with no uncertainty assigned. For P take the
[review](https://doi.org/10.1038/s43017-024-00603-4) river dissolved
flux (2.8 ± 0.2)×10¹⁰ mol/yr and midpoint 19000 yr of 11000–27000.
For Si take [Tréguer et al.](https://doi.org/10.5194/bg-18-1269-2021),
CC BY 4.0, river dSi (6.2 ± 1.8)×10¹² mol/yr and approximate geochemical
residence time 8000 yr. These are modern global syntheses, with uncertainties
as published. Only scalar estimates are used, no redistribution of review
data. The P article and ocean-mass reference are cited under their publishers'
terms. Residence times depend on inventories, so this is not an independent
prediction. Global residence times with only river inputs deliberately
omit other sources. Dissolved P is an optimistic proxy for orthophosphate.
No proxy is used to set a local scenario parameter. The uncertainty of
each predicted concentration remains unknown. [Sensitivity](sensitivity.csv)
shows individual perturbations, not confidence intervals.
