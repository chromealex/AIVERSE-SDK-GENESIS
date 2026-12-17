# Science S17 · Thaw and food-web recovery

[Results, maps and data](thaw/README.md) · [Climate](thaw-climate.md) · [Consumers](thaw-web.md) · [Protocol](../tools/reproduce/thaw/protocol.json)

**The simulated volcanic source reached the upper CO₂ limit before any
opening in the ice.** In an independent dust experiment a small food chain
survived through chemosynthesis and direct feeding. None of the original
links recovered. The modern deglacial temperature comparison passed its
registered mean-error test. The repeated glacial and fossil screens failed.

GPU-TWIN: exempt — optional offline reference for paleoclimate and
ecological comparisons. No engine or public SDK interface changes.

## Reproduce

Use the engine revision pinned by this SDK, C++20 and Python 3.10 or later.
Both runners use the same local S11 solar forcing and S12 climate fit.
Each output directory must be new.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_thaw0 genesis_thaw1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^thaw_(0|1|parity)$' --output-on-failure
python3 -B tools/reproduce/thaw/deglaciate.py \
  "$BUILD_ROOT/genesis_thaw0" "$BUILD_ROOT/genesis_thaw1" \
  --controls --out "$BUILD_ROOT/thaw-controls"
python3 -B tools/reproduce/thaw/deglaciate.py \
  "$BUILD_ROOT/genesis_thaw0" "$BUILD_ROOT/genesis_thaw1" \
  --out "$BUILD_ROOT/thaw-study"
