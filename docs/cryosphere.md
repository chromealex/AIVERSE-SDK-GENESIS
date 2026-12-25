# Science S15 · Marine ice, under-ice production and survival

[Archive and maps](cryosphere/README.md) · [Ice physics](cryosphere-ice.md) · [Consumer responses](cryosphere-response.md) · [Original protocol](../tools/reproduce/cryosphere/protocol.json)

**Both the new Last Glacial Maximum comparison and the repeated Antarctic
fossil check failed.** In this K–Pg experiment every synthetic species
disappears. Extinction timing depends on model floors, the response of
resting organisms and the imposed driver. There is no empirical evidence
here for actual global ocean freezing or the loss of all marine consumers.

GPU-TWIN: exempt — optional offline ecological experiment. The SDK runtime,
public API and earlier research workflows are unchanged.

## Reproduce

Use the engine revision from this SDK, C++20 and Python 3.10 or later.
Both Python invocations need fresh output directories. They run offline.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_cryosphere0 genesis_cryosphere1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^cryosphere_(0|1|parity)$' --output-on-failure
python3 -B tools/reproduce/cryosphere/replay.py \
  "$BUILD_ROOT/genesis_cryosphere0" "$BUILD_ROOT/genesis_cryosphere1" \
  --controls --out "$BUILD_ROOT/ice-controls"
python3 -B tools/reproduce/cryosphere/replay.py \
  "$BUILD_ROOT/genesis_cryosphere0" "$BUILD_ROOT/genesis_cryosphere1" \
  --out "$BUILD_ROOT/ice-study"
