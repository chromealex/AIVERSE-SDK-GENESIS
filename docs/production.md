# S7 · From underwater photons to food and oxygen

[Results](production/README.md) · [Plant model](production-plants.md) · [Consumer model](production-animals.md) · [Protocol](../tools/reproduce/production/protocol.json)

**Food sets every positive maintenance ceiling in the sampled grid.** Oxygen
still matters. With photosynthetic capacity reduced to one quarter, a half-day
light schedule and the additional sediment demand, even a patch with food
cannot maintain its oxygen reserve for a year.

At r = 1.00057, 300 DU of ozone alone and 1 m depth, the S6 calculation
supplies a mean 4.973×10¹⁹ photons/(m² s) between 400 and 700 nm. With
constant light and full capacity, a prescribed algal layer produces
1.427 g C/(m² day) after respiration. Of that flow 0.1 replaces lost
biomass, leaving 1.327 g C/(m² day) for grazers. At an assumed resting
mass of 10 g and no background oxygen sink the two limits are 83.3
individuals/m² by food and 179.5 by oxygen. The smaller number is the
one-year ceiling. Delivering the same photons in half the time lowers it
to 45.1 because photosynthesis saturates while respiration continues.

These are deliberately generous maintenance scenarios. Holding metabolism,
interception, losses and water volume fixed leaves out life history,
temperature, competition, food quality and activity. An upper limit on
supportable mass or numbers cannot establish the existence of a population.

## From S6 to one patch

The sampling plan was fixed in `0657a50e3506e1b6b9ae4f7299f3382d6ce5ac0e`.
The [report generator](../tools/reproduce/production/report.py) checks the
SHA-256 of the UTF-8 [S6 archive](absorption/scan.csv) with LF endings and
runs the existing S6 schema, source and energy checks before extracting data.
Each of 75 patches selects one source, one gas column and one depth at
0.25 nm and 32 angular nodes. The two inputs are the resolved and maximum
transmitted PAR photon rates. Both are retained even when equal.

A patch is a hypothetical horizontal square metre of algae coupled to
one cubic metre of oxygen storage. The depth selects the local light input.
A shallow culture and a deep culture are alternatives. The model never sums
them or allocates the same photons to coexisting cultures. The oxygen
inventory belongs to an isolated parcel. There is no inferred exchange
with the atmospheric columns that filtered the light in S6.

Mean PAR is averaged over a sphere in S6. Evaluating a saturating response
at this mean differs from resolving illuminated and dark regions separately.
The 24 and 12 hour schedules test this sensitivity with equal daily light.
A day is 86,400 local seconds in both cases. Neither schedule describes the
actual rotation, orbit, photon arrival sequence or duration as measured by
a distant observer.

## Carbon and oxygen bookkeeping

- [Saturating primary production](https://doi.org/10.4319/lo.1976.21.4.0540)
  is constrained by incident photons and a prescribed capacity. The initial
  stock of 1 g C/m², 25% interception and ten-day replacement time are
  scenarios. The stock replaceable in ten days at the current net rate
  and the food equivalent after replacement are separate diagnostics.
  No stock is added to the daily supply. If the stock cannot replace itself,
  repeating its demand over a year is only a stress calculation.
- The [pooled teleost regression](https://doi.org/10.1046/j.1365-2656.1999.00337.x)
  supplies a resting oxygen demand for two alternative masses. A carbohydrate
  equivalent and 50% assimilation give the ration. The same daily oxidation
  enters the oxygen budget once. Other carbon losses leave the parcel.
- Oxygen starts at 8 g/m³ with a reserve of 5 g/m³. Net plant oxygen is
  signed. The extra sink of 0.37 g O₂/(m² day) represents an older sediment
  reservoir, following [Müller et al., Table 2](https://doi.org/10.1021/es301422r).
  Initial oxygen above the reserve can subsidize at most 365 days in this
  calculation. Daily mean fluxes cannot exclude night-time depletion.
  The animal model accounts separately for vented excess and shortfalls.

The [tables](production/README.md) include all five depths and the limits
for intermittent light, a 75% reduction in photosynthetic capacity, changes
in animal size and background oxygen demand. Each row represents a
conditional budget. In 30 patches visible O₂ opacity is incomplete, so the
resolved lower input is zero and the upper input can be positive. Unknown
light is a limitation of the optical data. It does not show that growth
is impossible. The other optical assumptions remain those of [S6](absorption.md).
In particular, at Miller 99.17% of power lies outside the spectral transfer
range. No damage, heating, atmospheric loss or survival calculation follows
from the PAR comparison.

## Reproduce

Use the SDK engine pin and an external Release build directory. Choose a new
report destination on each run.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_production0 genesis_production1 --parallel 2
python3 -B tools/reproduce/production/report.py "$BUILD_ROOT/genesis_production0" "$BUILD_ROOT/genesis_production1" --out "$BUILD_ROOT/production-results"
ctest --test-dir "$BUILD_ROOT" -R '^production_' --output-on-failure
```

The [native calculation](../tools/reproduce/production/Production.cpp) accepts
`--verify` for component checks. For `--scan` the generator supplies 75
whitespace-separated records on stdin, each containing source, column,
depth in metres and the two photon fluxes in protocol order. The generator
verifies provenance before this step. The native reader checks order,
completeness and bounds. Each output row includes all inputs, carbon
stocks and flows, per-animal maintenance, both population limits, the
joint density and oxygen balance. Units are encoded in the [CSV](production/scan.csv)
header. The two SDK modes must agree on every character of the output on
one host. [Checks](../tests/production.py) also compare annual and daily
budgets, photon transfer, mass scaling and the archive with relative
tolerance 10⁻⁸ and absolute tolerance 10⁻¹¹.
