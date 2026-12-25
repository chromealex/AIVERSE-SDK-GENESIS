# Science S12 · Geological crises on an evolving ocean

[Results, residuals and trajectories](geologic/README.md) · [Study protocol](../tools/reproduce/geologic/protocol.json) · [Climate and erosion](geologic-climate.md) · [Generations and budgets](geologic-generations.md)

**Two separate questions.** Can a simple circulating ocean improve its
temperature estimates on withheld regions? Does the [S11](diversity.md)
observation that a fixed-trait model has smaller error persist as the crisis
length grows? The first comparison uses new Earth data. The second uses
already-known historical targets and a new biological model.

GPU-TWIN: exempt — optional offline reference calculation outside the live
simulation. It makes no changes to the public plugin or earlier experiments.

## Repeat the experiment

Use the pinned engine, C++20, Python 3.10+ and a fresh output directory.
The usual run is offline. It needs only the Python standard library.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_geologic0 genesis_geologic1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^geologic_(0|1|parity)$' --output-on-failure
python3 -B tools/reproduce/geologic/report.py \
  "$BUILD_ROOT/genesis_geologic0" "$BUILD_ROOT/genesis_geologic1" --out "$BUILD_ROOT/study12"
```

[fit.py](../tools/reproduce/geologic/fit.py) reads the [S11 maps](systems/map.csv)
and [wind series](systems/series.csv) by digest. It takes the 192-step/day
mean solar and Kepler-16 maps, and integrates pressure in time by trapezoids
with the first sample held back to day zero. Equal weighting of the archived
samples would overrepresent wind pulses. The two native builds must return
identical tables in both calls. To probe the [C++ runner](../tools/reproduce/geologic/Geologic.cpp)
directly, use whitespace-delimited inputs on standard input.

* `--grid` accepts one solar record. Supply mean pressure in Pa, then 256
  bolometric irradiances in W/m² and 256 PAR photon fluxes in m⁻² s⁻¹
  in S11 cell order. Output covers all 35 parameter pairs.
* `--scan` accepts solar and binary records, followed by transport and
  albedo. It returns labelled wind and history tables. The binary record
  enters the wind sensitivity only. All extinction comparisons use solar
  forcing.
* `--verify` exercises isolated numerical and biological controls.

## Modern sea surface temperature

Data from the [NOAA Physical Sciences Laboratory](https://psl.noaa.gov/),
Boulder, Colorado, USA. The [OI SST V2](https://www.psl.noaa.gov/data/gridded/data.noaa.oisst.v2.html)
one-degree analysis combines observations with interpolation and ice
information. The monthly climatology covers 1991–2020. These gridded
estimates are spatially correlated.

The compact [ocean sample](../tools/reproduce/geologic/ocean.csv) can
be regenerated with Python and netCDF4 (tested with 1.7.2). Place the
[monthly SST](https://downloads.psl.noaa.gov/Datasets/noaa.oisst.v2/sst.ltm.1991-2020.nc)
and [land–sea mask](https://downloads.psl.noaa.gov/Datasets/noaa.oisst.v2/lsmask.nc)
in the same directory. The [reader](../tools/reproduce/geologic/ocean.py)
checks both SHA-256 digests, grid coordinates and mask polarity.

```sh
python3 -B tools/reproduce/geologic/ocean.py "$RAW_NOAA" > "$BUILD_ROOT/ocean-rebuilt.csv"
cmp tools/reproduce/geologic/ocean.csv "$BUILD_ROOT/ocean-rebuilt.csv"
```

Each ocean pixel with twelve valid months receives the unweighted annual
mean. Assign its center to the equal-area grid by sine latitude and
longitude. Weight pixels within a cell by cosine latitude. Omit cells
without valid ocean pixels. The resulting 242 cell means carry equal
weight regardless of their ocean coverage. They comprise 44,219 pixels.
South-to-north rows 1, 4, 7, 10 and 13 (zero-based) form the test group
of 77 cells. Geographic neighbors can still be correlated.

Initialize today's solar case for 10,000 years without erosion.
Fit the **unclipped** mean temperature field on the remaining 165 cells.
Search transport multipliers 0.50–2.00 in steps of 0.25 and albedos
0.26–0.34 in steps of 0.02. Choose the smallest training MAE and break
ties by smaller transport, then smaller albedo. Compare against both
the training median and the original pair (1, 0.30) on the withheld
cells. A regression test replaces every test temperature and checks
that all 35 training scores and their order remain unchanged.

The selected pair (0.75, 0.30) reduced test MAE from 3.387 to 2.538 °C.
Mean bias was −0.422 °C. The map uses an idealized ocean everywhere,
with a preindustrial atmospheric background. Coastal fractions, the
modern warming trend and basin geometry are unresolved. This result
only addresses spatial temperature transfer. The [S11 marine production
failure](systems/README.md) remains in force.

## Forcing and paired comparisons

Retain the [S10 geological backgrounds](regions-geology.md), signed
temperature changes and durations from [Song et al. (2021)](https://doi.org/10.1038/s41467-021-25019-2).
Use a 1,000-year compression and a 1,000,000-year stretch as separate
experiments. At each event hold the geological background at its central
age and equilibrate the physical model for 10,000 years without erosion.
The one-year solar map and mean wind repeat throughout. No continents,
long-term solar evolution or successive extinction histories are reconstructed.

Replace the observed excursion shape by a symmetric triangular pulse
rising to the signed amplitude halfway through the window, then
returning to zero. This uses the published window for the **whole**
pulse, so the imposed rising rate is twice the amplitude divided by
that duration. Each block receives its exact time-mean anomaly. The
first year is always separate. During the forced K–Pg trial that year
gets 1% of the usual light, a severe [soot scenario](https://doi.org/10.1073/pnas.1708980114).
The remaining time is divided into 64 equal blocks. The comparison with
128 blocks changes the temporal approximation, including the stochastic
updates. It does not resolve every season or generation.

Pass water temperature limited to 0–40 °C, the remaining atmospheric
fraction through dissolved oxygen, and local PAR to the [consumer
model](geologic-generations.md). The [history](geologic/series.csv)
reports conditions at year one and four subsequent checkpoints for
each seed, both with and without forcing. Temperatures and oxygen are
spatial means of the block endpoints. The clipped fraction accumulates
area times elapsed time. Stocks and accumulated costs are in g C over
the assemblage. Carbon discarded outside the study does not return to
the water as an additional food supply.

Every pairing shares founders, seed, duration, climate configuration
and physiological costs. The control receives neither the thermal
pulse nor darkness. Four seeds give 580 pairs. There are 145 separate
[contrasts](geologic/summary.csv) across the two resolutions. Loss is
the signed difference in remaining lineages divided by the original 256.
The five known S10 marine genus fractions appear only in the report.
The nominal full model underestimates all five. Suppressing mutation,
drift and selection together yields a smaller error. The 0.5× and 2×
clock trials scarcely change the error, so the comparison does not
identify excessive adaptation speed as the cause.

## Drift revision and limits

The initial bounded draw matched the expected neutral diversity decay
but failed to model fixation in a single large step. We retained its
[145 paired summaries](../tools/reproduce/geologic/first.csv) and added
a [neutral absorption criterion](../tools/reproduce/geologic/drift-addendum.json)
before running the revised sampler. The original implementation is
`f4ce56553426b901b2d57ce319cf312e7ba2fdf2` in the development history.
[All endpoint changes](geologic/drift.csv) compare the final model with
that first run, which used the same forcing and scoring rules. The
largest change was 0.01953, in a short Triassic trial without mutation.

The separate [wind budget](geologic/wind.csv) applies one year of
mean pressure for one million years at fixed efficiency. The magnetic
obstacle calculation changes intercepted power without simulating
particle access, shielding or atmospheric replenishment. No effect on
nominal extinction counts was resolved when the erosion term was
disabled. That finding applies only to these forcing levels and
oxygen thresholds.
