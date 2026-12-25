# Science S17 · Hydrothermal refuges and predator diets

In the full impact scenario, **two apex species survive by eating
primary consumers directly**. All intermediate predators disappear.
The final three direct feeding links sustain a shorter food chain.
None of the original predator–prey links returns in the forced full runs.

[Web.h](../tools/reproduce/thaw/Web.h) builds on the
[S16 web](winter-web.md). The [registered assumptions](../tools/reproduce/thaw/protocol-web.json)
precede the calculations. All efficiencies, exchange coefficients and diet
costs are experimental choices. The population IDs describe abstract
consumers. No species occurrence or fossil loss was used to set the parameters.

## Two inputs with one energy ceiling

The experiment supplies q = 0.1 W/m² of hydrothermal source power on
the 64 ventilation cells and zero elsewhere. With one square metre per
cell the total is **6.4 W**. This external input represents both thermal
energy and free energy in reduced chemicals. It is separate from the
existing 2 W/m² ocean exchange under sea ice. The local patch loses
unused energy and heat to throughflow outside the modeled grid. Neither
the climate solver nor dissolved-gas solver receives these fluxes again.

Only the second habitat has access. On its contact cells, at most
95% of q warms a small patch. For ambient water T in °C, the used power is

```text
K = 5 W m⁻² K⁻¹ × 0.001
H = min(0.95 q, K max(0, 12 − T))
local temperature = T + H/K
```

The 0.001 is an assumed patch footprint. The 12 °C threshold stops
warming and leaves warmer water unchanged. The local temperature
enters the initial habitat reference, the physiological response,
and the S16 emergence cue. Applying patch temperature at contact
is an optimistic access assumption. Spatial density and competition
within the patch are unresolved.

The remaining 5% is a ceiling on available **chemical** power.
Aerobic carbon fixation draws on independent incoming water and
inorganic carbon. Use a year of 365 days and oxygen O in mg/L, equal
numerically to g/m³. One metre of fresh inflow per year supplies up
to O g O₂ per square metre. For a single active cell,

```text
J = min(0.05 q × 31,536,000, 12,500 O, 40,000 / 0.15)
oxygen used = J / 12,500                 g O₂ m⁻² yr⁻¹
carbon fixed = 0.15 J / 40,000          g C m⁻² yr⁻¹
```

Here J is spent donor energy in J m⁻² yr⁻¹. The last bound is an
assumed inflow of 1 g inorganic C m⁻² yr⁻¹. The annual sum of heat
and spent donor energy cannot exceed the source budget. The chemical
stream cannot receive unused thermal power. Zero O₂ gives zero carbon.
This simplified energy accounting excludes anaerobic pathways and
feedback on the surrounding gas reservoir. The S16 decay oxygen
diagnostic remains separate.

At most half the fixed carbon can enter primary consumers. Divide it
among active primary consumers having that cell in their range and
fill only their remaining needs. Gross production enters the lower
habitat's food cue as a carbon equivalent. With half-area weighting
and S16's remaining surplus equal to four times export, the cue adds
2 × fixed C / 4 to the local export proxy. This cue never credits
the ocean export, photosynthesis or detritus budgets. Initial stocks
and carrying capacities stay at S16 values.

## Food and cost ledger

The two networks retain their original prey lists, with 960 possible
ordinary links. The 192 primary species each make 10% of turnover
available to consumers. Each of two intermediate predators initially
has a right to 5%. The same division operates from intermediate to
apex predators. Intake is integrated over live stock up to the
disappearance threshold.

1. Reserve ordinary prey from each of the two inherited diet groups.
   Allow substitutions between them at a cost of 10% of substituted
   carbon. Apportion realized withdrawals within a group in proportion
   to prey turnover.
2. Keep the S16 indirect ration for intermediate predators. Their
   additional omnivorous route can draw only unclaimed, accessible
   plant carbon after primary consumption. Divide each cell's remainder
   among active intermediate predators in range.
3. Each apex predator has one disjoint set of twelve primary species.
   It can draw on their residual 10% turnover allowance after actual
   intermediate predation. Allocate this draw in proportion to
   the remaining allowances. Both omnivorous routes lose 20% of gross
   intake in handling. `switch_c` includes both categories of costs.

