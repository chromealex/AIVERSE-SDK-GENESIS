# N, Fe and S in a single liquid cell

## Protocol recorded before running the comparisons

Use synthetic water parcels of 1000 kg. Fix all inputs in `pools()`, `example()`
and `test_redox.py` before evaluation. No exclusions, modern fitting, closed
observations, or biological acceptance criterion. Repeat with
`python3 -B -m unittest -v test_redox` in this directory.

* For every stoichiometric row, require exact N, Fe, S, H, O and charge closure
  including exchange with the prescribed aqueous buffer. Separately test
  nonnegative stocks and numerical ledger closure within 1e-12 mol per label
  group over 100 years with all capabilities, separately oxic, ferruginous
  and sulfidic. Repeat with all mechanisms disabled, empty stocks and dry cells.
* Isolate each biological row. Require zero transfers without capability
  and a positive transfer with capability, sufficient substrates and compatible
  oxygen. A large gas inventory alone must supply zero fixed N. Compare with
  prescribed oxidative rainout. Require joint oxidant demand bounded by
  available O₂ and no within-step recycling.
* With only Fe oxidation enabled, compare dt = 1, 1/2, 1/4 yr to the
  stoichiometric oxygen-limited endpoint over 1 yr within 1e-12 mol.
  In the coupled system record the lag of fresh ferric precipitate at these
  steps, expecting a smaller absolute error on refinement for constant
  equal capacities. No claim of global order near redox transitions.
* Reject negative, nonfinite or missing budgets, broken mineral ratios and
  unknown mechanisms before any transfers.

## Boundary and inputs

The SDK already owns bulk N/S labels (`NutrientCycles.h`, `ElementCycle`),
H₂ (`Hydrothermal.h`, `Redox`) and O₂ sinks (`OxygenSinks.cpp`).
This isolated refinement consumes an **allocated** share exactly once.
On integration map 1000 mmol/mol, account for the two N atoms in N₂,
and replace corresponding bulk debits. Do not separately bill geological
oxidation, energy, deposition, recycling, or the same finite air/vent share
in another cell. Any upstream air ↔ ocean exchange and pore-water mixing
belongs to the parent. Shared P sorption may read the closing Fe.oxide.
The inorganic N species remain distinct. N.organic represents inherited
particulate reduced N outside the C2 biomass and detritus budgets.
N.buried, Fe.fes, S.fes, Fe.pyrite, S.pyrite, S.zero and Fe.oxide are solids.
The atmospheric N.n2 stock includes immediately returned N₂ gas. O2.air supplies atmospheric reactions after any externally prescribed
transfer to O2.aq. O2.aq and H2.aq are finite dissolved
molecular and reductant-equivalent budgets. Their .used counters accumulate
consumption, with no free gas left in those labels.

All fixture inventories are assumptions, in mol per **whole parcel** of
1000 kg. Scale **every** extensive stock with represented area for replication.
`example()` uses assumed nonnegative capacities in mol extent kg⁻¹ yr⁻¹.
The shared 10⁻⁷ scale exercises competition, 10⁻⁸ vent and 10⁻¹⁰ air
exercise small fluxes. Their only domain is these software controls.
Uncertainty is unknown for every fixture value. Neither rates nor concentrations
are estimates for a planet. To replay externally inferred forcings supply
a complete rates map at each call and a list of active capabilities.
A disabled pathway means zero attempted flux by design. Unknown forcing
requires withholding that experiment. The result flags the uncalibrated
regime. dt is years. No temperature, pressure, pH or salinity rate law is
inferred. Fe(III) is a transient analytical total represented formally by
Fe³⁺. Complexation, colloids, other sinks, precipitation saturation and
residence times remain uncertain. Oxygen-free is the strict opening
condition for the four anaerobic pathways, an idealized switch which misses
microzones and oxygen inhibition gradients. Fixation presumes a protected
active mechanism and a prior energy allocation from C2.

## Equations and sources

For request r with positive donor coefficients aᵢᵣ, set
xᵣ = min(capacityᵣ × kg × dt, minᵢ stockᵢ/aᵢᵣ).
Allocate xᵣ × min(1, minᵢ stockᵢ / Σₛ aᵢₛ xₛ) simultaneously.
Skip zero demand. Roundoff is capped by remaining opening stock.
This explicit numerical convention can leave unused donor capacity.
Products become available to these reactions only on the next step.

The coefficients below are calculated from atom and formal charge balance
for idealized endpoints. Stoichiometric factors are exact under those
choices. Uncertainties concern pathway selection, omitted intermediates and
flux. H⁺ and H₂O are supplied or accepted by an external buffer. The tests
include both in formal closure. No net alkalinity or pH correction is applied.
A finite buffer would be essential before coupling this mechanism to TA.

