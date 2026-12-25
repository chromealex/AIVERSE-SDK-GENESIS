# Science S18 · Can a descendant fill a lost feeding role?

The [patch calculation](../tools/reproduce/horizons/Web.h) removes a
middle consumer. It separately measures survival of the other founders,
production of descendants and sustained replacement of the lost role.
The same founder protocol runs in five hypothetical environments.
It cannot establish that organisms exist on another world.

[The protocol](../tools/reproduce/horizons/protocol-web.json) fixed
the ecological criteria before the runs. The [observations](horizons/web.csv)
are simulated censuses of independent one-square-metre patches. The
experiments use each climate's final valid state, held fixed over 1200
years. They do not follow a biosphere through 100 Myr of climate history.
The snowball label denotes an initial planetary condition. Neither
satellite's simulated water inventory is evidence of life or oxygen.

## Food and energy supply

Only liquid habitats receive four initial abstract consumers. The dry
Mars control has zero stocks and zero births. The two satellite runs
use the central [maintained-orbit calculation](horizons-moons.md).
Both corresponding isolated orbits ended frozen. There would be no
liquid habitat under that alternative endpoint rule.

The Earth patches receive 8 mg/L of O₂ and the two satellite patches
0.1 mg/L by assumption. Replacing a one-metre column once per year
makes these numbers the annual oxygen budgets in g O₂/m². At most
one quarter can support chemical production. The [S17](thaw-web.md)
donor model uses 12,500 J per g O₂, 15% storage efficiency, 40,000 J per
g C and at most 1 g inorganic C per m² per year. Donor power is an
**independent** assumed redox supply, scaled numerically to 5% of
interior heat flux for the satellites and 5% of 0.1 W/m² for the two
terrestrial oceans. There is no conversion of already spent heat
to food or second warming of the water.

Both moons hit the same oxygen cap of 0.025 g O₂/m²/yr in the central
case, giving 0.001171875 g fixed C/m²/yr. Half the fixed carbon can
be eaten. At zero solar export the direct supply is therefore only
0.0005859375 g C/m²/yr. In illuminated patches the additional plant
ration is 0.07 × 4E from the [S16](winter-web.md) post-export surplus
with E in g C/m²/yr. The earlier detrital stock is absent. This is a
small isolated feeding experiment with shared resource limits.

## Descent and feeding

Initial carbon masses for IDs 0–3 are 0.01, 0.001, 0.0005 and 0.00005 g.
ID 0 is primary prey. ID 1 is an omnivore with inherited attack share
p = 0.25. ID 2 specializes on primary prey. The apex, ID 3, eats
turnover of specialist and descendant lines with p above one half.
At the year-100 census record the baseline, then export ID 2's entire
stock before the next step. ID 2 can never be assigned to a daughter.

From year 125 on, every 25 years an independent S12 counter sample
selects a living donor among ID 1 and its descendants in proportion to
their mass. A split transfers 5% of the donor's current stock. The
daughter keeps 90% of this share. The remaining 10% leaves the system.
Skip a split if either resulting stock would be below 10⁻¹⁰ g C.
Give the daughter a unique ID and add a uniform perturbation between
−0.45 and +0.45 to the parental p, bounded to [0,1]. Selection acts
through intake, yield, turnover and future donor mass. This is a
model of lineage divergence with a fixed branching clock. It does
not infer reproductive isolation or a measured speciation rate.

Each gram requests 1 g C per year. The omnivore family divides
requests between external food (1−p) and primary turnover (p).
Competitors receive the same fraction of each request when a food
type is limiting. At most one tenth of actual turnover goes to the
next tier. For a live stock B, gross intake I and interval t,

```text
yield Y = 0.5 − 0.1 p(1−p)
turnover m = 0.2 × 2^((T_K−283.15)/20) per year
B′ = B exp(−mt) + Y I (1−exp(−mt))/m
turnover carbon = B + Y It − B′.
```

The growth update is exact for fixed I. Intake requests use stocks
at step start. Compute the primary first, then omnivores and the
specialist, then the apex. Reserve oxygen against the worst-case
respired fraction of 0.525 before feeding. The unused share of that
reservation goes unspent. Actual respiration is (1−Y)It, debited at
32/12 g O₂ per g C. Unconsumed turnover and sub-threshold remains
leave the patch. Internal meals reduce this loss once. Initial stock
plus cumulative external food eaten equals final stock plus respiration,
unused turnover, the deliberate removal and split losses.

## Criteria and trace

An eligible vacancy requires a living specialist feeding for at
least the last 50 years before removal. A daughter must eat more than
half its actual carbon diet as primary prey and draw at least one
tenth of the removed specialist's final rate for 50 consecutive
years. This defines `filled`. A separate `chain` requires prior apex
feeding and 50 consecutive years of onward consumption from the
qualifying line. The exported `to_apex_rate` apportions measured
apex intake in proportion to eligible turnover. All rates are g C/yr.
The table reports the strongest qualifying line, preferring a line
with the sustained apex connection. Time fields `first` and
`first_chain` are −1 until first success. A former success need not
still hold at the final census.

## Results

| Endpoint | Full runs with replacement | With sustained onward feeding | With replacement at half-step |
|---|---:|---:|---:|
| Earth | 0/4 | 0/4 | 0/4 |
| Initially ice-covered Earth | 4/4 | 4/4 | 4/4 |
| Dry Mars | No initial chain | — | — |
| Europa, maintained orbit | 4/4 | 4/4 | 4/4 |
| Enceladus, maintained orbit | 4/4 | 3/4 | 4/4 |

Earth produced 43 surviving descendants in each full run, yet none
met the functional criterion. Raising the assumed oxygen supply by
a factor of ten changes that outcome in all four trials. On both
satellites the replacement disappears if the donor supply is removed.
Neither freezing the diet at its inherited value nor disabling
branching produced a replacement on any body. Turning off oxygen
prevents intake entirely. These switches test the specified model,
without an empirical estimate of success probability.

For example, on Enceladus with seed 3, line 6 descended from ID 1.
Its attack share rose from 0.25 to 0.659. At year 1200 it takes
1.292 × 10⁻⁵ g C/yr from primary prey, 66.9% of its diet, versus the
old specialist's 1.953 × 10⁻⁵ g C/yr. This qualifies for 1025 years.
The apex has vanished and onward intake is zero. On Europa the same
line and seed supply 1.208 × 10⁻⁶ g C/yr to a surviving apex consumer.
The contrast illustrates why a filled role and a restored chain are
reported separately.

[The audit](../tools/reproduce/horizons/ecology.py) checks all 1620
census rows. The largest scaled carbon residual was below 2.3 × 10⁻¹⁴.
Halving the one-year step changed the number of qualifying lines
in two of twenty matched scenarios, with unchanged binary occupancy.
The four seeds sample branching decisions, without measuring the
uncertainty of climate, oxygen or trophic assumptions.

[Evolving niche-model webs](https://pubmed.ncbi.nlm.nih.gov/18164730/)
motivate inheritance with ecological selection.
[Rewiring after extinctions](https://www.sciencedirect.com/science/article/pii/S1439179111001186)
motivates measuring food flow independently of species counts.
The present rates, shares and duration thresholds are explicit choices.
