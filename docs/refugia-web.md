# Science S14 · Local food webs, switching and recolonization

[Web.h](../tools/reproduce/refugia/Web.h) follows the
[registered food-web protocol](../tools/reproduce/refugia/protocol-web.json).
Its unit of persistence is a population of one species in one habitat.
Biomass, local occupancy, feeding links and unique species counts answer
different questions. In an isolated test below, **all 256 species survive
even when only half the feeding links remain active**.

## Habitat and food accounting

Each habitat has the [S13 network](crises-cascades.md) of 192 primary
consumers, 48 intermediate predators, 16 apex consumers and 480 directed
links. Each species uses the same four grid cells and the same identity
in both habitats. The 16 × 16 map controls conditions within these ranges.
There are 512 possible local populations. A cell is an environmental
sample shared by several consumers, not a separate population of every
species.

The first habitat receives surface water conditions. In the second,
the mask f weights upper and lower temperatures, oxygen concentrations,
calcification stress and sulfide stress as (1 − f) upper + f lower
before evaluating the local response. Each habitat uses its own initial
temperature map as reference. No access (f = 0 everywhere) supplies two
surface habitats. Independent drift streams can still separate them.

Each population receives half its species' S13 stock ceiling and effective
founder size. Primary consumers start with 9.60 g C in total, intermediate
predators 3.84 and apex consumers 0.96. Thus S13's initial **14.40 g C**
is preserved. S12 inheritance and demographic clocks are unchanged.
Species are assigned geographically by the centre row of their original
home cell, independent of which habitat survives. The output retains
all 16 row counts separately for each trophic tier.

The current surface PAR sets the S12 algal surplus. One fifth enters
the ocean model exactly once. Half the retained surplus supplies each
network, including its share of detrital turnover. This assumes direct
trophic access to surface production even in a deep refuge. It does
not imply photosynthesis at depth. Consumer stocks and food are outside
the ocean's inorganic carbon balance. There is no second input from
consumer waste. Internally each network computes S13 rates in twice
physical grams, then converts stocks, withdrawals and arrivals back to
physical grams using its half ceiling. `organicC` integrates the export
only once across 256 unit-area cells.

## Alternative prey

