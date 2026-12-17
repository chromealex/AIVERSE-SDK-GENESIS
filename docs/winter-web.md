# Science S16 · Emergence, detritus and active food webs

[Web.h](../tools/reproduce/winter/Web.h) follows the
[registered design](../tools/reproduce/winter/protocol-web.json) and
reuses [S15](cryosphere-response.md) physiology, two connected habitats,
S14 diet switching and scheduled movement. Each of the 256 consumer
identities can occupy either or both habitats. The ecological parameters
are hypothetical. Neither fossil losses nor post-impact food availability
were used to fit them.

## Which animals return?

The S15 winter, arrest and bank stages retain their entry, survival and
fuel rules. While a cohort is dormant it has neither offspring nor feeding
links. Shares in one cohort experience the same mortality and costs, so a
single stock carries all shares still waiting. As food and temperature
recover, up to three equal parts of the original surviving cohort resume
activity at different times. Each exit requires at least 2 mg O₂/L and
both conditions in its row, evaluated over the four local cells.

| Share | Minimum current production / initial production | Minimum temperature anomaly |
|---|---:|---:|
| First | 0.25 | −6 K |
| Second | 0.50 | −3 K |
| Last | 0.75 | −1 K |

Production uses the ratio of summed export, proportional to surplus.
For an initially empty range, the ratio is zero until any production,
then one. The temperature anomaly uses each habitat's own reference.
Conditions are sampled once per step. A large change can release
several shares at the same time. The awakening counter records successful
local release events, so simultaneous shares count once. An exit consumes
1% of the released body carbon from its fuel. The active population inherits
the mass-weighted traits and neutral marker of returning animals.

Only active stock can grow. Sleeping siblings reserve their fraction of
capacity. Excess growth leaves as crowding loss. For simplicity a population
can hold only one dormant cohort at a time. Active siblings cannot re-enter
until the cohort has finished emerging or died. Either population retaining
a dormant fraction suspends exchange of that species. Fully active
populations exchange with the [S15 elapsed-time rule](cryosphere-response.md)
and the same 317 dates on all time grids. Settlement of an empty site
still requires the ordinary diet to support it. An alternative ration alone
cannot found a colony. No local stock can return after global extinction.

- `no_stagger` releases the whole cohort on the middle cue.
- `legacy_exit` uses the S15 quarter-production cue, allowing any
  temperature for primary consumers and requiring at least −3 K anomaly
  for wintering predators.
- `no_rest` leaves all local populations active until death.

Use `active_local + dormant − partial = occupied`. A partly active colony
is present in both counts. At the species level a single active site
suffices for `active`, while `alive` includes fully dormant survivors.
Reporting both separates persistence from renewed feeding. The 960 possible
links represent the original explicit prey network. The indirect resource
channel has neither additional species identities nor links in this count.

## A single carbon source

For each surface cell, let E be the physical export in g C m⁻² yr⁻¹.
Only E enters ocean chemistry. The remaining surplus F = 4E is shared by
the web across two equal-area habitats. The animal code returns the input
E unchanged, including in the controls. Both habitats calculate the rates
per unit area before weighting stocks and fluxes by one half. Summing
over the 256 one-square-metre cells yields g C for the reported totals.

Of F, 70% goes to the ordinary plant pathway, with 10% of that accessible.
The other 30% supplies stored detritus D. Initially D equals a year of
local input. Given O in mg O₂/L, the assumed mobilization rate is
k = O/(O+2) yr⁻¹. During t years at constant input I = 0.3 F,

- D′ = D exp(−kt) + I(1 − exp(−kt))/k, with D′ = D + It at k = 0.
- Released carbon Q = D + It − D′.
- Primary consumers can take at most 0.1 Q from stored material.
- A separate 0.3 Q supports microbial production and then small grazers.
  The illustrative efficiencies 0.25 and 0.10 give 0.0075 Q in supplementary
  food for intermediate predators. Divide each cell's grant equally among
  the active predators using that cell. Apply ordinary prey and switching
  first, then fill only the remaining ration. Intake integrates over
  actual live predator stock. The supplementary carbon is an external
  supply to this tier, never a second withdrawal from prey turnover.
- Decay consumes Q less both allocated shares. Unused portions of either
  ration leave the model. `decay + detritus + alternative ≤ released` in the
  archived table. Here `detritus` means direct intake, while `debris`
  is the standing store. The independent stock identity is
  `debris + released = initial debris + 1.2 × export_c`.

