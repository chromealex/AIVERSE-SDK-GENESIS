# Science S16 · Regional dust and ecological recovery

[Results, maps and data](winter/README.md) · [Heat budgets](winter-physics.md) · [Food webs](winter-web.md) · [Design](../tools/reproduce/winter/protocol.json)

**The imposed +2 K warming ties the coupled model on the new Pliocene data.**
Both clear the registered threshold. The repeated glacial and fossil
comparisons fail. In particular, the ice feedback holds the simulated
ocean in a frozen state even when sunlight returns. The experiment
cannot establish that global glaciation followed the impact.

GPU-TWIN: exempt — optional offline research reference. Runtime SDK
interfaces and the engine stay unchanged.

## Reproduce

Use the engine revision from this SDK, C++20 and Python 3.10 or later.
Both invocations run offline and require a fresh output directory.
The earlier S11 forcing archive and S12 climate fit must be present.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_winter0 genesis_winter1 --parallel 2
ctest --test-dir "$BUILD_ROOT" -R '^winter_(0|1|parity)$' --output-on-failure
python3 -B tools/reproduce/winter/experiment.py \
  "$BUILD_ROOT/genesis_winter0" "$BUILD_ROOT/genesis_winter1" \
  --controls --out "$BUILD_ROOT/winter-controls"
python3 -B tools/reproduce/winter/experiment.py \
  "$BUILD_ROOT/genesis_winter0" "$BUILD_ROOT/genesis_winter1" \
  --out "$BUILD_ROOT/winter-study"