The [switching experiments of Murdoch (1969)](https://doi.org/10.2307/1942352)
motivate a flexible response to alternative prey. Here the mechanism is
a constrained dietary substitution. It is an assumption about a shortfall
in preferred prey, without a fitted predator response curve.

For each predator the S13 inherited preference first divides the maximum
demand D across prey groups A and B. Each group can supply at most its
share of the lower tier's integrated turnover. With inherited demands
Dₐ and Dᵦ and reserves Cₐ and Cᵦ, the amount redirected from B is

    Rᵦ = min(max(Cᵦ − Dᵦ, 0), max(Dₐ − Cₐ, 0) / 0.9).

Apply the symmetric rule for A. At most one group can have both a
short alternative and spare food. The predator receives 90% of the
redirected amount, and handling losses consume the remainder. The budget
checks total prey drawn, including handling losses. The substitution also
affects the marginal selection gradient at the reference preference.
Turning switching off leaves the inherited diet and its evolution active.

`switches` is the number of local predator populations drawing substitutes
during the current interval. A predator can count again in another
interval. The diet change reallocates feeding on existing links.
It does not invent a link to a new taxon.

## Donors, establishment and time resolution

Movement can sustain depleted populations or repopulate empty places.
This distinction is motivated by [experiments on connectivity and local
disturbance](https://pmc.ncbi.nlm.nih.gov/articles/PMC3084878/) and
[simulations of rescue and drainage](https://doi.org/10.1038/s41467-021-24877-0).
The rates below are scenario choices.

After both local networks complete the same interval of Δ years, take
the living population with greater carbon B as donor for that species.
The requested withdrawal is

    0.5 [1 − exp(−0.2 Δ)] (Bhigh − Blow).

Never draw below the donor's S12 disappearance threshold. Charge 10%
of withdrawn carbon in transit. Entry into an empty habitat requires
a surviving delivery at or above the local threshold and a predicted
low-density recruitment coefficient above one under the recipient's
conditions and food supply. The screen uses the donor's traits and the
interval's rations. A rejected transfer leaves the mass at home.
Frequencies in the recipient are weighted by retained and delivered
carbon. Gross withdrawal equals delivered mass plus transit loss.
All three are reported cumulatively in g C.

There is no outside source of species. Movement into an occupied
recipient can prevent extinction. Only settlement into an empty one
counts as recolonization. Global extinction is irreversible.

| Measure | Meaning |
|---|---|
| `alive`, `survivors` | Unique species overall and by trophic tier |
| `occupied`, `local`, `localTop` | Number of live populations, local totals and local apex counts |
| `links`, `activeLinks` | Links supported in both webs combined and separately |
| `biomassC`, `biomass` | Current live carbon overall and by tier |
| `recolonizations` | Cumulative successful arrivals into empty habitats, including repeats |
| `established` | Recolonized populations still observed after a span of at least ten years |
| `transient` | Episodes lost before ten years of positive observations were confirmed |
| `restoredLinks` | Previously interrupted links active again over at least ten observed years |

The initial link count describes potential feeding among living founders.
Subsequent observations require both members alive and positive prey
turnover during the block. Each prey has two consumers and each predator
maintains positive demand for both groups. A fresh arrival is recorded
at the **end** of the movement step with age zero. It can first feed
in the following block. The clock of a returning feeding link also
starts at zero at its first positive census. Repeated positive censuses
add the elapsed time between them. An observed absence resets the clock.

A 100-year block ending in the first detection earns zero years of
persistence. If two positive censuses are 100 years apart, the recorded
span is 100 years. The model cannot infer continuous survival or
identify undetected turnover inside that interval. Similarly, a
`transient` episode means insufficient evidence of sustained presence.
Its exact lifetime can be unresolved. These local clocks differ from
the aggregate return to 90% of a matched reference in the S14 report.

## Isolated controls

`refugia::web::verify()` checks donor viability, mixture, failed settlement,
transfer and feeding costs, new and interrupted link clocks, global
irreversibility, paired interventions and replay. At 15 °C, 8 mg/L
oxygen and 3 × 10²⁰ surface PAR photons m⁻² s⁻¹, both habitats retain
all species and links for a one-million-year uniform control.

For a separate mechanism check, set full deep access and a surface-only
sulfide stress score of one for a single one-year step. This intentionally
prevents recruitment on the surface for the whole interval before
movement. Then restore the original conditions for 20 years at 24 steps
per year, using seed 1. This test manipulates the stress score directly,
independent of the coupled crisis simulation.

| Movement | Switching | Species | Local populations | Links | Live g C |
|---|---|---:|---:|---:|---:|
| On | On | 256 | 512 | 960 | 13.905 |
| On | Off | 256 | 512 | 960 | 13.180 |
| Off | On | 256 | 272 | 480 | 6.977 |
| Off | Off | 256 | 272 | 480 | 6.634 |

After the shock 320 populations and 576 links remained. With both
mechanisms active, all 192 returning populations and 384 restored links
were present within two years, but **none** yet met the ten-year
criterion. All met it at 20 years. Migration cost 0.07915 g C on
0.79148 g C withdrawn. Doubling the resolution of the recovery phase
left the species, occupancy and link counts unchanged and gave 13.910 g C.

Resolving the shock itself changes the interpretation. At 24 or 48 steps
during the shock, repeated arrivals prevented local extinction. The final
network again had 512 occupied populations and 960 links, with **zero**
recolonizations. Endpoints alone cannot distinguish rescue from return.
The coupled analysis uses its own registered timelines and background
checks.

## Coupled controls and the migration calendar

The first 144 coupled background trajectories all retained at least
half of the founding species and living apex consumers in both habitats
after one million years. The full model retained all 256 species, 512
populations and 960 links in every background. Other controls can lose
species in the absence of a crisis. For example, the Toarcian
no-switch background retained 248 species on average.

The first time-refinement comparison found a substantial sensitivity
in transport costs, prompting a separate
[calendar diagnostic](../tools/reproduce/refugia/protocol-movement.json).
For example, the mean Toarcian background cost rose from 1.444 to
2.764 g C despite unchanged final species counts. This concern applies
to repeated transfers, even when individual carbon ledgers balance.

The withdrawal factor already includes elapsed time, scaling as 0.1 Δ
for a short interval and approaching one half for a long interval.
Between two widely spaced censuses, demography can rebuild the donor
excess. Subdividing such a block creates an additional opportunity to
transfer this renewed excess. Dividing the accumulated costs by the
common million-year duration leaves this sensitivity in the annual
means. No normalization by the number of transfers can reconstruct the
unobserved flows.

In the additional run, advance physics and population dynamics on all
634 intervals. Pass zero movement time on each inserted midpoint and
the entire elapsed time since the last scheduled transfer at each of
the original 317 boundaries. Suitability still uses the current biological
step. The table shows the original coarse, original fine and additional
calendar results in that order. Numbers are four-seed means after one
million years. Paired loss is background survivors minus forced survivors, divided by 256.

| Event | Biology / transfers | Paired loss | Transit g C | Arrivals | Established | Transient | Restored links | Live g C |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Toarcian | 317 / 317 | 0.08984 | 1.627 | 5 | 5 | 0 | 18 | 12.434 |
| Toarcian | 634 / 634 | 0.08984 | 3.131 | 10 | 5 | 5 | 18 | 12.434 |
| Toarcian | 634 / 317 | 0.08984 | 1.627 | 7 | 5 | 2 | 18 | 12.434 |
| PETM | 317 / 317 | 0.17188 | 0.627 | 14 | 14 | 0 | 73 | 11.654 |
| PETM | 634 / 634 | 0.17773 | 1.187 | 11.5 | 11.5 | 0 | 58 | 11.565 |
| PETM | 634 / 317 | 0.17773 | 0.625 | 12.5 | 12.5 | 0 | 64 | 11.565 |
| K–Pg | 317 / 317 | 0.83887 | 0.288 | 6.25 | 6.25 | 0 | 2.50 | 2.003 |
| K–Pg | 634 / 634 | 0.84082 | 0.534 | 6 | 6 | 0 | 1.25 | 1.977 |
| K–Pg | 634 / 317 | 0.84082 | 0.284 | 6 | 6 | 0 | 1.25 | 1.977 |

The largest coarse-to-fine shift in paired global loss was 0.00586,
below the registered 0.05 tolerance. The two 634-interval schedules
agreed on mean global loss and final active link counts. Returning to
the original transfer dates brought aggregate costs close to the coarse
values. Some establishment and restoration counts still depend on the
chosen dates. Especially in long blocks, the migration budget describes
a sequence of census-based transfers. These tests do not establish a
continuous-time dispersal rate or convergence of total migration costs.

GPU-TWIN: exempt — optional offline ecological reference.