| Process | Net bookkeeping per mol extent |
|---|---|
| vent_fe, vent_s | preassigned Fe²⁺ or HS⁻ parcel → aqueous label |
| lightning, photo | ½ N₂ + (¾ or 5/4) O₂ + ½ H₂O → (NO₂⁻ or NO₃⁻) + H⁺ |
| fixation | ½ N₂ + 1.5 H₂(eq) + H⁺ → NH₄⁺ |
| mineralization, burial | NH₃(eq) + H⁺ → NH₄⁺ or transfer unchanged to burial |
| ammonia_oxidation | NH₄⁺ + 1.5 O₂ → NO₂⁻ + H₂O + 2 H⁺ |
| nitrite_oxidation | NO₂⁻ + ½ O₂ → NO₃⁻ |
| denitrification | NO₃⁻ + 2.5 H₂(eq) + H⁺ → ½ N₂ + 3 H₂O |
| anammox | NH₄⁺ + NO₂⁻ → N₂ + 2 H₂O |
| oxidation, hydrolysis | Fe²⁺ + ¼ O₂ + H⁺ → Fe³⁺ + ½ H₂O, then Fe³⁺ + 2 H₂O → FeOOH + 3 H⁺ |
| iron_reduction | FeOOH + ½ H₂(eq) + 2 H⁺ → Fe²⁺ + 2 H₂O |
| sulfate_reduction | SO₄²⁻ + 4 H₂(eq) + H⁺ → HS⁻ + 4 H₂O |
| sulfide_oxidation | HS⁻ + 2 O₂ → SO₄²⁻ + H⁺ |
| sulfidation | 2 FeOOH + HS⁻ + 5 H⁺ → 2 Fe²⁺ + S⁰ + 4 H₂O |
| fes, pyrite | Fe²⁺ + HS⁻ → FeS + H⁺, then FeS + S⁰ → FeS₂ |
| weathering | FeS₂ + 3.5 O₂ + H₂O → Fe²⁺ + 2 SO₄²⁻ + 2 H⁺ |

* [Marine nitrogen pathways](https://doi.org/10.1038/s41579-022-00687-z)
  and [ancient nitrogen constraints](https://doi.org/10.1038/s43017-024-00591-5)
  motivate distinct accessible forms. [Atmospheric modelling](https://doi.org/10.3390/life14050601)
  shows dependence on atmospheric chemistry. The two prescribed oxidative
  deposition channels denote disjoint post-chemistry products. No exclusive
  species yield per mechanism is implied. Reducing or CO₂-driven atmospheric
  chemistry, UV losses, N₂O, and oceanic NOx destruction by Fe²⁺ remain open.
  A zero air O₂ budget withholds those pathways and flags the uncertainty.
* [Nitrogenase](https://pmc.ncbi.nlm.nih.gov/articles/PMC8606229/)
  needs energy and releases H₂. The net 3 electrons/N here are a lower bound
  after ideal H₂ recovery. Explicit ATP costs and gas losses require upstream
  allocation. The reduced donor for [denitrification](https://doi.org/10.1007/s00216-021-03541-y)
  is also in H₂ equivalents.
* [Marine iron speciation](https://doi.org/10.1038/s43247-025-02839-4)
  motivates Fe oxidation and loss to oxyhydroxide. [Iron formation evidence](https://pubmed.ncbi.nlm.nih.gov/31071438/)
  cautions against equating vent release with dissolved retention on early Earth.
  [Marine sulfur transformations](https://doi.org/10.3389/fmicb.2019.00849)
  motivate the net polysulfide route using S⁰ equivalents.
  [USGS weathering, equation 1](https://pubs.usgs.gov/sir/2010/5070/c/Chapter13SIR10-5070-C-3.pdf)
  specifies the pyrite oxidation endpoint. The atmospheric and oxygenation
  histories remain external boundary conditions.

## Recorded controls

The hundred annual steps in test_regimes gave these absolute peak residuals
across N, S, Fe and the two molecular budgets. All biological capabilities
were enabled. Atmospheric oxygen remained available even in the last two
local water controls.

| Opening O₂, Fe²⁺, sulfide (mol) | Closing oxide Fe (mol) | Closing pyrite Fe (mol) | Peak (mol) |
|---|---:|---:|---:|
| 0.2, 0.001, 0 | 0.011953 | 3.33e-6 | 1.11e-14 |
| 0, 0.1, 0 | 0.006657 | 0.001078 | 1.07e-15 |
| 0, 0.01, 0.1 | 0 | 0.004412 | 6.66e-16 |

Oxic pyrite persisted because simultaneous capacity-limited pathways can
compete for sulfide even when bulk water has abundant O₂. Net burial in
that regime cannot be inferred. Hydrolysis lag errors were 1e-4, 5e-5,
2.5e-5 mol over one year on the specified grid.

Exploratory randomized depletion also rejected an internally produced
near-empty FeS₂ pair. Two independent S additions rounding against one Fe
addition left about 3e-18 mol disagreement at 7e-8 mol Fe. The regression
test preserves that state. Validate both paired minerals with 1e-12 relative
or 1e-14 mol absolute tolerance in these parcel controls. Transfer only
available donors and leave any unmatched roundoff in its original label.
