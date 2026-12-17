# Science S13 · Volcanism, impact winter and marine recovery

[Results and controls](crises/README.md) · [Ocean chemistry](crises-ocean.md) · [Trophic network](crises-cascades.md) · [Registered tests](../tools/reproduce/crises/protocol.json)

**The original oxygen balance failed as a viable background.** All 160
paired background populations eventually vanished. Every conclusion about
relative survival below comes from explicitly separated sensitivity tests.
The two previously unused events do not establish predictive validity.

GPU-TWIN: exempt — optional offline reference experiment. No engine or
public plugin API changes.

## Reproduce the results

Use the pinned engine checkout, C++20, Python 3.10+ and a new output
directory. The standard run is offline.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_crises0 genesis_crises1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^crises_(0|1|parity)$' --output-on-failure
python3 -B tools/reproduce/crises/report.py \
  "$BUILD_ROOT/genesis_crises0" "$BUILD_ROOT/genesis_crises1" \
  --out "$BUILD_ROOT/study13"
```

Append `--sync` to the Python command for the synchronized tables only,
or `--lagged` for the failed original series only. Omit both to regenerate
the full comparison and report. For example, to run just the corrected
organic transfer in both builds, use

```sh
python3 -B tools/reproduce/crises/report.py \
  "$BUILD_ROOT/genesis_crises0" "$BUILD_ROOT/genesis_crises1" \
  --sync --out "$BUILD_ROOT/s13-transfer"
