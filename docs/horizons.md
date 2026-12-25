# Science S18 · Long-term climates and ecological niches

[Results, plots and archive](horizons/README.md) · [Climate and ice](horizons-climate.md) ·
[Moon energy](horizons-moons.md) · [Food webs](horizons-web.md)

This study asks how long a liquid reservoir persists, whether it is open
to sunlight and whether a consumer can replace a lost feeding function.
Each question has a different clock. Planet and satellite columns run for
up to 100 million years at fixed incident light. A separate local experiment
takes their last nominal states as boundary conditions for 1,200 years.
The observations check selected physical outputs only.

## Replay

Use the pinned engine checkout, an external release build and fresh output
directories. Python uses its standard library. The C++20 runners use double
precision in both SDK modes. They share the input ratio of photosynthetic
photons to bolometric flux from the archived [S11](systems.md) solar run.
The Python driver checks its source digest and scales that ratio by 1361/4 W/m².

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_horizons0 genesis_horizons1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^horizons_(0|1|parity)$' --output-on-failure
python3 -B tools/reproduce/horizons/study.py "$BUILD_ROOT/genesis_horizons0" "$BUILD_ROOT/genesis_horizons1" --environments --out "$BUILD_ROOT/habitats-only"
python3 -B tools/reproduce/horizons/study.py "$BUILD_ROOT/genesis_horizons0" "$BUILD_ROOT/genesis_horizons1" --out "$BUILD_ROOT/horizons-study"
```

The first Python call extracts just the five habitats. The second runs
the complete study. Each native executable supports `--verify`, or accepts
one positive finite photon flux below 10²⁵ photons/m²/s on stdin with
`--environments` or `--scan` and writes named CSV sections. The two
executables must agree byte for byte on the same host. The
[archive test](../tests/horizons.py) also checks selected numerical fields
against stored values with relative tolerance 10⁻⁶ and absolute tolerance
10⁻⁸, reproduces derived tables from the archive and exercises malformed input.

GPU-TWIN: exempt — optional offline reference runs and report generation.
No game tick, engine, plugin interface or article calculation uses these solvers.

## Carbon exchange and the ice boundary

The [design](../tools/reproduce/horizons/protocol.json) and
[input conventions](../tools/reproduce/horizons/protocol-inputs.json)
define the grid and targets. [Carbon.h](../tools/reproduce/horizons/Carbon.h)
tracks atmospheric, crustal and mantle C in Pg. Earth starts at 28 Pa
CO₂. The warm and cold starts use respectively 1361 W/m² and 94% of
that value, with 0 and 25 m of ice. Dry Mars starts at 570 Pa with
586 W/m². The pressure conversion in Pg C/Pa is
4πR²/g × (12/M) × 10⁻¹² with fixed molar masses M of 28.97 and 43.34 g/mol.
This approximation for the carbon inventory loses accuracy in CO₂-rich
air. The radiation column separately accounts for the changing dry mixture.

[Liu and Peltier](https://doi.org/10.1029/2009JD013082) motivate the
reference outgassing scale Q = 5.4 Tmol/yr or 0.0648 Pg C/yr.
On Mars take 0.001 times that flux per area. Crust and mantle each
start with Qτ for τ = 100 Myr. For a source multiplier q, weathering
multiplier s, surface temperature T in K and closing pressure p in Pa,
the transfers in Pg C/yr are

```text
mantle → air       q × mantle/τ
air → crust        Qs [0.8 open exp((T−288)/20) (p/28)^0.3
                      + 0.2 liquid (p/28)^0.2]
