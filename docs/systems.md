# Science S11 · From stellar systems to local light and food webs

[Results and maps](systems/README.md) · [Dynamics and input fields](systems-dynamics.md) · [Marine production and consumer diversity](diversity.md) · [Study protocol](../tools/reproduce/systems/protocol.json)

In the Earth–Moon analogue the annual mean loss to eclipses is only
0.130 W/m². A single cell can lose over 1,300 W/m² during a shadow.
The global average hides this difference. The [surface maps](systems/surface.svg)
compare local daylight, annual exposure and the shadow at peak mean loss.

GPU-TWIN: exempt — optional offline research outside the live simulation.
This study does not change the plugin or the SDK's public API.

## Replay the archive

Use a Release tree with the pinned engine checkout, C++20 and Python 3.
Only the four small experiment targets are needed. Choose a fresh output directory.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_systems0 genesis_systems1 genesis_diversity0 genesis_diversity1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^(systems_[01]|diversity_[01]|systems_parity)$' --output-on-failure
python3 -B tools/reproduce/systems/report.py \
  "$BUILD_ROOT/genesis_systems0" "$BUILD_ROOT/genesis_systems1" \
  "$BUILD_ROOT/genesis_diversity0" "$BUILD_ROOT/genesis_diversity1" \
  --out "$BUILD_ROOT/study11"
