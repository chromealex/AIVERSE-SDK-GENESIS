# Science S11 · Marine production and consumer diversity

**The new curve missed its primary target.** The error of report means
increased against both baselines. Trial-level RMSE improved slightly against
S10. The five synthetic extinction contrasts moved closer to the historical
fractions, but every loss is still underestimated. Freezing consumer
adaptation produces a smaller descriptive error than the full simulation.

## Reproduce the response experiment

The [protocol](../tools/reproduce/diversity/protocol.json) freezes the ten
new reports, model grid, primary metric, physiology and controls before any
S11 fitting or scoring. To regenerate the three observation outputs, run

```sh
python3 -B tools/reproduce/diversity/observations.py --out "$BUILD_ROOT/marine"
```

Append `--raw "$RAW_CSV"` to verify the original file against the
[S10 digest](../tools/reproduce/regions/observations-protocol.json), reduce
it independently and check the sample byte for byte. The derived
[marine.csv](../tools/reproduce/diversity/marine.csv) uses the same
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) licence as the
[¹⁴C archive by M. Amirian, E. Devred, S. Clay, Z. Finkel and A. Irwin,
version 1](https://doi.org/10.5281/zenodo.21908199). Source file
[pi-14C-raw-data.csv](https://zenodo.org/records/21908199/files/pi-14C-raw-data.csv?download=1).
Changes include filtering, numeric formatting, profile and site hashes and
1° cell indices. A profile identifies latitude, longitude, date and depth.
A site groups records at the same numeric coordinates.

| Partition | Reports | Trials | Sites | Cells | Median light | Mean light |
|---|---:|---:|---:|---:|---:|---:|
| Original training | 11 | 4,522 | 78 | 78 | 52.89 | 171.12 |
| New test | 10 | 15,105 | 36 | 13 | 21.60 | 98.01 |

Light is experimental irradiance in W m⁻². The loader checks training
profiles and both measured columns against the complete S10 training set.
It rejects any overlap of new reports or cells with **any** S10 split.
The ten test reports came from cells previously excluded because multiple
reports used them. S11 retains all eligible trials from these entirely new
reports, including negative measured rates. Connected components of reports
sharing at least one test cell give only **four spatial groups**. The same
archive, related methods and nearby cruises limit independence further.

### Curve and score

[Bouman et al. (2018)](https://doi.org/10.5194/essd-10-251-2018)
describe the initial slope and light-saturated rate of phytoplankton
photosynthesis. [Amirian et al. (2025)](https://doi.org/10.1038/s43247-025-02686-3)
compare high-light inhibition functions. S11 fits a deliberately simple
alternative to the [S10 response](regions-observations.md). At sampling
depth z in metres and lamp irradiance I, use

    m = 4 c exp(−d max(z − 5, 0))
    P = m tanh(0.24678 a I / m) exp(−b I)

P is mg C per mg chlorophyll a per hour. Depth is a proxy for prior
acclimation. The lamp irradiance is already measured at exposure. The
depth term changes capacity, leaving I unchanged. The inhibition factor
and the 5 m hinge are hypotheses. No fitted curve parameters from the
source archive enter the experiment.

The training objective gives equal weight to each report, summing its
squared mean residual and its mean squared trial residual. The full grid
selects c = 1, a = 0.85, b = 0 m² W⁻¹, d = 0.05 m⁻¹. Both c and d reach
their upper search bounds. The diagnostic `trainingDropOne` refits the
same grid after removing one training report at a time. One report
(`bc85`) averages 5.89, above the maximum permitted rate of 4. Omitting it
moves a to 0.45 and d to 0.025. The fitted slope varies between 0.45 and
1 across deletions. This sensitivity and the shift in light distribution
warrant caution about transfer. All scores retain the full training fit.

| Test predictor | Report MAE | Trial MAE | Trial RMSE |
|---|---:|---:|---:|
| S11 | 0.602 | 0.939 | 1.435 |
| S10 fixed 0.61 | 0.556 | 0.918 | 1.457 |
| S10 training median | 0.547 | 1.226 | 1.855 |
| S11 fixed slope | 0.639 | 0.999 | 1.473 |
| S11 without depth | 0.558 | 0.778 | 1.395 |
| S11 without inhibition | 0.602 | 0.939 | 1.435 |

Trial scores also give equal total weight to each report. S11 beats S10
on six of ten report means, and the median on three. The mean signed
residual (observed minus predicted) is −0.313. The 95% paired bootstrap
interval for the MAE difference S11 minus S10 is [−0.277, 0.161], and
against the median [−0.113, 0.183]. Resampling whole spatial groups 5,000
times with seed 1107 gives exploratory intervals with only four groups.
The better trial score of the depth ablation is a diagnostic only. The
primary model remains frozen. `observations.csv` contains report predictions,
`diagnostics.csv` their residuals and trial losses, and `observations.json`
the fitted parameters, groups and summary scores.

## From photons to competition

[Biosphere.h](../tools/reproduce/diversity/Biosphere.h) accepts an annual
mean 16 × 16 map of local incident PAR in photons m⁻² s⁻¹. For each of the
256 unit-area cells, assume a fixed 50% transmission to the algal layer.
Use [S7](production-plants.md) with half-day illumination, capacity c and
low-light efficiency multiplier a. Applying a to the flux inside the
response implements the slope change. There is no second division by four.
Surface assays need no depth correction and the chosen b is zero.

The network has 256 synthetic consumer species, one home cell per species.
Each uses its home, the cell east and both of these in the next row,
reflecting the final row inward. Longitude wraps. Every species has one
stock spread over all four cells and one unique identifier. Distinct
habitat ranges and two stratified permutations assign thermal breadths
from 2 to 10 K and reference oxygen requirements from 1 to 5 mg L⁻¹.
Each starts with 0.05 g of carbon. The 12-generation acclimation year
branches into identical initial states for a background year and a shock
year. Each generation lasts 365/12 days.

* Fresh food equals the generation's S7 surplus after respiration and
  replacement. Thirty percent enters a detrital stock with a 12-generation
  e-folding time. Initial stock supplies the steady background release.
  Each step checks the balance of fresh supply, transfer and release.
* Each population requests twice its current carbon in recruits, split
  equally across the four patches. The share sought from detritus is
  0.1 + 0.8 times the diet score. Simultaneous proportional allocation
  caps each food guild at 10% of its available supply. A competitor can
  therefore reduce another species' recruitment. Unused food and all
  spent or lost biomass leave this open system. Only the detrital pool
  persists across steps besides consumers. This study does not simulate
  S8's closed nutrient cycle.
* Apply the [S10 geological conditions](regions-geology.md), latitude
  temperature gradient and longitude ventilation factor. The thermal
  multiplier is exp(−0.5 [ΔT / (width × (0.8 + 0.4 h))]²) with tolerance
  h. For hypoxia score q the oxygen requirement becomes the reference
  multiplied by 2^(ΔT/10) (1 − 0.4 q). Recruitment is multiplied locally by
  exp(−max(0, requirement / dissolved oxygen − 1)). The combined cost
  is exp(−0.04 (h + q + diet score)). Trait variation and the oxygen
  supply-to-demand comparison draw on [Deutsch et al. (2020)](https://doi.org/10.1038/s41586-020-2721-y)
  and [Penn et al. (2018)](https://doi.org/10.1126/science.aat1327).
  All numerical physiology and turnover choices here are scenarios.
* The [S9 inheritance model](feedback-traits.md) maintains 64 profiles
  per species, mutation probability 0.001 per character per generation.
  Marginal log recruitment differences at fixed competing demand select
  thermal tolerance, hypoxia tolerance and diet. The other three traits
  have no direct selective effect in this study. Each species' new
  frequencies affect the next generation. Variation within a species
  never counts as extra species. Stocks below 0.001 of their starting
  carbon disappear irrevocably.

## Paired diagnostics

The [review](../tools/reproduce/diversity/review.py) checks all 960 rows
per world for cohort counts, extinction irreversibility, food limits and
trait sums. The reported loss is background survivors minus forced
survivors, divided by 256. S10's earlier global loss was zero in every
case. The comparison uses the [same five historical targets](regions/residuals.csv)
only after simulation.

| Forcing | Historical fraction | Solar loss | Residual | Kepler-16 loss | Multi loss |
|---|---:|---:|---:|---:|---:|
| Ordovician | 0.60 | 0.281 | +0.319 | 0.285 | 0.281 |
| Devonian | 0.57 | 0.121 | +0.449 | 0.121 | 0.121 |
| Permian | 0.82 | 0.363 | +0.457 | 0.363 | 0.363 |
| Triassic | 0.53 | 0.266 | +0.264 | 0.266 | 0.266 |
| K–Pg | 0.47 | 0.137 | +0.333 | 0.145 | 0.137 |

Solar MAE falls from 0.598 to 0.364. Giving every species the same
initial physiology or suppressing direct thermal stress returns MAE
to 0.598. Holding oxygen and metabolic demand at background gives 0.374.
Removing darkness gives 0.368. The detrital reserve and flexible diet
buffer the dark interval. Changing the disappearance threshold by factors
of 0.1 and 10 yields 0.396 and 0.329. Freezing evolution at the initial
profiles improves descriptive MAE to 0.231. This warns that rapid
selection may shelter populations too strongly under the model assumptions.

The historical targets were visible before model design and refer to
marine genera over much longer intervals. Comparisons here use illustrative
consumer species, idealized physiology and a single shock year. The two
other worlds reuse the same Earth stress tests with different light fields.
The results cannot establish causes, actual ancient extinction rates or
the existence of life in those systems.

GPU-TWIN: exempt — optional offline calibration and ecological diagnostics.