```

The [runner](../tools/reproduce/thaw/deglaciate.py) requires identical
output from both native modes on the same host. The test rederives every
summary, plot and report from the archived native columns. Selected fields
in separate builds can differ by 10⁻⁶ relative or 10⁻⁸ absolute. Checks
of scaled heat, salt, ice, carbon and mass ledgers use 10⁻⁸.
The [binary](../tools/reproduce/thaw/Thaw.cpp) accepts `--verify`,
`--controls` or `--scan`. The latter two read whitespace-separated
wind pressure (Pa), 256 bolometric irradiances (W/m²), 256 PAR fluxes
(photons/m²/s), transport multiplier and albedo, in S11 order.
The control run writes tables with empty headers for the other experiments.

## Does volcanic outgassing break the ice?

This experiment begins on a synthetic frozen ocean with 25 m of ice and
94% of today's sunlight. Geography and the seasonal geometry of present-day
Earth are held fixed. The [carbon inventory](../tools/reproduce/thaw/Carbon.h)
uses a reference input from [Liu et al. (2010)](https://doi.org/10.1029/2009JD013082).
At 12 g per mol, 5.4 Tmol C/yr gives 0.0648 Pg C/yr. Let A be the
atmospheric excess above 280 ppm in Pg C, f the starting fraction of
ice cover and r the fraction of the source retained.

```
dA/dt = r Q − k A
k = (1 − f) / 100000 yr
CO₂ in ppm = 280 + A / 2.12
```

The 2.12 Pg C per ppm approximation comes from the
[S13 pulse](../tools/reproduce/crises/Pulse.h). The open area scales
a hypothetical weathering sink. It does not resolve exposed land,
ocean carbon partitioning, alkalinity or ocean redox state. Removing
95% or 99% at the source tests large sinks motivated by
[seafloor weathering studies](https://pubs.geoscienceworld.org/gsa/geology/article/54/2/158/721404/Seafloor-weathering-can-explain-the-disparate).
The removal fractions are scenarios. The solver integrates exactly
at fixed f, accounts separately for emitted, retained and removed mass
and shortens the final interval at 10,000 ppm. CH₄ stays at 700 ppb.

Annual-mean radiation and the updated gas abundance drive each 10 or
5 kyr climate interval. The time series records the first crossing of
99% cover and the start of the final interval below half cover. That
interval must last at least 100 kyr to qualify as sustained retreat.
A value of −1 means no crossing. The registered horizon is 60 Myr.
A run reaching the gas ceiling is censored at the last valid time.
A [separate seasonal restart](../tools/reproduce/thaw/protocol-polar.json)
holds the endpoint gases fixed and resolves the next century with
12, 24 or 48 heat updates per year, including a fixed ice-albedo control.
It never extends the geological record.

The two duration targets, 56 and 4 Myr, follow
[Tasistro-Hart et al. (2025)](https://pmc.ncbi.nlm.nih.gov/articles/PMC12067226/).
Their ±25% windows are descriptive. Neither age enters the integrator.
The same initial state is tested against both targets, with no attempt
to reconstruct event-specific geography. The Sturtian interval may
include [multiple advances and retreats](https://pmc.ncbi.nlm.nih.gov/articles/PMC13167782/).
A dated interval cannot establish continuous complete ice cover.

## Deglacial observations

[Morrill et al., NOAA SYNTRACE](https://www.ncei.noaa.gov/access/paleo-search/study/15955),
[dataset DOI](https://doi.org/10.25921/bsgp-3v40), provides proxy sea
surface temperatures. This replay uses the extended 59-file text
collection. The [selection rule](../tools/reproduce/thaw/protocol-data.json)
was recorded before reduction. All eligible records and all exclusions
are retained in [syntrace.csv](../tools/reproduce/thaw/syntrace.csv).
To reproduce this derived file independently, obtain the
[original archive](https://www.ncei.noaa.gov/pub/data/paleo/syntrace/t21data/SYNTRACE-sst.zip)
and set `SYNTRACE_ZIP` to it. The reducer checks its SHA-256 first.

```sh
python3 -B tools/reproduce/thaw/syntrace.py "$SYNTRACE_ZIP" > "$BUILD_ROOT/syntrace.csv"
cmp "$BUILD_ROOT/syntrace.csv" tools/reproduce/thaw/syntrace.csv
```

We use the first explicit calendar-age field and first SST estimate per
file. Each 2 kyr bin averages temperatures of the available samples.
The youngest bin is the within-record reference. The score averages
absolute errors over observed older bins per record and then over
records, so densely sampled cores do not dominate. Bias uses predicted
minus observed cooling. Core MD97-2120 contributes two records from
distinct proxies. Nearby cores share model cells and the archive can overlap
earlier MARGO material. Independent scoring here means the targets were
withheld from construction of the thermal parameters.

After 10 kyr adjustment at 190 ppm CO₂ and 380 ppb CH₄, both gases rise
linearly between 18 and 11 ka BP to 280 ppm and 700 ppb. We also hold
either or both gases at their initial amounts. The 100- and 50-year
simulations average each cell's water temperature over every 2 kyr
interval. The scenario omits ice sheets, paleogeography, orbital changes,
explicit proxy seasonality and uncertainty in calendar ages. Its gas
history is prescribed independently of the volatile inventory experiment.

For the repeated PRISM3 and MARGO comparisons, a +2 or −6 K adjustment
to the thermal reference acts instead of a gas change. Each model
has a 10 kyr adjustment. The seasonal output retains latitude means
in year ten after that adjustment. The S16 reference uses the original
heat solver. [S16 methods](winter.md) specify data sources and weighting.
Both score tables give separate high-latitude results at |latitude| ≥60°.
The Seymour Island proxy keeps the [S14 selection](refugia.md) and
the actual surviving polar controls in each model.

## Impact ecology

The regional dust and 317 migration dates come from [S16](winter.md).
Both members of a pair use 560 ppm CO₂, 700 ppb methane and the modern
thermal reference. S10 provides the oxygen boundary at 66 Ma. Turning
off greenhouse anomalies holds the S14 gas boundary fixed. There is no
additional volcanic pulse. Daily solar geometry is averaged over a year
for blocks of at least one year. Short steps retain the current phase.
This is a distinct recovery experiment from the frozen volcanic run.

The [light calculation](cryosphere.md) sends 20% of usable photosynthetic
production to the two-layer sea. The gas exchange formula retains its
lower temperature bound, whereas consumers use physical water temperatures
including subzero water. The 64 ventilation cells host hypothetical
sources of 0.1 W/m². The [diet ledger](thaw-web.md) records geothermal
heat, chemical energy, uptake, switching costs and oxygen requirements.
The oxygen demand of these local processes is diagnostic and does not
deplete the regional oxygen field. The model supplies reduced chemicals
and organic carbon externally. It cannot verify refuge lifetimes.

Using `gas_c` directly to check the million-year change in dissolved
plus sediment carbon exceeded 10⁻⁸ on the scale of cumulative exported
organic carbon, with a floor of 1 g C/m². The [registered follow-up](../tools/reproduce/thaw/protocol-exchange.json)
computes `stable_gas_c` independently of the endpoint stock difference.
For each ≤1250-year exchange block, it uses initial upper and lower
inventories, export, sediment change, mixing and the exact chord slope
between the carbonate roots at equilibrium and final pH. Solving for
the CO₂ flux avoids multiplying cancellation error by a large exchange
volume. The two columns coexist and no ecological inputs change.

The [archive](thaw/README.md) distinguishes live populations, links
with actual feeding, sustained reappearances, and newly used direct links.
Recovery uses the first and lasting return to 90% of a paired control.
A missing control never counts as recovery. The timing for actual feeding
starts at the first positive-duration interval.
