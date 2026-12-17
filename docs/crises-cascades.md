# Science S13 · Food-web cascades and population bottlenecks

[The consumer model](../tools/reproduce/crises/Cascades.h) runs one
trophic network alongside a matched comparison in which predators can
always obtain food. A species keeps one identity across its four habitat
cells. Lost species never return. Surviving populations can rebuild biomass
and regain variation at different rates. The
[companion protocol](../tools/reproduce/crises/protocol-cascades.json)
sets the network, transfer shares and recovery thresholds before the
first calculations.

## How food propagates

Sixteen synthetic communities each occupy a 4 × 4 part of the S11 grid.
Each contains twelve primary consumers, three intermediate predators
and one apex consumer. Initial stocks equal the ceiling K.

| Consumers | Species | Generation, years | K, g C per species | Total initial stock, g C |
|---|---:|---:|---:|---:|
| Algal and detrital feeders | 192 | 1/12 | 0.05 | 9.60 |
| Intermediate predators | 48 | 1 | 0.08 | 3.84 |
| Apex consumers | 16 | 6 | 0.06 | 0.96 |

Each intermediate predator eats two groups of four primary consumers in
its own community. Each apex consumer has two groups of three intermediate
predators, one local and one to the east with longitude wrapping. All 240
prey species supply exactly two consumers, giving 480 directed links. The
prescribed links illustrate how network structure can mediate secondary
losses, a question studied by
[Dunne, Williams and Martinez (2002)](https://doi.org/10.1046/j.1461-0248.2002.00354.x).
No real food web was fitted.

The [S12](geologic-generations.md) annual algal surplus P uses incident
photosynthetic photons at each site. A fixed 0.20 P in g C m⁻² yr⁻¹
leaves the surface layer directly for the ocean model. `step` returns
that rate by cell. `organicC` integrates it over elapsed years and 256
one-square-metre cells. Of the retained 0.80 P, 70% is fresh food and
30% enters a detrital store with a one-year exponential turnover time.
The store starts at equilibrium with the initial illumination. Export is
independent of consumer mortality. There is no second credit for predation
or waste in the ocean's oxygen demand.

Primary consumers can assimilate at most 10% of each food pool. Both pools
reserve against each live consumer's maximum 90% dietary share over four
feeding patches. Unused portions leave the model. The same 10% cap
applies between animal tiers, inspired by the order-of-magnitude transfer
efficiency used by [Pauly and Christensen (1995)](https://doi.org/10.1038/374255a0).
This is a fixed scenario choice. The actual fraction used may be smaller.

For one prey species the [S12 logistic step](geologic-generations.md)
integrates first-order turnover J = ∫ B dt in g C, where t counts that
species' generations. Each predator can receive at most 0.05 J from the
link. Its inherited preference sets the division of demand across the two
prey groups. For each group the ration fraction is capped at one using
available carbon divided by the group's demand at the predator's ceiling.
Within each interval the lower tier settles first, so predators respond
to integrated availability. This is a bottom-up model. Predation shares
the prey's already budgeted turnover and does not increase its mortality.
No unused animal ration carries over to another block.

Every step checks the surface export balance, each population's intake,
turnover and stock change, and the total transfer ceiling at each tier.
For the linked network, internal predator intake comes out of lower-tier
losses. Initial live stock plus primary intake equals final live stock
plus remaining sinks. A predator with externally maintained rations in
the control instead receives its carbon from outside.

## Which losses are secondary?

Start a separate copy of each predator with the same direct stress,
traits and seed. Supply both prey groups at full rations in that copy.
The primary consumers have no predator feedback and need no copy.

* **Primary** means the species is absent both in the real network and
  when predator food is maintained. This includes primary consumers
  lost after a decrease in algal production.
* **Secondary** means a predator is absent with the real trophic links
  but survives when food is maintained. Zero secondary losses are
  possible even after a large fall in primary production.
* At every census, alive + primary + secondary = 256. If a previously
  protected predator subsequently dies in the comparison, attribution
  changes from secondary to primary. Neither history can resurrect a
  population. Raw survival differences across independent runs can also
  include changes in opposite directions.

These are conditional comparisons within one forcing history. The
separate paired event loss subtracts forced survivors from background
survivors and divides by 256. Using the latter comparison avoids
attributing background losses to the event.

## What counts as recovery?

The S12 thermal, oxygen and diet characters affect recruitment under
local temperature and oxygen. For predators, diet distinguishes the two
prey groups. Half the lineages by identifier are assigned sensitivity to
calcification stress C. Their direct recruitment factor is 1 − 0.8 C.
All lineages also receive the factor 1 − S for sulfide stress S. Both
inputs are in [0,1]. These are imposed ecological responses.

The S12 inheritance clock retains its active-character stream keys.
A separate neutral two-state marker starts at frequency p = 0.5. Its
effective size is the founder size (100, 1,000 or 10,000) multiplied by
the interval-average live stock fraction, bounded below by two. This
marker has no effect on fitness. Its diversity is H = 2p(1 − p).
The scenario separates demographic rebound from diversity recovery,
motivated by [Nei, Maruyama and Chakraborty (1975)](https://doi.org/10.1111/j.1558-5646.1975.tb00807.x).

| Field | Interpretation |
|---|---|
| `alive`, `survivors` | Extant species overall and by tier |
| `biomassC`, `biomass` | Current g C overall and by tier |
| `diversity`, `minDiversity` | Live-species mean H across three active characters, and its running minimum |
| `neutral`, `founderDiversity` | Neutral H summed over survivors and divided by live count or by 256, respectively |
| `bottlenecks` | Distinct species observed still alive at or below 10% of K |
| `biomassRecovered` | Such species alive now at or above 80% of K |
| `geneticLoss` | Species ever observed at H ≤ 0.125 at or after a bottleneck |
| `geneticRecovered` | Such species alive now at H ≥ 0.40 |

Live means are set to zero with no survivors. Recovery counts may fall
again. A line crossing directly to extinction within one long step is
not counted as a surviving bottleneck. A wider census interval can miss
a brief decline or rebound. A rare variant can rise again under drift
alone. Complete fixation is absorbing with mutation disabled. Genetic
recovery here describes the marker's diversity rather than the return
of a historically lost variant, species or community. There is no
immigration, speciation or molecular model.

## Isolated controls

`crises::web::verify()` checks link multiplicity, deterministic replay,
recovery, marker absorption and the interpretation of subsidized
predators. A thousand years in darkness with zero initial food at
15 °C and 8 mg/L oxygen removes 192 primary and 64 secondary species.
The corresponding protected histories retain all 64 predators. Restoring
light never revives a lost lineage.

For a separate pulse, begin with equilibrated detritus under a photon
flux of 3 × 10²⁰ m⁻² s⁻¹. Set light to zero for 3.5 years and restore it
for 20 years. With seed 1 and 24 steps per phase, 168 lines survive
the dark interval. Biomass rises from 1.244 to 6.596 g C during recovery,
but eight additional predators disappear, leaving 160 species.
Doubling to 48 steps per phase leaves 161. This synthetic pulse
illustrates a delayed cascade without imposing a mortality fraction.

In the isolated bottleneck test, 256 independent seeds start the marker
at 0.5 and experience 100 generations at effective size five without
mutation. All reached fixation. Restoring large population size with
drift disabled left H at zero. Enabling symmetric mutation at the
S12 rate then restored H above 0.40 within 100,000 generations. The
long, drift-free recovery is an analytic check on a two-state process.

## Coupled primary failure and separate diagnostics

The [original S13 experiment](../tools/reproduce/crises/protocol.json)
assumed all surface export decayed inside the same 50 m layer during
a five-year ventilation timescale. The initial PAR map gives a mean
surface export of 54.0103 g C m⁻² yr⁻¹. This is 20% of **available
surplus after standing-stock replacement**. At 32/12 grams of oxygen
per gram of carbon, complete local oxidation would require
54.0103 × (32/12) / 50 = 2.881 mg O₂ L⁻¹ yr⁻¹. A five-year steady
deficit of 14.40 mg/L exceeds the incoming mean oxygen concentration
of roughly 6–8 mg/L. The corresponding equilibrium increment in
dissolved inorganic carbon is about 439 µmol/kg.

After the initial 10,000-year ocean equilibration, dissolved oxygen
was already zero and mean pH was 6.66–6.71 before consumers entered.
All 160 original control records across events, seeds, variants and
resolutions ended with zero survivors. In the full coarse histories,
64 of 256 initial species remained at year 1 and 16 at year 10.
No species remained by the end of one million years. The paired
zero difference cannot estimate extinction severity or validate
the fossil targets. Nominal numerical agreement on survival is
uninformative when both populations disappear.

The primary ocean update also received the previous interval's export
rate times the new duration. With unequal intervals this shifts both
timing and mass. For the impact pulse, recomputing the two series from
the same irradiance map yields a maximum cumulative difference of
2.2504 g C/m² on the coarse grid and 1.1252 on the fine grid. The
direction of coupling is from productivity to water and from water to
consumers. Consumer deaths do not drive a second organic input.

The [subsequent diagnostics](../tools/reproduce/crises/diagnostic-protocol.json)
retain the entire 20% removal from food, vary the share decomposed in
the modelled water layer and route the remainder deeper. They use
concurrent PAR-derived export, which is available before updating the
water. Both assumptions differ from the original history, so a change
relative to that history cannot be attributed solely to the retained
fraction. These additional runs preserve the failed primary assessment.

GPU-TWIN: exempt — optional offline ecological experiment.