Oxygen consumption from decay is (32/12) × oxidized C in g O₂, reported
as `detritus_o2` separately from S15 thermal expense. At zero oxygen
there is no detrital release, at 2 mg/L the rate is half the asymptote.
These fluxes use externally supplied oxygen concentrations. They do not
draw again on the S14 column or predict the feedback of local respiration
on oxygen availability. Long integrations can demand many times an
instantaneous oxygen inventory.

`no_detritus` starts with zero stored material and sends all new detritus
out of the modeled area. The stock identity then has zero on both sides
after excluding these inputs. `no_alternative` preserves direct feeding,
sending the indirect share to decay. Neither control alters export.

## Checks

The built-in `winter::web::verify()` compares the analytic release integral
on 1, 8 and 64 substeps. It also checks no release in anoxia, saturating
supplementary rations, three emergence dates under 1, 4 and 16 subdivisions,
the control switches, occupancy, fuel and carbon bounds. After an isolated
500-year cold blackout depletes all populations, 1,000 benign years cannot
restore any species or link.

## Results from the coupled winter experiment

All 88 control runs retained at least 128 species and apex consumers in
both habitats. The occupancy and carbon identities above held in all
1,056 checkpoint rows, including the later fixed-albedo refinements. The table shows the first census after the last
positive count in each column, on the original calendar. Times are years
after the impulse. The four seeds agreed except where a range is shown.

| Scenario | Zero explicit links | Zero active species | Zero surviving species | Active species at 1 Myr |
|---|---:|---:|---:|---:|
| Full | 10 | 44.44 | 219.47 | 0 |
| Uniform dust or reversed dipole | 10 | 44.44 | 219.47 | 0 |
| No indirect feeding | 7 | 38.91 | 219.47 | 0 |
| No detritus | 6.5 | 38.91 | 219.47 | 0 |
| No dormancy | 9.75–10 | 44.44 | 44.44 | 0 |
| Constant albedo | 10 | — | — | 64 |
| Constant albedo, simultaneous median cue | 10 | — | — | 58–60 |
| Constant albedo, S15 exit cue | 10 | 44.44 | 44.44 | 0 |
| Constant albedo, no detritus | 6.5 | — | — | 64 |
| Constant albedo, no indirect feeding | 7 | — | — | 64 |

In the full run 64 species persisted in dormancy at year 192.12.
The next census was at 219.47, beyond the nominal 200-year fuel limit.
The last observation of active animals was at 38.91 years. A dormant
reserve therefore prolonged survival while the original web had already
lost its feeding links. Changing the dust pattern shifted transient biomass
slightly without changing these observation dates. This comparison concerns
redistribution of a fixed dust inventory.

The full model never regained 90% of concurrent control food. Under fixed
albedo the export first returned to that threshold in year 19.25. With
staggered emergence 105–108 local populations were partly active at year
20. At one million years only the 64 bank-capable primary species survived.
Their biomass averaged 3.14 g C, versus 2.51 without detritus. Earlier
or simultaneous emergence costs some or all of these survivors. The
indirect food pathway delayed link loss without restoring predators.
**No forced run restored the original feeding network.**

The three full timelines gave first observations without active animals
at 44.44, 41.67 and 40.29 years. Observations without dormant survivors
came at 219.47, 205.79 and 219.47. The finest grid uses four
intervals per base interval only through the first endpoint
after year 40. It inherits the coarse spacing around year 200. At year 20
the first seed had 70 survivors and six active species on each grid, with
biomass 0.785, 0.781 and 0.773 g C. No exact within-interval date follows
from the censuses.

## What motivates the mechanisms

[Temperature-dependent hatching in coastal zooplankton](https://doi.org/10.1111/maec.70012)
supports a thermal cue in some species. [Hatching timing among
ostracods](https://doi.org/10.1002/jez.1931) illustrates variability
in temporary ponds. These observations motivate variability and give
no universal values for the three marine anomaly thresholds.
[Carbon tracers in oligotrophic waters](https://pmc.ncbi.nlm.nih.gov/articles/PMC11938127/)
show bacterial carbon transfer to grazers alongside respiratory losses.
A flux through two fixed efficiencies is a simplified representation.
Microbial abundances, age-specific hatching and oxygen replenishment
are unresolved. The results describe sensitivities of the stated
model and cannot establish the historical fate of any taxon.