The consumer budget counts the new chemical and plant rations as
external inputs. Direct apex predation on primary species is an
internal transfer. Subtract it once from the source tier's losses.
Switching does not duplicate prey, and herbivory does not draw from
already consumed plant carbon. `no_switching` disables substitutions
between inherited groups. `no_omnivory` disables both added feeding
routes. `no_vents`, `no_heating` and `no_chemo` disable the combined
source, the heat channel and the donor channel respectively.

## What counts as a return?

An ordinary link has to carry positive intake while both endpoints
are alive and active. Initial presence alone has no feeding history.
A returned link requires prior observed use, an interruption, renewed
use and at least ten additional years of observations without another
gap. The first observation gets no credit for the preceding interval.
A separate count tracks persistent direct apex-to-primary connections.
One cannot infer continuous use between censuses on coarse steps.
Migration keeps the 317 dates of S16 and cannot recreate a globally
lost species.

The [meal trace](thaw/meals.csv) records each positive direct link
in the last interval of the two main forced runs. Sum `gross_c_year`
within each variant, resolution, seed, habitat and predator to get
its direct draw. Divide by the corresponding single
`apex_total_c_year` value to obtain that predator's gross diet share.
The denominator repeats across prey rows. The trace reports
`first_year` for the latest uninterrupted sequence of positive
observations and `stock_fraction` after the final movement.
Use [trials](thaw/trials.csv) to check consumption of the entire
primary and apex tiers. Last-interval rates are in g C/yr.
The other cost and chemical fields are cumulative over the run.

## Results and limitations

All 76 paired control histories met the viability screen. The full
and constant-albedo cases gave the same final species counts and
direct-link counts in all four seeds at both 317 and 634 steps.

| Forced case at 1 Myr | Primary | Intermediate | Apex | Direct apex links |
|---|---:|---:|---:|---:|
| Full | 4 | 0 | 2 | 3 |
| Without vent heat | 3 | 0 | 2 | 2 |
| Without chemical fixation or without either source | 0 | 0 | 0 | 0 |
| Without omnivory | 4 | 0 | 0 | 0 |
| Without ordinary switching | 4 | 0 | 2 | 3 |
| Constant albedo | 68 | 0 | 3 | 15 |
| Constant albedo without omnivory | 68 | 0 | 0 | 0 |
| Constant albedo without chemical fixation | 64 | 0 | 3 | 12 |

On the full primary grid the four surviving primary species consume
0.90745 g C/yr, entirely chemosynthetic in the final interval.
Predator 252 eats species 146 and 149. Predator 255 eats species 191.
These three links are observed at every census from year 0.375 onward.
The two predators receive 0.0108465 g C/yr gross at the end, entirely
through omnivory, with one fifth lost to handling. Their local stocks
are 45.0% and 43.4% of capacity. The last positive ordinary feeding
observation occurs in years 10.5–10.75 across seeds.

Under constant albedo the 15 final direct links are all observed
from year 15 onward on the primary grid. The three apex predators
consume 0.03695 g C/yr through these links. Their primary prey no
longer need the chemical ration in the final interval. Both cases
retain active predators without recovering the original network.

The focused `thaw::web::verify()` checks energy ceilings, anoxia,
the carbon inflow cap, single-channel ablations, exclusive rations,
fees and actual positive links. In a separate synthetic test with
vent access everywhere, one dark year at 24 or 48 steps leaves
224 ordinary feeding links. Return after renewed feeding is measured
only after sufficient subsequent observations. A 500-year blackout
without vent input followed by 1,000 benign years leaves no consumers.

## Empirical context

- [Davies & Davies](https://doi.org/10.5194/se-1-5-2010) estimate
  global heat flow. The prescribed corridor map and power split are
  scenarios, without geographical reconstruction of vent sites.
- [Geochemical energy from mixing](https://pubmed.ncbi.nlm.nih.gov/11541662/)
  and [McNichol et al.](https://doi.org/10.1073/pnas.1804351115)
  motivate donor-limited production in oxygenated mixing zones.
- [Multiple-prey functional responses](https://pubmed.ncbi.nlm.nih.gov/23422235/)
  and [experimental marine omnivory](https://doi.org/10.1007/s00227-010-1602-6)
  motivate distinguishing prey substitution from crossing trophic tiers.
  They do not determine the chosen handling fees or predict survival
  in this particular disturbance.
