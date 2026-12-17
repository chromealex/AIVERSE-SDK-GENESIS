# Science S15 · Thermal response, dormant stocks and dispersal

[Response.h](../tools/reproduce/cryosphere/Response.h) adds three reversible
responses to the [S14 food web](refugia-web.md). The [initial design](../tools/reproduce/cryosphere/protocol-response.json)
and the [numerical amendment](../tools/reproduce/cryosphere/protocol-reserve.json)
separate the first replay from the corrected comparisons below. These are
experiments with abstract marine consumers. The thresholds and rates are
scenario assumptions, independent of the palaeontological comparison.

## Food and active consumers

Each of 256 species has two local populations with the S14 four-cell ranges,
access map, trophic structure, inherited variation and demographic clocks.
Each local stock has half the original carrying capacity. The initial 14.4 g C
includes 1.44 g C of fuel. All stock and expenditure totals refer to the
model domain of 256 unit-area cells.

The driver supplies the current open-water and ice-weighted **export** in
g C m⁻² yr⁻¹ through `Environment.exportC`. This is 20% of S12 surplus,
after producer respiration and replacement. The upper ocean receives this
export once. The food web uses the remaining four times this quantity with
S14 plant and detritus allocation and a one-year detritus relaxation.
Each habitat accounts for half the consumer flux. Zero export is valid in
darkness or when gross production falls short of producer requirements.
The stock equation and disappearance floor (0.001 of local capacity)
remain those of [S12](../tools/reproduce/geologic/Generations.h).

The animal model takes actual water temperatures between −3 and 40 °C.
Anomalies are relative to the same habitat and cell at initialization.
Let D be the local range mean anomaly and O the mean oxygen in mg/L.
Active animals acclimate towards clip(0.25 D, −2, 2) K with a one-year
exponential response. Use the interval mean offset A for performance.
Acclimation relaxes towards zero in dormancy. The inherited S13 heat
trait still modifies tolerance width. Acclimation itself is reversible.

Intermediate and apex predators request warming W up to 1 and 3 K
respectively, limited to max(0, −D). Primary consumers request none.
Realized warming H = W O/(O+2). In each cell with anomaly d, use
d + H − A for the thermal performance curve. Use d + H for the Q₁₀
oxygen requirement with multiplier 2^((d+H)/10). Multiply the requirement
again by 1 + f to represent the thermal cost f = 0.02 |A| + 0.05 H.
Subtract f times pre-charge viable recruitment from retained carbon.
The population budget checks intake against losses and live stock change.

`thermalC` sums this extra charge in g C. `thermalO2` uses 32/12 g O₂
per g C at a respiratory quotient of one. `oxygenRequestO2` substitutes W
for H in the fee on the same recruitment base. These are incremental
loads outside the prescribed ocean budget. They exclude baseline
respiration and vanish with recruitment. There is no separate subtraction
from dissolved oxygen. This limits interpretation during starvation.
`no_regulation` disables the new heating and acclimation responses.

## Storage, exit and loss

Entry depends on the ratio of current range export to its initial value.
For a range initially without export, use zero under continued shortage
and one when supply becomes positive. Below 0.1 of initial supply or
below 1 mg O₂/L, one third of the 192 primary species enter a bank, one
third arrest development and the rest remain active (by ID modulo three).
Predators use the same production ratio as a proxy for shortage, with
winter entry requiring both a ratio below 0.1 and cooling of at least 6 K.

| Stage | Retained on entry | Annual upkeep fraction | Mortality yr⁻¹ | Full fuel duration |
|---|---:|---:|---:|---:|
| Winter inactivity | 1 | 0.05 | 0.10 | 2 yr |
| Arrested development | 0.5 | 0.01 | 0.05 | 10 yr |
| Sediment bank | 0.3 | 0.0005 | 0.01 | 200 yr |

Let B be the stock and R its reserve, E the entry stock surviving
background mortality, u the upkeep fraction and h the mortality rate.
While fuel remains, for elapsed t in years use

- E′ = E exp(−ht)
- B′ = (B − uEt) exp(−ht)
- R′ = (R − uEt) exp(−ht)
- fuel consumed = uE(1 − exp(−ht))/h.

Stop at fuel exhaustion R/(uE) or a census below the disappearance
floor. An exit needs a supply ratio of at least 0.25 and oxygen of
at least 2 mg/L. Wintering predators also require D ≥ −3 K. Debit
1% of the current stock against fuel at exit. An unaffordable exit
loses the population. Active recruitment can refill fuel up to 10%
of live stock. Dormant populations have no feeding links, offspring,
selection or migration. The entire local cohort switches together.
Banks may emerge into water still too cold for replacement because
their cue omits temperature. The response is a population proxy
without explicit egg number, age distribution or staged hatching.

`activeSpecies` counts species feeding in at least one habitat.
`alive` also includes dormant species. The three stage counts are local.
Both `restingC` and `reserveC` are subsets of biomass and can overlap.
`maintenanceC` records rest and exit costs. `respirationC` is maintenance
plus the thermal charge. `reserveLossC` records reserve declines including
loss of carriers and transit losses. It overlaps the other accounts.
A running total can exceed the initial reserve after replenishment.

