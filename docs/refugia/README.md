# S14 · Spatial refuges and marine food webs

[Methods and CLI](../refugia.md) · [Ocean budgets](../refugia-ocean.md) · [Food webs](../refugia-web.md)

**The external Antarctic comparison failed.** The model minus observed loss is -52.0 percentage points. The prespecified tolerance is 15 percentage points. The comparison uses the same K–Pg event as S13 and a new fossil series. No fossil measurements enter the simulator.

Before imposing a crisis, 144/144 original controls retained at least 128 species, with living top consumers in both habitats at 1 Myr. The additional 12 pairs use a fixed migration calendar. Four more K–Pg pairs isolate the direct consumer temperature response.

![Two refuge masks, paired survivor means and K–Pg basal survival by anchor latitude](refuges.svg)

## Seymour Island and model latitude bands

### 20 synthetic basal species × four repeats

The primary comparison pools both polar bands. The repeated counts are dependent. Basal species have a four-cell range classified by the initial anchor. The low-latitude comparison uses rows 6–9. The secondary predator comparison combines middle and top tiers.

| Proxy | Band | Control survivors | Forced survivors | Loss |
|---|---|---:|---:|---:|
| benthos | polar | 80 | 80 | 0.0% |
| benthos | low | 216 | 0 | 100.0% |
| cephalopods | polar | 48 | 0 | 100.0% |
| cephalopods | low | 40 | 0 | 100.0% |