crust → mantle     crust/τ
```

The continental term assumes that the fraction of ocean exposed to air
represents the exposure of wet continental rock. There is no land map.
The submarine term scales with the liquid mass fraction. Both terms vanish
on dry Mars. [Weathering constraints](https://www.nature.com/articles/ncomms15423)
motivate pressure and temperature feedback. The partition, exponents,
residence times and supply factors are scenario choices. This net sink
includes sequestration. There is no separate dissolved carbonate reservoir,
oxygen feedback or biological weathering. The 288 K normalization enters
weathering only, outside the fixed-pressure temperature comparison.

At each step use opening inventories, temperature and area, solve the
monotone atmospheric budget by bisection in closing pressure, then pass that
pressure to the climate column. At a 1 Pa or 100 kPa limit shorten the last
step to the crossing and end the run. The carbon check divides the absolute
total drift by initial carbon and requires less than 10⁻⁸. The switches
in [Horizons.cpp](../tools/reproduce/horizons/Horizons.cpp) isolate sources,
weathering, recycling, submarine uptake, gas response, ash and fracture.
The ash and deformation drivers are independent of degassing. Planet
trajectories use a nominal 1 g/m²/yr of ash and 0.1/yr deformation.
The annual-mean column does not resolve seasons.

## Sensitivities and diagnostics

For each Earth start combine source and sink factors 0.5, 1, 2 with
ash factors 0.1, 1, 10. For Mars vary only outgassing by 0.1, 1 and 10.
For each moon combine tidal factors 0.1, 1 and 10 with initial frozen
fractions 0.1, 0.5 and 1, plus separate zero-tide controls. The reported
percentiles interpolate at ranks (N−1)q among completed cases. Count
pressure-limited cases separately. These deterministic grids have no
prior probabilities. The ranges omit structural model uncertainty.

Credit a step to liquid duration if any water remains liquid at its end.
The stricter mild-surface count also requires at least 1% open water and
273.15–323.15 K at the surface. Persistent water requires more than 99% of
the horizon with liquid, with full time coverage. A majority opening starts
at the first end-of-step open fraction above 0.5 after the last reversal.
Require at least 100 kyr until the end for sustained thaw. A negative start
marks no current opening. The 50 and 25 kyr runs compare censor status,
duration fractions and time to the pressure boundary. Keep both failed
5% timing checks visible.

Three separately registered follow-ups preserve the primary results.
[Timing refinement](../tools/reproduce/horizons/protocol-refinement.json)
includes 5 Myr initial segments. The [short ash test](../tools/reproduce/horizons/protocol-pulse.json)
uses a 100-year persistence criterion over 1,000 years with unchanged
forcing. The [isolated orbit test](../tools/reproduce/horizons/protocol-isolated.json)
limits tides by eccentricity energy while retaining radioactivity.

## Independent quantities and repeat comparisons

Neither outgoing longwave radiation (OLR) nor observed ice thickness
enters the solver. [All scores](horizons/holdouts.csv) retain failures.
The comparison intervals have different origins and cannot be pooled
into one validation rate.

* **Earth.** Compare a prescribed 39 Pa CO₂ column at 1361 W/m² with
  [Stephens et al.](https://doi.org/10.1038/ngeo1580), 239.7 ± 3.3 W/m²
  outgoing thermal radiation, and a [288 K mean surface reference](https://nssdc.gsfc.nasa.gov/planetary/factsheet/earthfact.html).
* **Mars.** Compare a dry 570 Pa CO₂ column at 586 W/m² with
  [orbital and surface measurements](https://pmc.ncbi.nlm.nih.gov/articles/PMC9173766/),
  111.7 ± 2.4 W/m², and a [214 K mean](https://nssdc.gsfc.nasa.gov/planetary/factsheet/marsfact.html).
  For both planets the ±5 K tolerance is a study choice. The snapshots
  use 100 and 50 yr steps over 10 kyr with no ash or deformation.
  Equilibrium OLR follows largely from prescribed albedo A and absorbed
  sunlight (1−A)S/4. The table includes that estimate and its blackbody
  temperature. Passing the flux screen gives little information about
  the high-pressure spectrum.
* **Europa.** Repeat the [Juno microwave comparison](https://www.nature.com/articles/s41550-025-02718-0)
  with 29 ± 10 km for a regional, homogeneous pure ice interpretation.
  Porosity and salt affect this inversion. See the [resonance discussion](horizons/README.md#where-does-europas-heat-come-from)
  for why the nominal heating could overstate the actual power.
* **Enceladus.** Add a separate [libration-based inversion](https://doi.org/10.1016/j.icarus.2016.05.025)
  of 14–26 km. Repeat the [Cassini polar comparison](https://pmc.ncbi.nlm.nih.gov/articles/PMC12594170/)
  of 25–28 km under one conductivity and shape model. Alternative
  extrapolations differ. The 54 GW upper limit bounds the global heat
  loss weakly. Both satellites compare today's inferences to the nominal
  100 Myr endpoint with prescribed orbital forcing and a half-frozen
  start. That comparison tests consistency of scales across epochs.

## Connecting climate and feeding

[Habitat parameters](horizons/environments.csv) use the main 50 kyr
solution. [S15 ice optics](cryosphere.md) attenuate light under terrestrial
ice. Ash affects the climate and exposed area but has no extra direct
PAR attenuation here, making the light input optimistic for dark ice.
Moon cracks do not imply a sunlit ocean. Wet patches assume 8 mg/L of O₂
on Earth and 0.1 mg/L on the moons. The donor supply scales with internal
heat but is a separate chemical energy assumption. There is no evidence
for local vent power, dissolved oxygen or organisms in these inputs.
[The patch study](horizons-web.md) distinguishes new descendants, occupation
of a feeding role and delivery of food to the apex consumer. Its counts
describe seeded test communities under fixed conditions.