```

The runner checks the archived inputs and requires identical native output
from both SDK modes on the same host. The test rederives the tables,
maps and report from the committed raw results. It allows numeric
differences up to 10⁻⁶ relative or 10⁻⁸ absolute in selected physical
and ecological fields on another build. The protocol checks the scaled
balances at 10⁻⁸. The tests preserve observed scientific misses.

## Spatial forcing

[Senel et al. (2023)](https://doi.org/10.1038/s41561-023-01290-4) report
simulations of dust-induced darkening following the Chicxulub impact.
We test the sensitivity to patchiness with a prescribed rotating pattern.
The direction, amplitude, period and decay constants are scenario inputs.
They have no fit to the inferred trajectory of ejecta.

The [regional forcing](../tools/reproduce/winter/Dust.h) uses the S11
16 × 16 grid of equal-area cells. The unit vector u points to the cell
centre. The unit vector v starts at 21° N, 90° W and turns east at a
constant latitude with a period of 0.125 year. For time t in years,

```
τ(u,t) = 12 exp(−t/1.5) [1 + 0.9 d exp(−t/0.25) (u · v(t))]
direct transmission = exp(−τ)
```

The scalar d is 1, 0 or −1 for full, uniform and antipodal cases.
Symmetry makes the unweighted grid mean depth the same in all three
cases. Direct light is a convex function of depth, so patchiness increases
mean transmission. Radiation and PAR both use the same local factor.
Scattering, aerosol composition and seasonal geometry remain unresolved.

Each simulation block integrates **transmission** with four-point Gauss
quadrature, in segments up to 0.005 year before year 6 and 0.25 thereafter.
After 80 years the opacity is below one unit of roundoff at 1. The code
also halves the segment lengths and compares every cell. The maps show
instantaneous depth at endpoints and block-mean transmission. The year-zero
snapshot predates the pulse.

## Clocks and budgets

The S11 stellar forcing and fixed S12 parameters drive two coupled heat
reservoirs with optional ice feedback, currents and diffusion.
A 100 × 100-year adjustment with no wind loss precedes each K–Pg run.
The S14 chemistry uses a background of 10,000 years at the adjusted
state. The cumulative event ledgers then start at zero. There is no
additional imposed cooling in any impact run.

The [physics notes](winter-physics.md) define radiative, basal and
exchange fluxes. The heat budget covers the air and the 50 m upper
ocean, including latent energy. The 450 m chemical layer receives
relaxed temperatures for physiology. Its heat content is outside this
balance. Horizontal transport acts on enthalpy, with no second ice
drift in S16. The exchange parameterization retains the 0 °C limit of
S14 chemistry. Its saturation estimate uses actual liquid temperature,
including slight extrapolation below −2 °C. Organisms receive the
unclipped liquid temperature.

The initial exchange test reached 1.255 × 10⁻⁸ residual in the
no-current case and 1.199 × 10⁻⁸ without diffusion. Multiplying a tiny
dissolved-gas difference by a transfer coefficient over thousands of years
is sensitive to cancellation. The [registered correction](../tools/reproduce/winter/protocol-exchange.json)
subdivides only chemical intervals longer than 1,250 years, sums all
transfers, and retains the original error threshold. Food supply uses
the current block's [S15 ice optics](cryosphere.md) throughout.

Twenty percent of available production enters S14 ocean export. The
[consumer pathways](winter-web.md) split the remainder, including a
detrital stock initialized to one year's input. Their O₂ demand is
diagnostic. Neither the biological demand nor its feedback on future
dissolved oxygen is resolved by the column solver. The oxygen budget
therefore covers the physical column alone.

Each design pairs the pulse with a dust-free run and four seeds.
The original 13 variants plus 2 refinements of the main case give 60
pairs. The [legacy exit](../tools/reproduce/winter/protocol-prism.json)
and four interactions with fixed albedo added 20 before complete coupled
runs. After that first analysis, [eight further pairs](../tools/reproduce/winter/protocol-diagnostics.json)
repeat fixed albedo with finer steps. The extra cooling and restart
test also follows the first analysis. The initial 80 pairs were
identical on replay.

* The 317 S13 blocks include 24 steps per year through year 5, followed
  by quarter-year steps to year 20 and a sparse tail to one million
  years. The 2× run splits all blocks and the 4× run quarters only those
  beginning before year 40. Movement uses the same 317 dates throughout.
* The `fixed_*` diagnostics keep albedo at 0.30 and alter one additional
  biological mechanism. Compare them to `no_feedback`. Other `no_*`
  cases individually disable the named mechanism relative to `full`.
* Use the concurrent positive control as denominator for recovery.
  Record first and lasting return after the lowest ratio. The latter
  requires at least ten further years of observations without a dip
  below 90% through the endpoint. Export is proportional to available
  surplus. This food measure excludes predator-specific accessibility.
* The unit of the path census is a species, with local counts tracked
  separately across two habitats. A partly awake population contributes
  once to occupancy. The extinction table reports the last positive
  and first zero observation. A missing first zero denotes persistence.
  Seed 0 in the recovery file denotes shared physical food supply.

## Independent Pliocene test

[Dowsett et al. (2010)](https://pubs.usgs.gov/publication/70044481)
synthesize mid-Piacenzian mean annual SST anomalies relative to modern
baselines. The [USGS methods](https://geology.er.usgs.gov/egpsc/prism/prism_1_23/ancillary/PRISM3_MASST_anomaly_readme.pdf)
describe differences in proxy calibration and partly reconstructed
seasonal values, especially at high latitudes. The source discusses
86 sites. The gridded validation table has 83 occupied 2° bins.
The [input](../tools/reproduce/winter/prism.csv) keeps all of them.
They map to 61 distinct model cells. No anomaly enters the calibration.

To rebuild the sample, download the original [PRISM3 anomaly archive](https://geology.er.usgs.gov/egpsc/prism/prism_1_23/data/PRISM3_MASST_anomaly_nc.zip)
from [USGS](https://geology.er.usgs.gov/egpsc/prism/prism_1_23/prism_data.html).
The parser checks both SHA-256 digests before reading the three fixed
CDF-1 arrays. All 16,117 other entries are the missing value −999.99.

```sh
python3 -B tools/reproduce/winter/prism.py "$PRISM_ZIP" > "$BUILD_ROOT/prism.csv"
cmp tools/reproduce/winter/prism.csv "$BUILD_ROOT/prism.csv"
```

Use one vote per occupied bin with the containing cell in longitude
and sine latitude. The comparison imposes +2 K in the radiative
restoring law at geological age zero. This isolates the spatial and
phase response from the assumed uniform warming. Neither the spatial
sampling nor the prescribed magnitude yields a global reconstruction.
MAE must be ≤2 K and strictly below zero change. Baselines include
constant +2 K, S15 and the earlier clipped reservoir. High latitudes
begin at absolute latitude 60°.

## Repeated screens

* [MARGO](https://doi.org/10.25921/p03w-tf08), covering 23–19 kyr BP.
  Use the [S15 paired columns and weighting](cryosphere.md), 307 paired
  centres in 124 model cells. Apply −6 K externally, score positive
  cooling and repeat the same MAE criterion. S15 itself is recalculated
  at both resolutions. The restart diagnostic imposes zero anomaly after
  cooling while carrying the state forward for another 10,000 years.
* [Witts et al. (2016)](https://doi.org/10.1038/ncomms11738), Seymour
  Island. Reuse the [S14 counted ranges](refugia.md) and polar synthetic
  basal species in rows 0 and 15. Test the fraction of terminal local
  last appearances to ±15 percentage points. This geographically and
  taxonomically approximate comparison cannot validate global extinction.

## Archive keys

`physics.csv` records area means and cumulative transfers. Heat, radiative
terms and basal input use J/m². Exchange and transport use W/m².
`maps.csv` keeps temperatures in °C, equivalent thickness in m, fractional
cover, PAR in photons/(m² s), production and export in g C/(m² yr) and
oxygen in mg/L. `trials.csv` reports whole-web masses and cumulative
carbon flows in grams across the 256 unit patches. Oxygen uses g O₂.
`paths.csv` carries per-seed histories. `glacial.csv` covers the modern,
−6 K and +2 K equilibria. Restart phases 0, 1, 2 are the direct modern
control, cooling and restoration from the cooled state.
