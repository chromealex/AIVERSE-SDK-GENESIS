# S17 · Can volcanic carbon reopen an ice-covered ocean?

**No opening occurred before the greenhouse calculation reached its limit.**
The food-web experiment found a second route to survival. Six species persisted
under ice, including two apex predators. Neither the middle tier nor the
original feeding links returned. [Methods, inputs and commands](../thaw.md)

## A bound on the time covered

The [carbon ledger](snow.csv) starts under 25 m of ice and 94% of present
sunlight. At 5.4 trillion mol C per year, CO₂ rose from 280 to 10,000 ppm in
**318,000 years** on both grids. That is the end of the supported calculation.
The volcanic scenario gives no date for deglaciation. Neither the Sturtian
(56 Myr) nor the Marinoan (4 Myr) duration test could confirm the mechanism.

| Scenario | Last time, Myr | Ice at stop | Interpretation |
|---|---:|---:|---|
| Full or no weathering | 0.318 | 100% | CO₂ limit |
| Double or tenth of source | 0.159 or 3.18 | 100% | CO₂ limit |
| Retain half | 0.636 | 100% | CO₂ limit |
| Remove 95% or 99% at source | 6.36 or 31.8 | 100% | CO₂ limit |
| No source | 60 | 100% | Completed horizon |
| Fixed albedo | 60 | 0% | Below half cover from 10 kyr |
| Fixed albedo, no source | 60 | 12.5% | Below half from 20 or 10 kyr |

The final two experiments cross the threshold even without requiring a
volcanic source. Both miss the geological intervals by a wide margin. Dates
at the first few grid boundaries have poor resolution.
[All 13 variants at 10 and 5 kyr steps](durations.csv)

**Can seasonal peaks reverse the result?** From the same frozen endpoint,
holding CO₂ at 10,000 ppm for 100 more years, every cell stayed closed at
12, 24 and 48 steps per year. Annual sunlight and zero obliquity controls
also stayed frozen. With fixed albedo the global first-year maximum open
fraction was 42.9%, 43.5% and 43.8%. It reached 100% by the end.
The [annual means and maxima](polar.csv) describe a separate restart.
The [seasonal diagnostics](seasons.csv) also show how sunlight and water
temperature vary at today's gas levels. Local summer temperature maxima
remain sensitive to time resolution.

![Latitude bands through the year and month four controls](seasons.svg)

## Deglacial temperature test