[Witts et al. (2016)](https://doi.org/10.1038/ncomms11738) provide composite last appearances, a local proxy affected by sampling, preservation, bin widths and range shifts. Model losses count global absence at 1 Myr. No conversion between stratigraphic height and model year is assumed.

| Fossil cohort | Minimum records | Ambiguous bins excluded | Last appearances / at risk | Fraction |
|---|---:|---|---:|---:|
| benthos | 0 | no | 13/25 | 52.0% |
| benthos | 2 | no | 12/24 | 50.0% |
| benthos | 3 | no | 9/20 | 45.0% |
| benthos | 5 | no | 9/20 | 45.0% |
| cephalopods | 0 | no | 6/8 | 75.0% |
| cephalopods | 0 | yes | 6/6 | 100.0% |

The primary 1,000–1,007.5 m screen includes rare taxa. Requiring at least five occurrences changes the apparent benthic loss from 52% to 45%. Two flagged cephalopod bins cross the boundary. [All cuts](fossils.csv) · [Model denominators](spatial.csv) · [Anchor rows](latitude.csv).

### Why the latitude contrast needs caution

These [post-run diagnostics](winter.csv) cover the first 20 years. Surface is the unconstrained S12 temperature. Upper and lower water are the thermal inputs to the two habitats. Values are band means.

| Band | Surface initial → min °C | Upper water initial → min °C | Lower water initial → min °C | Minimum export g C m⁻² yr⁻¹ |
|---|---:|---:|---:|---:|
| polar | -1.02 → -56.63 | 0.00 → 0.00 | 0.00 → 0.00 | 0.00 |
| low | 26.35 → -50.02 | 26.35 → 0.00 | 18.35 → 7.96 | 0.00 |

The inherited water floor of 0 °C hides polar cooling from consumers adapted to the local initial water. Low-latitude animals experience a much larger thermal departure. This is a plausible contributor to an exaggerated contrast. The design does not isolate it from physiology, food supply or dispersal. No ice cover shuts off light separately. The [global bivalve study](https://pubmed.ncbi.nlm.nih.gov/11537491/) found no simple gradient outside rudists, while a [network analysis](https://doi.org/10.1038/srep01790) identified conditional spatial selectivity. Neither supplies a numeric target here.

### Additional test after observing the contrast

Only the temperatures supplied directly to consumers are held at their local initial values. This removes direct thermal selection and temperature-dependent oxygen demand. Light, gas exchange, oxygen supply and chemistry follow their original histories. The predeclared Antarctic score above remains unchanged.

| Consumer temperatures | Polar basal loss | Low-latitude basal loss | Low minus polar |
|---|---:|---:|---:|
| full | 0.00% | 100.00% | +100.00 pp |
| fixed_temperature | 0.00% | 0.00% | +0.00 pp |

Holding consumer temperatures fixed removes the entire measured latitude contrast in this model. All 256 species survive that diagnostic. It combines thermal tolerance and oxygen demand, so it cannot identify their separate contributions or validate the polar temperature floor.

## Paired effects at one million years

Rows give four-seed means in [registered variants](contrasts.csv). Loss is the difference in species counts divided by the original 256. Δ is the signed change from full in percentage points. The two masks preserve area and latitude coverage. Only the second habitat has access to deeper water.

| Event | Variant | Controls alive¹ | Control | Forced | Loss | Δ pp | Links | Established | Restored links |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| toarcian | full | 4/4 | 256.00 | 233.00 | 8.98% | +0.00 | 728.00 | 5.00 | 18.00 |
| toarcian | no_access | 4/4 | 256.00 | 233.00 | 8.98% | +0.00 | 728.00 | 0.00 | 0.00 |
| toarcian | no_vent | 4/4 | 256.00 | 233.00 | 8.98% | +0.00 | 534.00 | 39.00 | 125.00 |
| toarcian | neither | 4/4 | 256.00 | 233.00 | 8.98% | +0.00 | 728.00 | 0.00 | 0.00 |
| toarcian | cluster | 4/4 | 256.00 | 233.00 | 8.98% | +0.00 | 728.00 | 9.00 | 19.00 |
| toarcian | no_switch | 4/4 | 248.00 | 213.00 | 13.67% | +4.69 | 458.00 | 7.00 | 32.00 |
| toarcian | no_migration | 4/4 | 256.00 | 233.00 | 8.98% | +0.00 | 710.00 | 0.00 | 0.00 |
| toarcian | half_transfer | 4/4 | 256.00 | 233.00 | 8.98% | +0.00 | 728.00 | 4.00 | 18.00 |
| toarcian | double_transfer | 4/4 | 256.00 | 233.00 | 8.98% | +0.00 | 728.00 | 5.00 | 18.00 |
| toarcian | half_mix | 4/4 | 256.00 | 233.00 | 8.98% | +0.00 | 728.00 | 9.00 | 39.00 |
| toarcian | double_mix | 4/4 | 256.00 | 233.00 | 8.98% | +0.00 | 728.00 | 3.00 | 12.00 |
| petm | full | 4/4 | 256.00 | 212.00 | 17.19% | +0.00 | 592.00 | 14.00 | 73.00 |
| petm | no_access | 4/4 | 256.00 | 212.00 | 17.19% | +0.00 | 592.00 | 0.00 | 0.00 |
| petm | no_vent | 4/4 | 256.00 | 212.00 | 17.19% | +0.00 | 571.00 | 77.00 | 259.00 |
| petm | neither | 4/4 | 256.00 | 212.00 | 17.19% | +0.00 | 592.00 | 0.00 | 0.00 |
| petm | cluster | 4/4 | 256.00 | 212.00 | 17.19% | +0.00 | 592.00 | 17.00 | 81.00 |
| petm | no_switch | 4/4 | 255.50 | 190.00 | 25.59% | +8.40 | 296.00 | 10.00 | 55.00 |
| petm | no_migration | 4/4 | 256.00 | 212.00 | 17.19% | +0.00 | 519.00 | 0.00 | 0.00 |
| petm | half_transfer | 4/4 | 256.00 | 213.00 | 16.80% | -0.39 | 602.00 | 13.00 | 72.00 |
| petm | double_transfer | 4/4 | 256.00 | 212.00 | 17.19% | +0.00 | 592.00 | 14.00 | 73.00 |
| petm | half_mix | 4/4 | 256.00 | 212.00 | 17.19% | +0.00 | 592.00 | 20.00 | 90.00 |
| petm | double_mix | 4/4 | 256.00 | 213.00 | 16.80% | -0.39 | 602.00 | 10.00 | 53.00 |
| kpg | full | 4/4 | 256.00 | 41.25 | 83.89% | +0.00 | 17.00 | 6.25 | 2.50 |
| kpg | no_access | 4/4 | 256.00 | 28.00 | 89.06% | +5.18 | 12.00 | 0.00 | 0.00 |
| kpg | no_vent | 4/4 | 256.00 | 34.75 | 86.43% | +2.54 | 10.00 | 2.25 | 0.00 |
| kpg | neither | 4/4 | 256.00 | 27.00 | 89.45% | +5.57 | 10.00 | 0.00 | 0.00 |
| kpg | cluster | 4/4 | 256.00 | 43.00 | 83.20% | -0.68 | 30.50 | 8.00 | 9.25 |
| kpg | no_switch | 4/4 | 250.00 | 41.25 | 81.54% | -2.34 | 17.00 | 6.25 | 2.50 |
| kpg | no_migration | 4/4 | 256.00 | 41.25 | 83.89% | +0.00 | 14.50 | 0.00 | 0.00 |
| kpg | half_transfer | 4/4 | 256.00 | 39.25 | 84.67% | +0.78 | 17.00 | 8.25 | 2.50 |
| kpg | double_transfer | 4/4 | 256.00 | 40.75 | 84.08% | +0.20 | 17.00 | 3.75 | 2.50 |
| kpg | half_mix | 4/4 | 256.00 | 39.50 | 84.57% | +0.68 | 12.00 | 6.50 | 0.00 |
| kpg | double_mix | 4/4 | 256.00 | 41.50 | 83.79% | -0.10 | 17.00 | 5.50 | 2.50 |

¹ Controls passing the species and predator thresholds. Dispersal can restore local populations and links without saving additional global species. Links measure active trophic connections, including the two replicated habitats. Establishment and restoration require ten observed years.

Under K–Pg forcing, access and extra ventilation together leave 41.25 species on average, compared with 27 when both are disabled. Clustering leaves 43. The unforced counterparts retain 256 species. The same combined access and ventilation comparison leaves global counts unchanged for the Toarcian and PETM, despite shifts in the numbers of local establishments and restored links.

## Timing and numerical limits

Paired loss should shift by at most 5 percentage points under interval bisection. The extra 634/317 run keeps the original migration opportunities. It diagnoses the cost of allowing more transfers.

| Event | Biology / transfers | Loss | Δ pp | Transit cost g C | Arrivals | Established | Transient | Restored links | Live g C |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| toarcian | 317/317 | 8.98% | +0.00 | 1.627 | 5.00 | 5.00 | 0.00 | 18.00 | 12.434 |
| toarcian | 634/634 | 8.98% | +0.00 | 3.131 | 10.00 | 5.00 | 5.00 | 18.00 | 12.434 |
| toarcian | 634/317 | 8.98% | +0.00 | 1.627 | 7.00 | 5.00 | 2.00 | 18.00 | 12.434 |
| petm | 317/317 | 17.19% | +0.00 | 0.627 | 14.00 | 14.00 | 0.00 | 73.00 | 11.654 |
| petm | 634/634 | 17.77% | +0.59 | 1.187 | 11.50 | 11.50 | 0.00 | 58.00 | 11.565 |
| petm | 634/317 | 17.77% | +0.59 | 0.625 | 12.50 | 12.50 | 0.00 | 64.00 | 11.565 |
| kpg | 317/317 | 83.89% | +0.00 | 0.288 | 6.25 | 6.25 | 0.00 | 2.50 | 2.003 |
| kpg | 634/634 | 84.08% | +0.20 | 0.534 | 6.00 | 6.00 | 0.00 | 1.25 | 1.977 |
| kpg | 634/317 | 84.08% | +0.20 | 0.284 | 6.00 | 6.00 | 0.00 | 1.25 | 1.977 |

Global losses are less sensitive than aggregate movement costs. Repeated relocation of regenerated biomass charges additional transit losses at shorter census intervals. Integrated costs have not converged.

The following ranges use the original block schedule. A return requires 90% of a positive contemporary control after a dip. A sustained return lasts through 1 Myr, with at least ten elapsed years of observations. Dates are right endpoints of blocks. A dash means no qualifying observation. [All schedules](recovery.csv).

| Event | Metric | Minimum ratio | Trough year | First year back | Lasting start year | Sustained |
|---|---|---:|---:|---:|---:|---:|
| toarcian | biomass | 0.6302 | 300000 | 475000 | 475000 | 4/4 |
| toarcian | links | 0.7396 | 287500 | — | — | 0/4 |
| petm | biomass | 0.4328–0.4329 | 51406.492 | — | — | 0/4 |
| petm | links | 0.5406 | 51406.492 | — | — | 0/4 |
| kpg | biomass | 0.0583–0.0584 | 11.5 | — | — | 0/4 |
| kpg | links | 0.0125–0.0229 | 50.7697–57.9964 | — | — | 0/4 |

## Repeat of S13 comparisons

The [original S13 background](../crises/README.md) collapsed in all 160 cases. Its lagged organic flux was also inconsistent at variable step sizes. S13 rows show every synchronous retention setting. S14 transports the simultaneous export through both layers. These historical comparisons were already seen.

The [Toarcian estimate](https://doi.org/10.1038/s41467-024-53000-2) is 26% ±10 pp for this screen. The [PETM](https://doi.org/10.1146/annurev-earth-040610-133431) should have smaller broad losses. The [Cleveland Basin](https://doi.org/10.5281/zenodo.11400588) gives predator loss minus basal loss -0.3707 based on 8→6 and 29→11 taxa. Guild loss uses the respective 300 kyr control.

| Model | Toarcian | PETM | Within range | Correct order | Predator − basal | Correct sign |
|---|---:|---:|---|---|---:|---|
| S13 lagged | — | — | — | — | — | — |
| S13 0% | 13.67% | 25.39% | no | no | +0.4405 | no |
| S13 10% | 25.78% | 34.77% | yes | no | +0.6434 | no |
| S13 25% | 22.95% | 45.21% | yes | no | +0.5714 | no |
| S13 50% | 1.17% | 7.13% | no | no | — | — |
| S13 100% | — | — | — | — | — | — |
| S14 | 8.98% | 17.19% | no | no | +0.1927 | no |

Maximum scaled carbon, oxygen-equivalent or transfer residual 5.19e-11. [Water and sediment budgets](ocean.csv) · [Endpoint checks](trials.csv) · [Full time series](trajectory.csv).