```

The [native program](../tools/reproduce/crises/Crises.cpp) accepts the same
two modes. Standard input contains the time-weighted stellar wind pressure
in Pa, 256 annual mean irradiances in W/m² and 256 PAR photon fluxes in
m⁻² s⁻¹ in [S11 cell order](systems.md), then the transport multiplier and
albedo. The [runner](../tools/reproduce/crises/report.py) checks the source
hashes and reads the [winning training row from S12](geologic/grid.csv)
(0.75, 0.30). `--verify` checks isolated mechanisms without input.

## What is forced

Each experiment begins from the age-interpolated [S10 background](regions-geology.md)
under the S11 solar map. Climate and receiving water each equilibrate for
10,000 years before starting 256 consumers. Ventilation time is five years.
The present-day solar map is a controlled common input, with no reconstructed
ancient continents or ancient solar spectra.

| Case | Age Ma | Total Pg C | Release interval | Initial dust opacity |
|---|---:|---:|---:|---:|
| Early Toarcian | 183 | 20,500 | 300 kyr | 0 |
| PETM | 56 | 12,000 | 50 kyr | 0 |
| K–Pg | 66 | 0 | — | 12 |
| Synthetic overlap | 66 | 8,000 | 100 kyr | 12 |

The Toarcian scale follows the [Karoo degassing scenario](https://doi.org/10.1038/s41467-021-26467-6).
The PETM case uses a round sensitivity scale informed by [Gutjahr et al.](https://doi.org/10.1038/nature23646).
Both simplify uncertain, potentially pulsed magmatic and thermogenic
release to a uniform rate. The overlap case is a controlled experiment.
No attempt is made to reconstruct Deccan chronology. K–Pg already
appeared in S12 and has no independent score here.

[Pulse.h](../tools/reproduce/crises/Pulse.h) keeps 30% of each emitted
increment in a transient air compartment relaxing over 100 kyr.
For source rate q, dC/dt = 0.30 q − C/100000, with time in years.
The rest and the returning carbon enter an external sink. Integrate
analytically with a boundary at shutoff. Add C / 2.12 ppm to the
background concentration. These are imposed budget scales, with no
feedback from the separate ocean chemistry diagnostic.
Use the [logarithmic forcing approximation](https://www.ipcc.ch/site/assets/uploads/2018/07/WGI_AR5.Chap_.8_SM.pdf)
5.35 ln(CO₂ / CO₂₀) W/m², extrapolated for the larger concentrations.
Dividing by the S12 outgoing radiation slope converts the term to its
equivalent thermal offset. No S12 triangular temperature excursion is
added. The imposed atmospheric CO₂ concentration drives carbonate stress
through the water state, without prescribed extinction rates.

The dust scenario is motivated by [Chicxulub silicate dust calculations](https://doi.org/10.1038/s41561-023-01290-4).
Choose optical depth 12 exp(−t/1.5 yr), direct transmission exp(−depth)
for both bolometric radiation and PAR. Two Gauss points per interval
approximate mean forcing and transmission. The pre-existing one-year
darkness switch stays off. This grey treatment lacks spectral transfer,
aerosol formation, feedbacks and measured regional dust loads.

Resolve years 0–5 at 24 steps/year and 5–20 at 4 steps/year. Use 64
logarithmic intervals to 100 kyr, insert the 50 kyr boundary and follow
with 72 intervals of 12,500 years. Each full pair also runs at twice
that resolution. Compare with an unforced background of identical age
and duration using the same food-web configuration and seed.

## Diagnosing oxygen depletion

The nominal downward flux is 20% of the [S12 free carbon surplus](geologic-generations.md)
after plant maintenance and replacement. The mean is about 54.01 g C/m²/year.
With 32/12 g O₂ per gram C, a 50 m receiver and five-year ventilation,
the implied aerobic deficit is 14.40 mg O₂/L. This exceeds the starting
saturation throughout the grid. A five-year exchange time represents
a poorly ventilated receiving layer below the producers. Direct contact
with the atmosphere or local photosynthetic oxygen would change that
balance.

The original [profiles](crises/lagged-profiles.csv), [histories](crises/lagged-paths.csv)
and [pairs](crises/lagged-pairs.csv) retain an additional timing defect.
The receiver uses the previous export rate multiplied by the current
step length, while the food budget uses the current step. This changes
the integrated transfer during darkness. It cannot explain the initial
collapse under constant irradiance.

The [additional protocol](../tools/reproduce/crises/diagnostic-protocol.json)
synchronizes both uses of PAR. It sends 0%, 10%, 25%, 50% or 100% of
export to the receiver and tracks the balance as deeper export. The
full exported mass always leaves the food budget. For scale, the
[Martin et al. particle flux curve](https://www.whoi.edu/cms/files/MartinKnauerKarl_CarbonVertex_DSR1987_52929.pdf)
gives 1 − (150/100)⁻⁰·⁸⁵⁸ ≈ 29% attenuation between 100 and 150 m.
That depth interval motivates a broad sensitivity range. It cannot
determine the appropriate retention in the modeled layer.

[Retention rows](crises/retention.csv) are paired censuses per seed.
The transfer columns sum g C over 256 unit-area cells from the start
of the experiment, excluding equilibration. Final and peak secondary
losses differ when subsequent direct losses change their attribution.
At 10% and 25% the [contrasts](crises/contrasts.csv) isolate carbonate,
sulfide, oxygen, prey and source effects. Source ablations in this
second series were added to inspect the surviving backgrounds.
A contrast with `scorable=0` is only an arithmetic difference.

Population recovery requires a return to 90% of the simultaneous
positive reference after the lowest ratio. The CSV gives elapsed years
from onset. Negative entries distinguish no qualifying dip (−1), no
return within the study (−2), a missing reference (−3) and extinction
of a trophic level (−4). Individual bottleneck and marker recovery
use [separate thresholds](crises-cascades.md). A biomass return cannot
recover extinct lineages. This study has no immigration or speciation.

## Why surface and water temperatures differ

The linear S12 heat solver produces extreme cooling below freezing.
Its biology uses water temperatures bounded to 0–40 °C. For comparison,
[Winter.h](../tools/reproduce/crises/Winter.h) follows a separate mean
column over 100 years, using the [mixed-layer enthalpy approach](https://eisenman.ucsd.edu/papers/Eisenman-Wettlaufer-2009.pdf).
Use H = C(Twater − Tf) − ρ L h, with Tf = −1.8 °C, C = 210 MJ m⁻² K⁻¹,
ρ = 917 kg/m³, L = 334 kJ/kg and ice thickness h in meters. Liquid
water remains at Tf under ice. The upper surface balances incoming
and outgoing radiation with vertical conduction of 2.2 W m⁻¹ K⁻¹
through the ice. Positive melt energy reduces thickness. The explicit
midpoint step integrates net flux, with separate checks of energy
closure and temporal resolution. The result retains fixed albedo
and an extrapolated linear radiative law. The extremely cold surface
is not an estimate of actual sea temperature during the impact.

## New evidence and limits

The [global target](https://doi.org/10.1038/s41467-024-53000-2) is
approximately 26% loss of marine genera in the Toarcian. The ±10
percentage-point screen is a study choice. The [PETM synthesis](https://doi.org/10.1146/annurev-earth-040610-133431)
motivates a separate directional comparison, allowing for deep
benthic exceptions. Neither event was tested in the earlier five.
Both expectations were visible at design and excluded from fitting.

The [regional protocol](../tools/reproduce/crises/guild-protocol.json)
uses Andrew Beckerman's [Toarcian Secondary Extinction v0.99](https://doi.org/10.5281/zenodo.11400588),
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The
[derived table](../tools/reproduce/crises/guilds.csv) retains only
positive numeric occurrences in G1–G4, excludes unquantified taxa
and basal production, and groups feeding guilds into predators and
other consumers. To check the published archive without executing its
code, run

```sh
python3 -B tools/reproduce/crises/guilds.py "$TOARCIAN_ZIP" > "$BUILD_ROOT/guilds.csv"
cmp tools/reproduce/crises/guilds.csv "$BUILD_ROOT/guilds.csv"
```

Compare 1 − G2/G1 in each class with paired losses at Toarcian emission
shutoff. Predator loss minus basal loss is negative in the fossil
series and positive wherever the diagnostic has both reference groups.
Differences in sample effort, geography, definition of a guild and
time windows limit the comparison. The model also reverses the broad
Toarcian versus PETM ranking. The two retention settings that happen
to fall within the Toarcian range cannot establish external validity.