```

The Python driver checks the hashes of the [S11 solar map](systems/map.csv),
wind history and [S12 fit](geologic/grid.csv) through the S13 input reader.
Each CLI has three modes. `--verify` exercises physics and biology. `--controls`
runs the reference trajectories. `--scan` repeats them before forced runs
and the glacial tests. The last two read the same [stdin format as S14](refugia.md).
The two raw native streams must match exactly. Cross-platform archives also
have numerical regression tests. No palaeodata are available to the native model.

## From ice to food

The driver is the S13 dust-only event at 66 Ma with the S12 temperature
field **before** its liquid-water floor. Initial dust optical depth is 12
and the exponential decay time is 1.5 yr. The paired reference has zero dust.
Use the annual-mean S11 illumination, fitted transport and albedo, and 10 kyr
adjustments of climate, sea ice and ocean before following the 1 Myr experiment.
The temperature field acts as a prescribed external reservoir. It is not
updated in response to ice, albedo changes or heat extracted by the mixed layer.
The inherited S12 heat capacity also affects that reservoir's time dependence.
Interpreting this as a single self-consistent heat budget would double count
thermal inertia.

Each equal-area cell carries salt, sea ice, surface water and ice skin.
See [phase change and conservative drift](cryosphere-ice.md) for the numerical
scheme, salinity bounds and a separate stress case exceeding the domain.
Biological exposures use the subzero water temperature. The second habitat
follows the S14 access mask, with lower temperature relaxing toward the
warmer of the freezing point and 8 K below the upper layer. Physical gas
exchange still uses the S14 coefficients with a minimum temperature of 0 °C
and carbonate parameters at 5–35 °C. Oxygen saturation uses the liquid
temperature with reference salinity 35. The salinity change affects freezing.
The study omits its effect on gas chemistry and any sealing of gas exchange
by the ice. Biological heating costs are debited in the food web and its
diagnostic oxygen ledger. They do not consume additional oxygen in the
two-layer export budget.

[Katlein et al. (2019)](https://doi.org/10.1029/2018JC014833) describe a
common bare white ice approximation and its seasonal limitations.
The [registered optical model](../tools/reproduce/cryosphere/protocol-glacial.json)
uses its transmission as a broadband proxy for 400–700 nm photons.
For concentration `f > 0` and grid-average ice thickness `h` in metres,
the ice path is `H = h/f` and the transmitted fraction `T = 0.35 exp(−1.5 H)`.
For zero ice, the full incident photon stream is available. The photon
ledger counts reflected and absorbed loss together. It does not derive
thermal absorption from the light attenuation.

For incident PAR `I`, explicitly combine the nonlinear crop responses
`(1−f) crop(I) + f crop(T I)`. The crop reuses the S12 response, with
the S11 slope multiplier, food allocation and half-day illumination.
Reserve replacement and respiration are paid within each area fraction.
Twenty percent of the combined positive surplus goes to the S14 ocean
on the same block. Both habitats share the rest. No blanket polar refuge,
snow optics, brine algae, melt ponds or seasonal light cycle are prescribed.

## Pairing and numerical checks

- Initial set of 48 pairs. Use four seeds, 317 intervals, the full scenario
  and nine controls. The switches remove drift, optical loss, thermal
  compensation, resting stages, movement, deep access or extra ventilation.
  `fixed_temperature` holds only direct consumer temperatures at initial
  values. `no_adaptation` disables regulation and rest together. Inherited
  trait evolution remains active. Add two runs per seed with 634 intervals,
  either 317 transfer dates or movement at every step.
- Extra set of 32 pairs [registered after the initial collapse](../tools/reproduce/cryosphere/protocol-diagnostic.json).
  Subdivide each original interval through the first original endpoint
  past 40 years by four and eight, keeping the original transfer dates.
  Separately halve or double one factor at a time. `thin_dust` and
  `thick_dust` use initial optical depths 6 and 24. `short_dust` and
  `long_dust` use decay times 0.75 and 3 years. `clear_ice` and `dim_ice`
  use ice attenuation coefficients 0.75 and 3 m⁻¹. All other settings stay
  fixed. These sensitivities do not enter the registered pass criteria.
- Check every background before the forced series. A 1 Myr reference must
  retain ≥128 species with top consumers in both habitats. Preserve failed
  controls. The global paired loss denominator is 256. The resolution
  tolerance is 0.05 in loss fraction. The [archive](cryosphere/README.md)
  includes interim values, brackets on extinction and the sensitivity of
  movement costs. Recovery requires ≥90% of a positive contemporary control
  after a decline with ≥10 observed years through the end.
- [Original records](../tools/reproduce/cryosphere/initial.csv) contain all
  576 trial checkpoints before the [fuel comparison correction](../tools/reproduce/cryosphere/protocol-reserve.json).
  The correction handles positive roundoff at exact exhaustion, with no change
  in physiology. See [the response tests](cryosphere-response.md) for direct
  checks on either side of the numerical boundary.
- Physics tables use area means. Flux integrals begin after initialization.
  Ice energy and cumulative heat are J/m². Positive latent heat indicates net
  freezing. Salinity is on the practical scale. `moved_m3` sums gross drift
  volume across faces. `maps.csv` records year, zero-based cell ID and the
  forcing, skin, liquid and lower temperatures in °C, equivalent thickness
  in m, fractional cover, incoming and transmitted PAR in photons/(m² s),
  gross and exported production in g C/(m² yr) and upper O₂ in mg/L.
  The trial stocks and cumulative costs are grams of carbon over the 256
  unit patches. Oxygen costs use grams O₂. The living stock includes reserves.
  Activity, dormancy, deaths and returns use separate counters.

## Independent glacial screen

The [MARGO Project](https://doi.org/10.1038/ngeo411) reconstructs marine
temperatures for 23–19 kyr BP. The holdout is Waelbroeck, C. (2010),
[NOAA/WDS MARGO SST Reconstructions](https://doi.org/10.25921/p03w-tf08),
Supplementary Table S9, all paired annual cells, accessed 17 December 2026.
The [offline reduction](../tools/reproduce/cryosphere/margo.csv) keeps grid
centers and both temperatures plus the matched model cell. To reproduce it,
save the [NOAA text table](https://www.ncei.noaa.gov/pub/data/paleo/paleocean/margo/ngs-2008-09-00905-table-s9.txt)
and supply its unmodified bytes to the following command.

```sh
python3 -B tools/reproduce/cryosphere/margo.py "$TABLE" > "$BUILD_ROOT/margo.csv"
cmp tools/reproduce/cryosphere/margo.csv "$BUILD_ROOT/margo.csv"
```

The reader verifies the source hash and 35 × 72 centers. Exclude missing
values (−99.99) from columns 3 and 6. Compute cooling as WOA 1998 annual
10 m temperature minus reconstructed annual SST. Column 9 tabulates a
separate anomaly. Its reversed sign differs from this subtraction by up
to 0.48 K. Keep the registered columns for every test. Use the containing
S11 cell, with longitudes starting at −180° and latitudes uniform in sine.
Latitude weights are cosine of center latitude rounded to 12 decimal
places to remove last-bit differences between math libraries.

Evaluate paired annual forcing at age zero and a specified −6 K offset
in the S12 source. Equilibrate for 10 kyr, then adjust ice for 100 × 100 yr
and 200 × 50 yr with each reservoir held fixed. This is a prescribed
cooling scenario. Modern thermal calibration used a separate S12
climatology. No glacial data enter that calibration. Scores use paired
centers as area samples. The test does not treat them as independent cores.
The baselines are zero cooling, constant 6 K cooling and the former S14
liquid floor applied to the two reservoir fields. Neither the prescribed
offset nor the annual mean ocean-only planet resolves land, currents,
orbital cycles or continental ice sheets of the Last Glacial Maximum.

The Antarctic [Seymour Island comparison](refugia.md) is a repeat.
Its primary tolerance remains 15 percentage points against local benthic
last appearances. Matching a fraction alone would not demonstrate that
the model reproduces geographically and taxonomically resolved extinctions.