```

Append `--system tools/reproduce/systems/example.txt` to the Python command
to replace the presets with [an editable four-body system](../tools/reproduce/systems/example.txt).
This produces CSV tables, including the consumer experiment in `custom.csv`.
The supplied interval mean replaces the annual PAR map. A short interval
therefore probes sensitivity to one lighting pattern. The illustration and
comparison with the previous study are specific to the three presets.

For orbital and radiative output alone use the native program.

```sh
"$BUILD_ROOT/genesis_systems0" --custom < tools/reproduce/systems/example.txt
```

The first line gives the number of steps (1 to 4,000,000), duration of
a step in days (positive, at most one) and output stride (1 to step count).
Use up to 100,000 complete strides and one million sampled stellar rows.
Next give body count, zero-based target index and the exact records in
[the input specification](systems-dynamics.md). Supply at least one
2600–7200 K star and a rotating planet or moon as target. Extra tokens
are rejected. The output contains five labelled CSV sections.
Refine the time step for a fast spin, close passage or short eclipse.
A successful parse gives no assurance that these features are resolved.

## Reading the five tables

* [scan](systems/scan.csv) gives end states and budgets. The paired run
  with static and dissipative tides disabled reports the norms of the
  differences in target position and spin vectors. Energy includes
  cumulative heat. Drifts use the initial absolute scale, or unit scale
  for a zero initial value.
* [series](systems/series.csv) samples the target's position in au and
  spin in rad/day, tidal heat rate divided by surface area, pressure,
  magnetic standoff and area means. Presets save the first and last
  steps, daily samples, center eclipses and elevated flare and wind
  intervals on the finer grid. Custom runs save first, last and stride
  samples. Use the full-step means in scan rather than averaging these
  unevenly spaced rows.
* [stars](systems/stars.csv) records the contributions at the target
  center, normal to each incident beam, after masking. Stellar indices
  are zero-based in input order among the stars. Wind pressure is in nPa.
* [map](systems/map.csv) stores the mean at each resolution. The detailed
  run also saves the first step and, when present, the time of greatest
  area-averaged blocked power. All cells in each snapshot share a time.
  Flux, UV, flare increments and blocked radiation are in W/m². PAR is
  photons m⁻² s⁻¹. Day fraction counts steps seeing any source.
* [ages](systems/ages.csv) scales each star separately. Sum the
  fixed-path F/4 terms only where all stars have a valid row.

## What the cells receive

The [surface calculation](../tools/reproduce/systems/Surface.h) follows
the local incidence approach of [Forgan et al.](https://arxiv.org/abs/1408.5277).
At each step end the target spin sets north and the transported prime
meridian sets zero longitude. Sixteen uniform intervals in sine latitude
from south to north and sixteen in longitude from −180° to +180° have
equal area. Use their midpoints. Recompute the apparent discs at each
surface observer, including parallax of nearby moons. The [S10b optical
model](multiple-light.md) accounts for overlapping foreground silhouettes
once. Multiply each unblocked beam by the nonnegative cosine between its
center and the local normal. The horizon uses the disc center, so it
omits partial sunrise and sunset. Spectra use blackbody integrals for UV
(100–400 nm) and PAR (400–700 nm). There is no atmospheric transfer,
terrain shading, scattering or refraction.

For a distant unocculted point source, integrating this cosine over the
sphere gives F/4. Tests require agreement within 2% at 272 orientations
and 1% in the solar annual mean. They also check night, obliquity at
the poles and quarter-turn rotation. The solar surface mean of 340.460 W/m²
is 0.050% above the quiet center reference of 340.291 W/m². Finite cells,
observer distance and flare light contribute to the difference.
The [S10b average](multiple/README.md) covers ten years with a massless
target. S11 follows a massive Earth analogue for 365.25 days. The two
Kepler-16 averages therefore probe different intervals and dynamics.

## A prescribed flare and a delayed wind pulse

[Stellar weather](../tools/reproduce/systems/Weather.h) uses one
deterministic event per star. Peak day is 20 + 300(j + 0.5)/N for stellar
index j and star count N. An asymmetric pulse represents the rapid rise
and slower decay seen in [Davenport et al.](https://arxiv.org/abs/1411.3723).
We choose exponential time scales of 0.02 and 0.08 day and bolometric
energy 10²⁶ J. The integral over each time bin uses the difference of
the analytic cumulative fractions, normalized by the sum of time scales.
A short custom run may capture only part of a pulse or none of it.
The 9000 K blackbody approximation follows
[Günther et al.](https://doi.org/10.3847/1538-3881/ab5d3a).
Transient emission has the same visibility as the stellar disc.
Timing, energy and uniform brightening are scenario assumptions.

Each star supplies a nominal proton density of 5 cm⁻³ at 1 au,
falling as inverse distance squared, at 400 km/s. Multiply density by
1 + 3 exp(−((time − peak − distance/speed)/0.15 day)²). Sum scalar
ram pressures ρv² and balance against a dipole with a doubled dayside
field following the pressure argument in
[See et al.](https://arxiv.org/abs/1409.1237).
Standoff in target radii is (2 B² / (μ₀ P))^(1/6), using equatorial
fields of 31 and 3.1 µT. The pulse assumes ballistic delay using
instantaneous separation. There is no treatment of wind collisions,
magnetic reconnection, light travel time, ionization or atmospheric
escape. A flare does not establish that a mass ejection hit the planet.

## Longer stellar time scales and ecological transfer

Use the [SDK main-sequence approximation](../src/Exoplanet.h) with
lifetime τ = min(10 M^(−2.5), 10⁴) Gyr for mass M in solar units.
Multiply quiet luminosity and its eclipsed center F/4 by
(1 − 0.625 × 4.57/τ)/(1 − 0.625 × age/τ).
Keep spectral shape and the sampled orbits fixed. Skip ages beyond τ
and stars whose reference age of 4.57 Gyr falls beyond τ.
At 0.1 Gyr the solar ratio is 0.718868 versus 0.718779 from the
[earlier solar experiment](stellar-history.md) using
[Gough (1981)](https://doi.org/10.1007/BF00151270).
These snapshots leave long-term orbital stability and evolution
after the main sequence unresolved.

Only time-mean PAR in the 256 cells feeds the [biological study](diversity.md),
with 50% transmission and half-day illumination. It does not resolve
the timing of eclipses or an organism's response to a UV pulse.
The comparisons retain the failed primary prediction on new ¹⁴C reports.
All five simulated loss fractions lie below their historical counterparts.
Fixing the traits yields a lower descriptive error than evolving them.
See [scores and controls](systems/README.md) for all three worlds.
