# S10 · Regional stress tests and held-out predictions

[Data and comparisons](regions/README.md) · [Modern observations](regions-observations.md) · [Earth history](regions-geology.md) · [Design](../tools/reproduce/regions/protocol.json) · [Additional diagnostics](../tools/reproduce/regions/addendum.json)

The study connects two different lines of evidence. A measured algal
light response supplies one parameter to the [regional experiment](../tools/reproduce/regions/Ocean.h).
A separate geological reconstruction supplies the environment. The
modern observations test production at experimental irradiance. They
provide no direct measurement of the survival of the modeled consumers.

**Neither original consumer lineage disappears globally in any of
the five event simulations.** The forecast of zero excess global losses
misses every historical estimate. During the end-Permian forcing, 62 of
512 local populations disappear and consumer biomass drops by 93% relative
to the matched background. These are local responses in a simplified
one-year experiment.

## Reproduce

With the external engine at the [SDK pin](../AGENTS.md), use a separate
build directory and a fresh destination for the report.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_regions0 genesis_regions1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^regions_([01]|parity)$' --output-on-failure
python3 -B tools/reproduce/regions/report.py \
  "$BUILD_ROOT/genesis_regions0" "$BUILD_ROOT/genesis_regions1" \
  --out "$BUILD_ROOT/region-results"
```

The [driver](../tools/reproduce/regions/report.py) replays the archived
[¹⁴C sample](regions-observations.md) and validates the S8 archive through
the S9 reader, including the S6 irradiance and S7 production checks.
No download is needed. It passes the solar state after one day at eight
steps per day and the training-only scale to both native binaries.
`--history` gives 101 regular ages and five event ages for each of two
atmospheric histories. `--scan` uses four and eight steps per day.
`--refine` repeats all 45 event and intervention pairs at 16 and 32.
The driver checks all 46,080 regional records across builds before
aggregating them. Routine CTest reruns the original grid and audits
the archived fine-scale maps and summaries.

## What connects the patches?

A 16 × 16 grid has 496 undirected edges. Longitude wraps, latitude
stops at the boundary. All patches have equal area, 1 m², and water
volume, 1 m³. Cell index is 16 × row + column, starting from zero.
The regions are synthetic habitats. There is no correspondence between
their coordinates and the measurement locations. The distinction between
local and regional responses to movement follows the experimental
question in [Cadotte (2006)](https://esajournals.onlinelibrary.wiley.com/doi/10.1890/0012-9658%282006%2987%5B1008%3AMIOCRA%5D2.0.CO%3B2).
Topology, gradients and rates are modeling choices.

* Row and column centers set illumination, ventilation and a ±2 K
  temperature gradient through the fixed [formulas](../tools/reproduce/regions/addendum.json).
  A warm or cold event changes animal metabolism and oxygen solubility.
  Only the S9 physiological response is clipped to −10 through +15 K
  relative to 15 °C. The archive counts affected cells. The prescribed
  carbon dioxide, oxygen and temperature histories vary by epoch.
  pH is a reported diagnostic with no mortality term.
* Nutrient turnover, two original consumers, detritus feeding, UV damage,
  microbial exchange and the gas ledger use the [S9 assumptions](climate-feedback.md).
  The S7 saturation capacity is multiplied by 0.61, determined from
  eleven training reports. The initial slope and respiration stay
  unchanged. Each patch has a 12-hour light interval and a dark interval.
  Traits stay at the founder frequencies throughout this one-year test.
* Every 30 days each occupied region offers 0.125% of each lineage's stock
  to each neighbor simultaneously. Reject departures that would deplete
  a donor below one equivalent individual per hectare. Reject arrivals
  to an empty patch unless they jointly meet that threshold. Movement
  preserves aggregate biomass and biomass-weighted damage. Both are checked
  on every exchange.
* All regions share air. The S9 carbon and oxygen inventories are scaled
  by the prescribed atmospheric mixing ratios. The mean flux from the
  previous step changes both inventories. Climate responds only to the
  CO₂ anomaly around each geological background. This avoids applying
  background warming a second time. Network C, N, P and O₂ close against
  the two air transfers. Nutrients can move in consumers.

## What the diagnostics can identify

The [group split](../tools/reproduce/regions/observations-protocol.json)
keeps whole reports and 1° cells separate. The 90% interval covered all
nine independent test reports, but its width 3.49 exceeded the training
median baseline's 1.49. The model overpredicted every mean. The 95% group
bootstrap interval for mean observed minus predicted production is
−0.980 to −0.514 mg C per mg chlorophyll a per hour. This interval
describes residual bias across reports. It does not describe uncertainty
in extinction, gas histories or spatial exchange.

The [historical contrasts](../tools/reproduce/regions/geology-protocol.json)
use the same biological starting point at all five ages. Compare
the full event with an unperturbed background at that age. Remove
temperature effects on physiology, the light perturbation or the solubility
change individually. The unconnected and unscaled alternatives each have
their own background. For each of the 512 local stocks count absence at
day 365. A founder disappears globally only if all 256 of its stocks
are absent. Raw global loss can be 0%, 50% or 100%. The continuous
biomass statistic is one minus final live consumer C divided by its
matched background value. A negative value means more biomass under
the event. This can occur under cooling because consumer energy demand
falls and oxygen availability rises.

For each alternative compute the full absolute residual minus the
alternative absolute residual. The [ledger](regions/residuals.csv)
retains improvements, reversals and ties. It marks all jointly best
positive gains. Event summaries count improvements replicated at four
and eight steps. The calibrated light-response model fails to outperform
the median on seven of nine reports. None of the exclusions improves
the global extinction score. Similar occupancy changes can have many
explanations. These contrasts diagnose model sensitivity without
establishing causes in the fossil record. No holdout results are used
to update parameters.

## Numerical limits and archive units

The 45 combinations comprise five events and nine cases. Forty missed
at least one tolerance for four versus eight steps. All passed at 16
versus 32. Limits were unchanged founder identity, absolute local-loss
shift ≤0.02 and largest regional-mean final stock change ≤0.02 g C/m².
The original misses are preserved. The maps include the five event and
five background states at the finest step. Temperature anomalies use K,
oxygen concentrations mg/L, air O₂ percent and CO₂ ppm. Stocks and
integrated production or respiration are g C/m². Movement is total g C
over the network. Budget residuals are g of the named constituent per m².
Massive differences in timescale and taxonomic resolution make fossil
residuals descriptive only.

GPU-TWIN: exempt — optional offline reference calculation outside the
SDK runtime. No game state, public API or prior article export changes.
