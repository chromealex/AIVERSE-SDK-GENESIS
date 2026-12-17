# Science S14 · Spatial refuges after marine crises

[Results, map and observations](refugia/README.md) · [Ocean model](refugia-ocean.md) · [Food networks](refugia-web.md) · [Protocol](../tools/reproduce/refugia/protocol.json)

**The Antarctic comparison missed by 52 percentage points.** Local biological access to
cooler water, faster vertical exchange and flexible diets can increase the number
of survivors in the model. The inherited temperature floor shields high-latitude
species from direct cooling. No palaeogeographic or predictive inference follows.

GPU-TWIN: exempt — optional offline ecological experiment. All changes are confined
to the research tools, tests, build entries and documentation.

## Replay

Use the engine revision pinned by the SDK, C++20 and Python 3.10 or later.
Each invocation of the Python study takes a new output directory.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_refugia0 genesis_refugia1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^refugia_(0|1|parity)$' --output-on-failure
python3 -B tools/reproduce/refugia/study.py \
  "$BUILD_ROOT/genesis_refugia0" "$BUILD_ROOT/genesis_refugia1" \
  --controls --out "$BUILD_ROOT/refugia-controls"
python3 -B tools/reproduce/refugia/study.py \
  "$BUILD_ROOT/genesis_refugia0" "$BUILD_ROOT/genesis_refugia1" \
  --out "$BUILD_ROOT/refugia-study"
```

The Python driver checks the S11/S12 input hashes via [the S13 reader](../tools/reproduce/crises/report.py).
Both builds must return identical raw records. The native `--verify` operation checks
submodels. `--controls` reads the solar wind pressure in Pa, 256 annual mean fluxes
in W/m², 256 PAR fluxes in photons/(m² s), the transport multiplier and albedo
as whitespace-separated scalars on stdin. `--scan` repeats all controls first
and then introduces the disturbances. The driver supplies this stream and
checks the matched results. No online requests or observed labels enter the native run.

## Matched design

The earlier [S13 study](crises.md) lost every original background community.
Its additional retention fractions diagnosed oxygen depletion in one receiving
layer. Here the [same climate histories](../tools/reproduce/crises/Pulse.h)
drive a different ocean and two local food webs per species. Only the current
block's surface light determines organic export, including in the controls.

- Use the S11 solar map with 192 steps/day, S12 fitted transport and albedo,
  and S13 event ages and gas backgrounds. Toarcian carbon input is 20,500 Pg C
  over 300 kyr, PETM input 12,000 Pg C over 50 kyr. K–Pg begins at dust
  optical depth 12 with a 1.5-year decay time. Each unforced experiment uses
  the same history with the corresponding pulse disabled. No additional
  geological temperature or light modifier applies.
- Start the climate and then the ocean with their respective 10 kyr adjustment
  blocks. Preserve the active sediment pool. Reset cumulative permanent burial
  after spin-up to count only the measured interval. Check carbon and redox
  stocks against signed exchange, organic transfer and remineralization.
- On the equal-area grid, row 0 is southernmost. For row `r` and column `c`
  numbered from zero, corridor cells satisfy `(c - floor(r/2)) mod 4 = 0`.
  The cluster uses columns 6–9 inclusive. Each binary mask covers 64/256 cells.
  The two roles of a corridor are extra exchange between the physical layers
  and biological access to the lower layer for the second network. Disable
  either or both to isolate their effects. Without access, both habitats see
  upper water and share the same total food and founder biomass as before.
  The spatial pattern is hypothetical. Movement occurs between paired
  habitats of each species. Each founder uses a four-cell range inherited
  from S13. There is no horizontal ocean advection in the two-layer module.
- Compare all eleven settings across three events and four matched seeds for
  one million years. Double the 317 intervals for the full model. That gives
  144 control/forced pairs. Before imposing pulses, require at least half the
  species and at least one top consumer per habitat in every reference at 1 Myr.
  Keep all outcomes. Rate the global loss shift against the prespecified
  five percentage point tolerance.
- Additional diagnostics keep migration on the 317 original dates during 634
  demographic steps ([12 pairs](../tools/reproduce/refugia/protocol-movement.json))
  and freeze the two temperature fields passed to the consumers in K–Pg
  ([four pairs](../tools/reproduce/refugia/protocol-temperature.json)).
  The latter affects both thermal selection and oxygen demand. Climate,
  carbonate chemistry, oxygen availability and food supply remain dynamic.
  Both decisions followed inspection of the original results.

## Archive conventions

The three `full` runs at each resolution record all censuses in [trajectory.csv](refugia/trajectory.csv),
alongside the extra fixed-calendar repetitions. [trials.csv](refugia/trials.csv)
records 0, 1, 300,000 and 1,000,000 years in every variant. `n` is the timestep
refinement factor and `forced` distinguishes crisis (1) from reference (0).
`viable` only gates scoring on the final reference. `switch_steps` is a sum
of counts of predator populations redirecting food over all intervals.
It depends on the census schedule. Biomass, migration and total organic
supply in this table use g C over the 256 unit patches. Ocean fluxes in
[ocean.csv](refugia/ocean.csv) are cumulative g/m² after equilibration.
The paired global loss divides the difference of survivor counts by 256.
For the smaller fossil cohorts the denominator is the number surviving in
their matched control. Empty denominators cannot pass.

[Recovery](refugia/recovery.csv) uses the post-minimum path of the crisis
to reference ratio. Record the first crossing of 90%, then the earliest
crossing sustained until the end with ten elapsed years of subsequent
observations. `no_dip` means the threshold was never breached, `missing`
an unavailable reference, `absent` no subsequent crossing, `relapsed` a
later loss and `censored` fewer than ten observed years after the last return.
A return of total biomass can coexist with permanent global species loss.
No continuous observation is implied between successive blocks.

## External evidence and attribution

The [Antarctic reduction protocol](../tools/reproduce/refugia/fossil-protocol.json)
fixes the workbook hash, cutoff and sensitivity checks before the first count.
The external data are new to this SDK series. The K–Pg event and the historical
S13 comparisons have been examined before. No data split here measures
performance across unseen events.

[Witts et al. (2016), Supplementary Data 1](https://doi.org/10.1038/ncomms11738)
are used under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
The [reduced table](../tools/reproduce/refugia/antarctic.csv) retains workbook
row numbers, taxa, composite first and last appearances in metres, benthic
occurrence counts and flags for bins straddling the boundary. The reduction
adds group labels and numeric heights for flagged records. For an independent
reduction, save the [open workbook](https://pmc-oa-opendata.s3.amazonaws.com/PMC4894978.1/ncomms11738-s2.xlsx)
and run the following check. The standard test uses the offline table.

```sh
python3 -B tools/reproduce/refugia/antarctic.py "$WORKBOOK" > "$BUILD_ROOT/antarctic.csv"
cmp tools/reproduce/refugia/antarctic.csv "$BUILD_ROOT/antarctic.csv"
```

Count taxa with first appearance at or below 1,007.5 m and last appearance
at or above 1,000 m elevation in the composite section. Among these, count
last appearances at or below the boundary. The original paper describes
sampling intervals, incomplete preservation and uncertainty in placement.
Local last appearances can precede actual extinctions and include range
shifts. The screen does not reproduce the authors' full extinction analysis.
The model comparison uses synthetic basal and predator guilds as coarse
proxies. Living polar taxa are anchored in rows 0 and 15 and the low-latitude
contrast uses rows 6–9. The 20 initial polar basal species recur across four
seeds. They are distinct from the 25 benthic taxa in the primary observed sample.