## Transport and numerical checks

At scheduled exchange dates, let D be the excess stock of the richer
habitat over the poorer one. The departure rate is 0.1 D per year and 90%
of departures arrive. Thus D′ = −0.19 D per year and a duration t removes
D (1 − exp(−0.19t))/1.9 from the donor. Carry fuel in proportion to live
mass. Keep S14 donor floors, arrival viability and age zero on arrival.
No global loss can be reversed. The three-argument `step` accepts time
since the last exchange, with zero at inserted physics substeps.

The isolated transport test uses starting fractions 1 and 0.2 over 20
years. Splitting into 1, 2, 16 or 256 intervals gives the analytic donor,
recipient, loss and fuel balances within 10⁻¹¹. This identity assumes
uninterrupted viable exchange without production or state switches.
Changing exchange dates during growth can still change cumulative loss.

`web::verify()` also tests the three deadlines just before, at and just
after depletion with 24, 48, 96 and 192 steps per year, wake and oxygen
conditions, stock bounds, dormant links and paired mechanism controls.
A separate uniform stress check used both habitats at 15 °C, 8 mg/L and
54 g C m⁻² yr⁻¹ export, then one year at −2 °C and zero export. Both
24 and 48 steps left 201 species with nine active and 384 local populations
dormant. Disabling rest left 84 active species. After two years of restored
conditions, all 201 remaining species were active. The unforced uniform
check (100 steps of 10,000 years) retained 256 species and all 960 links.
These synthetic checks exercise the response independently of the ice.

## Coupled replay and limits

The initial forced first seed at year 10 gave **96 versus 63 species**
when doubling resolution. There were 80 versus 15 local arrested cohorts
and 78 banked on both grids. Repeated floating-point subtractions could
leave fuel at the exact 10-year deadline. The amendment treats remaining
times within 10⁻¹⁰ years (about 3 ms) of the deadline as exhausted.
The initial comparisons are preserved in [initial.csv](../tools/reproduce/cryosphere/initial.csv).

Corrected first-seed counts and biomass at common observations follow.
The last column averages total transit losses across four forced seeds
at the end of the run. The two finest runs refine only the early crisis.

| Physics subdivision | Exchange calendar | Species year 10 | Species year 20 | g C year 20 | Mean lost g C |
|---|---|---:|---:|---:|---:|
| 1 | Original | 64 | 11 | 0.01456 | 0.0017992 |
| 2 | Original | 63 | 11 | 0.02896 | 0.0018182 |
| 2 | Every step | 63 | 11 | 0.02896 | 0.0018210 |
| 4 | Original | 63 | 12 | 0.03247 | 0.0018274 |
| 8 | Original | 64 | 12 | 0.03325 | 0.0018331 |

Changing the exchange calendar alone on the doubled grid changes mean
transit loss by about 0.15%. Year-20 biomass nearly doubles on initial
refinement. The coarsest grid resolves final collapse more consistently
than transient abundance.

In the first forced seed, ice covers the grid at the annual observations
from years 3 to 10. Under-ice production continues at a low rate but
export is zero at those dates. A local diagnostic in the original calendar
at year 20 finds four primary consumers, zero intermediate predators and
seven apex species. Across the four surviving primary ranges, local mean
export is 16.6–22.4 versus about 54 g C m⁻² yr⁻¹ initially. Temperature
anomalies are −4.7 to −1.7 K with oxygen about 11.6 mg/L. Evaluating the
S13 recruitment coefficient with the current traits gives 0.57–0.74
before thermal charges, below the replacement threshold of one.
By the next census at 22.85 years these primary consumers are gone.
The last apex populations have no prey. At 34.06 years they retain
0.19–0.20% of local capacity and at 38.91 years they are gone.
These are observation dates. The precise extinction times between
them are unresolved.

At one million years all four forced full runs lost every consumer,
as did the runs without regulation, rest or migration separately.
With transparent ice 38–39 species remain. Holding only consumer
temperatures at their initial values leaves 81–82. Recovery of the food
supply alone is insufficient in this experiment. None of these synthetic
contrasts calibrates a survival fraction for real K–Pg fauna.

## Empirical motivation

- [Fish winter inactivity](https://pmc.ncbi.nlm.nih.gov/articles/PMC6158517/)
  motivates seasonal savings through inactivity and cooling. The study
  distinguishes these from intrinsic metabolic suppression.
- [Watanabe et al.](https://doi.org/10.1073/pnas.1500316112) compare fish
  with and without regional endothermy. The temperature caps and oxygen
  response above are illustrative choices.
- [Clegg](https://pubmed.ncbi.nlm.nih.gov/9318130/) reports multiyear
  survival of dormant crustacean embryos in anoxia.
  [Oxygenation of sediments](https://pmc.ncbi.nlm.nih.gov/articles/PMC4633882/)
  shows a hatching response in zooplankton.
- [Sediment egg-bank survival](https://ecommons.cornell.edu/entities/publication/7a971b37-2f14-4dee-8213-b577cff1c933)
  provides a freshwater example of prolonged persistence. The 200-year
  full-fuel ceiling is an experimental parameter with no direct transfer
  to marine K–Pg species.
