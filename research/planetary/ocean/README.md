# Ocean phase, density and water budgets

Offline diagnostics against GENESIS `3919ed6`, schema 21. No change to the
plugin, ecological rules or shared state. The earlier `codex/genesis-water-validation`
branch screens carbonate samples. Here the observables are freezing onset,
density, and closed water transfers.

## Replay

From the repository root with C++20, Python 3.9+ and both built bridges.

```sh
c++ -std=c++20 -Wall -Wextra -Werror -pedantic -Isrc research/planetary/ocean/check.cpp -o "$BUILD_ROOT/ocean-check"
python3 research/planetary/ocean/replay.py "$BUILD_ROOT/ocean-check" "$BUILD_ROOT/native"
```

Append `--write` to regenerate the five CSVs. The C++ checks run on each
invocation. The script compares the phase summaries across both bridges and
all tables byte for byte with the committed files. No downloads are required.

## Why water disappears

[RegionalClimate.h](../../../src/RegionalClimate.h) applies the same cold
boundary to land and ocean. [Solvents.cpp](../../../src/Solvents.cpp) uses the
first pure-water saturation sample at 273.160 K as a cold cutoff. Ice and
liquid eligibility change across a 1 mK increment. This is a triple-point
cutoff even at atmospheric pressure. At 101325 Pa the TEOS-10 air-free
melting point is 273.152519 K for pure water and **271.231 ± 0.002 K** for
standard seawater. Air saturation lowers these by about 0.002 K
([TEOS-10 §3.33](https://teos-10.org/pubs/gsw/v3_04/pdf/TEOS-10_Manual.pdf#page=63)).
These are thermodynamic references. The initial formation of ice does not
establish ice thickness, a frozen water column, or the absence of liquid brine.

The paired [screen](screen.csv) samples `earthOcean`, seed 42, region 47
(ocean row 14, zero-based), both intervals 1, SP 35, ticks 0–512 inclusive.
All histories first admit liquid there on tick 12 after cooling. We retain
the hot cutoff, original temperatures, forcing, circulation, biology and
composition. We only mark additional cold samples at or above the calculated
271.228179 K surface threshold. The standard pressure assumption differs
from the actual atmospheric 100017–101400 Pa by at most 1308 Pa. A first-order
pressure sensitivity of 0.753 mK/dbar gives a scale below 0.10 mK. The fit
is never evaluated at negative sea pressure.

| Ice feedback ‰ | Local cold exclusion, SDK | Below marine onset on recorded temperatures | Extra eligible samples | Of those below 273.150 K |
|---:|---|---|---:|---:|
| 0 | 102–135 | none | 34 | 33 |
| 500 | 63–306 and 332–362 | 65–283 | 56 | 56 |
| 1000 | 55–495 | 55–478 | 17 | 17 |

At full feedback 273.169 → 270.196 K crosses both boundaries. Even the
500 dbar onset of 270.851773 K is higher than 270.196 K, assuming the same
temperature at depth only as a sensitivity check. No vertical temperature
profile is observed here. The local screen first permits thaw at tick 479
versus tick 496 in the SDK. With feedback off the local minimum is 272.652 K.
At 500‰ the second cold episode never reaches marine onset. The nearest local
sample across the three histories is 36 mK from the fit, outside the 6 mK
sensitivity band (3 mK fit + 2 mK air + 1 mK output resolution, a diagnostic
choice without a confidence interpretation). This says nothing about errors
in the simulated temperatures or the past ocean composition.

`water47` and `screen47` are binary temperature/phase eligibility flags.
`minWetOceanCells` counts ocean cells with nonzero SDK liquid index at the
least wet instant of each interval. The two screen cell columns apply the
same cold substitution over all ocean strips, weighted by the actual map.
They are point estimates. Some other strips approach the threshold within
6 mK. A zero count means zero eligible **surface cells**. Early hot and
later cold exclusions have distinct causes. A permille index or a cell
count supplies neither cubic metres nor a mass budget.

[MarineCarbonate.h](../../../src/MarineCarbonate.h) and
[AirSeaCarbon.h](../../../src/AirSeaCarbon.h) independently stop below
273.150 K. The original interface is inactive at region 47 on all extra
samples. Changing the phase gate alone cannot justify applying warm-water
chemistry below its domain. `liveSamplesPlanet` counts samples with nonzero
original planet-wide population. No biological survival inference follows
from this fixed-trajectory test. An online change would also alter the next
albedo, gas exchange, forcing and habitat history.

## Reference calculations and uncertainties

[Seawater.h](../../../src/planetary/ocean/Seawater.h) exposes scalar
calculations. Input SP is dimensionless PSS-78. Sea pressure p is in dbar
relative to 101325 Pa, 1 dbar = 10000 Pa. Numerical digits in CSVs are for
regression checks. Published aggregate errors apply to an equation as a
whole. Individual parameter covariance is unavailable in this calculation.

* [Freezing](freeze.csv) uses [Fofonoff & Millard, UNESCO 44 §5](https://www.jodc.go.jp/jodcweb/info/ioc_doc/UNESCO_tech/059832eb.pdf#page=33),
  based on [Doherty & Kester measurements](https://elischolar.library.yale.edu/journal_of_marine_research/1290/).
  The coefficients multiplying SP, SP^1.5, SP² are −0.0575,
  0.001710523 and −0.0002154996 °C on IPTS-68. The pressure slope is
  −0.000753 °C/dbar. Estimated error 0.003 °C through 500 dbar.
  Use SP 4–40 at p=0 and restrict positive p to SP 27–35 where pressure
  dependence was studied. No fresh water, hypersaline brine or deeper
  extrapolation. For t68 in °C, T90 = 273.15 K + (1−0.00025)t68,
  [Rusby approximation, TEOS-10 A.1.1](https://www.teos-10.org/pubs/TEOS-10_Manual.pdf#page=81),
  260–400 K. Conversion uncertainty is additional. The alternative
  oceanographic factor 1/1.00024 differs by about 0.02 mK near −1.92 °C.
  The −2.82 mK difference from the air-free TEOS-10 standard is small
  relative to the combined quoted errors. This is a cross-check of
  reference models, without an independent salinity reconstruction.
* Depth uses [UNESCO 44 §4, eqs. 24–25](https://www.jodc.go.jp/jodcweb/info/ioc_doc/UNESCO_tech/059832eb.pdf#page=31),
  standard Earth ocean at SP 35 and 0 °C, 0–12000 dbar. Coefficients of
  p through p⁴ are 9.72659, −2.2512e−5, 2.279e−10, −1.82e−15 in
  J kg⁻¹ dbar⁻ⁿ for power n. Divide by effective gravity in m s⁻²,
  9.780318 times (1 + 0.0052788 sin²φ + 0.0000236 sin⁴φ), plus
  1.092e−6 m s⁻² per dbar. Latitude φ in degrees, −90 to 90.
  Polynomial precision 0.0002 m, gravity approximation below 0.1 m
  at 10000 dbar. Omitted profile correction can be about 2 m on Earth.
* [Density contrast](mixing.csv) reuses the SDK's 1 atm EOS-80 polynomial
  with potential temperature referenced to 1 atm on IPTS-68. Use 0–40 °C
  and SP 0.5–40. [Millero & Poisson](https://www.sciencedirect.com/science/article/pii/0198014981901229)
  report standard error 0.0036 kg m⁻³. For all density polynomial terms
  the coefficient of tⁿ SPᵐ has units kg m⁻³ °C⁻ⁿ. Values and powers
  live in the shared `marine_detail::density`, with output units of
  10⁻⁸ kg/L. [Lab comparison](lab.csv) uses the 19 Millero observations
  at S=35 in [UNESCO 38 Table V](https://www.jodc.go.jp/info/ioc_doc/UNESCO_tech/047363eb.pdf#page=30).
  Relative density is seawater minus pure water at equal temperature,
  in kg m⁻³. All replicates retained. RMSE 0.002348, maximum absolute
  error 0.00518 kg m⁻³. These measurements contributed to EOS-80, so
  this checks consistency with calibration data. The assumed modern
  ionic composition may be wrong for ancient Earth or other planets.

At θ=0 °C and SP=35 above θ=10 °C and SP=35, upper minus lower potential
density is +1.154 kg m⁻³, indicating potential overturn. Freshening the
upper layer to SP=33 reverses it to −0.461 kg m⁻³. Close to neutrality
density error may reverse the sign. [Ocean.h](../../../src/Ocean.h)
currently exchanges temperature and a diagnostic tracer according to
openings, wind, wetness and gradients. It conserves an area-weighted
temperature sum. It lacks water mass, heat capacity, salt advection,
bathymetry and vertical flow. The sign test does not estimate transport
rates or resolve deep thermobaricity.

## Closed water and latent-energy test

[Atmosphere.h](../../../src/Atmosphere.h) balances a single evaporation
index against precipitation and residual vapour. It resets moisture each
tick and has no persistent mass transfer from the ocean. The separate
[batch](../../../src/planetary/ocean/WaterBudget.h) tests eight stores
and [twelve prescribed transfers](water.csv), using the
[USGS water cycle](https://www.usgs.gov/water-science-school/text-description-usgs-water-cycle-diagram)
as process guidance. The 1000 kg solution, individual transfers, perfect
salt exclusion and immediate routing are synthetic test inputs. No rates,
calibration or uncertainties for those choices are inferred.

* All H₂O transfers are in mg. The 10¹² mg cap is an integer overflow
  guard for a test parcel. Salt remains at 35.16504 kg. SP follows
  solution mass fraction times 35000/35.16504 by the
  [TEOS-10 reference composition convention](https://www.teos-10.org/pubs/gsw/html/gsw_SS0.html).
  This conversion is exact for assumed reference composition only.
  Evaporation and sea ice increase SP to 36.4583, then discharge,
  runoff and melting restore SP 35.
* [TEOS-10 §§3.34 and 3.39](https://www.teos-10.org/pubs/old_TEOS-10_manuals/TEOS-10_Manual_14th_September_2010.pdf#page=65)
  supply latent enthalpy reference values in J/kg. Pure-water evaporation
  at the triple point uses 2500915, pure ice melting at surface pressure
  333426.5 and standard ocean melting 329928.5. We round to whole J/kg
  (≤0.5 J/kg rounding). No independent uncertainty assigned. These fixed
  values at different reference states are a diagnostic approximation,
  with unknown errors away from the reference states. No salinity or
  temperature dependence of latent heat is inferred.
* Each step checks H₂O and salt mass and the change in latent energy
  against external heat in µJ. Snowfall freezes cloud liquid, glacier
  accumulation moves solid mass. The completed loop has zero residual
  for both masses and net latent heat. This identity does not close
  sensible heat, mixing enthalpy, radiative work or gravitational energy.

## Integration request

Keep the existing ECS owner. Introduce a versioned opt-in phase/enthalpy
state only after agreement on physical ocean mass and substep duration.
Couple mass transfers to atmospheric energy, salinity to both solvent and
gas chemistry, and partial ice to albedo. Update the primary regional
measurement, pulse sampling and all local consumers together. Keep separate
flags for solvent eligibility, chemistry validity and ice fraction. Test
vertical exchange with conserved salt and enthalpy against measured
profiles, then rerun the paired trajectories with feedback and resolution
controls. Do not equate loss of a surface habitat with planetary water loss.

GPU-TWIN: exempt — bounded single-parcel diagnostics and offline analysis
of existing JSON. No engine solver, interactive control or GPU path changed.