[NOAA SYNTRACE](https://doi.org/10.25921/bsgp-3v40) supplied 59 files.
Five lacked calendar ages, three lacked an eligible SST field, twelve lacked
a youngest reference and four lacked a second bin. **35 records from 34
cores** in 27 model cells contributed 308 paired differences. MD97-2120
has two proxy records. Both carry the registered record weight.
The model reduced the mean absolute error from 1.219 to **0.976 K**, meeting
the 2 K and improvement tests. The prescribed gas history was external.
The score concerns temperatures conditional on that history.

| Gases | Step, yr | MAE, K | Bias, K | Same sign | Opposite | Model flat only |
|---|---:|---:|---:|---:|---:|---:|
| full | 100 | 0.9762 | -0.3433 | 148 | 39 | 119 |
| co2 | 100 | 1.0015 | -0.3783 | 141 | 27 | 138 |
| ch4 | 100 | 1.1892 | -0.6104 | 141 | 27 | 138 |
| constant | 100 | 1.2190 | -0.6450 | 0 | 0 | 306 |
| zero | 100 | 1.2190 | -0.6450 | 0 | 0 | 306 |
| full | 50 | 0.9770 | -0.3448 | 141 | 27 | 138 |
| co2 | 50 | 1.0022 | -0.3797 | 141 | 27 | 138 |
| ch4 | 50 | 1.1893 | -0.6106 | 141 | 27 | 138 |
| constant | 50 | 1.2190 | -0.6450 | 0 | 0 | 306 |
| zero | 50 | 1.2190 | -0.6450 | 0 | 0 | 306 |

Positive means the older bin was cooler. Observations include 188 cooler,
118 warmer and two ties. Both ties are also flat in the model. The sign
diagnostic treats magnitudes ≤10⁻⁸ K as zero to suppress roundoff.
In the full run 119 nonzero differences were predicted flat, rising to
138 under refinement. The pooled error conceals this lack of temporal detail.
[Paired residuals](core-errors.csv) · [Scores](core-scores.csv) · [Grid](transition.csv)

## Repeated comparisons

| SST test | Centres | S17 MAE, K | S16 | Uniform | Zero | Criterion |
|---|---:|---:|---:|---:|---:|---|
| [PRISM3 warming](prism-scores.csv) | 83 | 1.824 | 1.823 | 1.823 | 2.530 | Pass, uniform slightly better |
| [MARGO cooling](margo-scores.csv) | 307 | 11.829 | 20.540 | 4.096 | 2.323 | Miss |

MARGO cooling averaged 13.79 K against 2.06 K in the data. Ice was present
at 99 of 307 centres. [MARGO sites](margo-residuals.csv) and [PRISM3 sites](prism-residuals.csv)
use the same matching rules as S16. See the high-latitude scores separately.

![Mapped anomalies on sampled cells](climate.svg)

At Seymour Island, 13 of 25 benthic taxa had terminal last occurrences
(52%, or 9/20 with at least five records). The model lost 40 of 48 polar
basal entries (83.33%, **+31.33 points**, outside ±15). The refined grid
retained 8 of 47. The original plan referenced 20 synthetic basal species
per seed in S16. **Only 12 per seed remained in the new controls** on the
primary grid. Four seed repetitions share species. S16 retained 0 of 80,
so the changed denominator prevents a direct interpretation of the apparent
gain. Local last occurrences can reflect preservation and sampling, and
global model losses in coarse polar bands have a different meaning.
[Fossil sensitivity](fossils.csv) · [Polar and low-latitude counts](seymour.csv)

## Who survived the impact winter?

All 76 controls retained at least 128 species with apex consumers in both
habitats. Means are over four seeds. Loss is the control minus the forced
count divided by the original 256. The last two link counts require actual
feeding. Grid 1 has 317 intervals and grid 2 has 634, with a common migration
calendar. Results are at one million years.

| Variant | Grid | Control | Forced | Basal | Middle | Apex | Original links | Direct links | Loss % |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| full | 1 | 242 | 6 | 4 | 0 | 2 | 0 | 3 | 92.19 |
| no_feedback | 1 | 256 | 71 | 68 | 0 | 3 | 0 | 15 | 72.27 |
| no_seasons | 1 | 256 | 6 | 4 | 0 | 2 | 0 | 3 | 97.66 |
| no_tilt | 1 | 243 | 11 | 7 | 0 | 4 | 0 | 6 | 90.62 |
| no_clouds | 1 | 242 | 6 | 4 | 0 | 2 | 0 | 3 | 92.19 |
| no_gases | 1 | 240 | 8.75 | 6.75 | 0 | 2 | 0 | 3 | 90.33 |
| no_vapour | 1 | 256 | 6 | 4 | 0 | 2 | 0 | 3 | 97.66 |
| no_vents | 1 | 229 | 0 | 0 | 0 | 0 | 0 | 0 | 89.45 |
| no_heating | 1 | 241 | 5 | 3 | 0 | 2 | 0 | 2 | 92.19 |
| no_chemo | 1 | 229 | 0 | 0 | 0 | 0 | 0 | 0 | 89.45 |
| no_omnivory | 1 | 242 | 4 | 4 | 0 | 0 | 0 | 0 | 92.97 |
| no_switching | 1 | 242 | 6 | 4 | 0 | 2 | 0 | 3 | 92.19 |
| fixed_no_vents | 1 | 256 | 67 | 64 | 0 | 3 | 0 | 12 | 73.83 |
| fixed_no_heating | 1 | 256 | 70 | 67 | 0 | 3 | 0 | 14 | 72.66 |
| fixed_no_chemo | 1 | 256 | 67 | 64 | 0 | 3 | 0 | 12 | 73.83 |
| fixed_no_omnivory | 1 | 256 | 68 | 68 | 0 | 0 | 0 | 0 | 73.44 |
| fixed_no_switching | 1 | 256 | 71 | 68 | 0 | 3 | 0 | 15 | 72.27 |
| full | 2 | 241.75 | 6 | 4 | 0 | 2 | 0 | 3 | 92.09 |
| no_feedback | 2 | 256 | 71 | 68 | 0 | 3 | 0 | 15 | 72.27 |

In the full run, the four basal species drew their entire final food intake
from chemosynthesis (0.90745 g C/yr in total). The [meal trace](meals.csv)
shows prey 146 and 149 feeding predator 252 and prey 191 feeding 255.
These three links persisted from year 0.375 on grid 1. Their 0.0108465 g C/yr
supplied the entire apex ration before a 20% cost. The predators reached
43.43% and 44.99% of capacity. Disabling chemosynthesis lost all six species.
Disabling omnivory retained four basal species alone. S16 lost all species.

With fixed albedo the photosynthetic export returned to 90% of the paired
control by year 13.25 (first crossing 12.25 and lasting from 13.75 on grid 2).
The last block had no basal chemical intake. Three predators fed on
15 direct links, up from zero predators in S16. Original feeding links
remained absent. These are surviving alternative pathways. No claim of
full food-web recovery follows.

[Paired effects](contrasts.csv) · [Recovery](recovery.csv) · [Timing](extinction.csv) ·
[Trajectories](paths.csv) · [Censuses and energy](trials.csv) · [Latitude](latitude.csv)

## Numerical checks

Global loss changed by <0.1 percentage point between resolutions for full
and fixed albedo. Four seeds give limited sampling of uncertainty. The
raw integrated air–sea carbon check reached 1.216e-08 against 10⁻⁸.
Near equilibrium, subtracting nearly equal CO₂ concentrations lost precision.
A separate evaluation from the carbonate chord slope reached 1.926e-10
at the same tolerance. Both [fluxes](physics.csv) are archived. The independent
check leaves the trajectory unchanged. [Cell snapshots](maps.csv) and
[climate endpoints](glacial.csv) retain local diagnostics.
