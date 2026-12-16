# S5 · What reaches a planet near a rotating black hole?

[Computed results](kerr/README.md) · [Clocks and tides](kerr-orbit.md) · [Radiation](kerr-radiation.md) · [Protocol](../tools/reproduce/kerr/protocol.json)

On the Miller orbit, a local hour spans **6.951 Julian years at infinity**.
At 10⁸ solar masses a planet with Earth's radius and mass experiences
stretching greater than its surface gravity. Raising the mass to 10⁹ solar
masses lowers this stretching by a factor of 100 at the same dimensionless
radius and spin. The temperature stays near **1075 K** for a black body.
The shortwave band below 100 nm carries about **99%** of the incident energy.

A second example illustrates why the shape of the spectrum matters.
At 10⁹ solar masses, spin deficit 1.3×10⁻¹⁴ and r = 1.00057 the incident
power is 1336.55 W/m², close to the paper's Earth reference. The black
body reaches 277.06 K, falling to 253.43 K at albedo 0.3. Of the 334.14 W/m²
surface mean, 99.11 W/m² arrives below 100 nm and 198.18 W/m² at 100–400 nm.
Together those bands account for about 89% of the energy. The 400–700 nm
band supplies 6.14×10¹⁹ photons/(m² s) above the atmosphere. This sample
passes all three screens and spans 246,794 local years per billion years at
infinity under constant conditions. It is an illustration selected after
the scan, separate from the published controls.

## Experiment

The [sampling plan](../tools/reproduce/kerr/protocol.json) was fixed
in commit `a824a480ec9c836f72b9c4ea9014dd2d7ed80846` before the survey.
Four masses, nine spin deficits and 156 radial samples produce 5616 rows.
The orbit of the planet's centre is prograde, circular and equatorial. The
Boyer–Lindquist coordinate r is given in GM/c². Subtracting two r values
cannot tell us the proper distance between the surface and horizon.

At each radius we evaluate the following conditions in sequence.

1. Strict radial stability, r greater than the innermost stable circular orbit (ISCO).
   We retain the exact ISCO as a marginal control and leave unsupported
   results blank below it.
2. Differential acceleration from centre to surface along the most
   stretched axis below surface gravity. We report the separate approximate
   tidal radius of [Bakala et al. (2020), Eq. 26](https://arxiv.org/pdf/2001.10991#page=9)
   for comparison. Neither calculation solves for fluid deformation.
3. Incident flux Φ between 589 and 2611 W/m² inclusive, the rough
   Mars–Venus bracket in [Bakala et al., §4](https://arxiv.org/pdf/2001.10991#page=7).
   For the collected power πR²Φ, the global mean is Φ/4. The temperature
   follows σT⁴ = (1−A)Φ/4 with Bond albedo A of 0 or 0.3. We use unit
   thermal emissivity and full redistribution.

Of 2716 strictly stable samples, 999 also pass the tidal test. Adding
the flux bracket leaves 181, all at the largest sampled mass of 10⁹ M☉.
The grid deliberately samples near the horizon densely. These counts give
no frequency estimate for real planetary systems.

The ideal sky contains a 2.726 K microwave background at infinity and a dark
shadow. Accretion, other stars and evolving background temperature are absent.
The 100–400 nm band and the additional diagnostic below 100 nm report global
means above any atmosphere. Photons in 400–700 nm are counted separately
without weighting for biological response. Absorption, atmospheric escape,
circulation, clouds, surface water and biology remain open. No result here
changes a GENESIS world or population.

## Model comparisons

The [three published controls](https://doi.org/10.3847/1538-4357/ab5dab)
use the listed spin deficits and the **computed ISCO**. Inserting a rounded
published radius can put the orbit on the wrong side of this boundary.
We compare r−1 at 5% and Φ at 10%, leaving discrepancies in the
[comparison table](kerr/comparisons.csv). The 1.63×10⁸ solar mass estimate
uses the approximate tidal radius at r = 1 as a scale comparison.
No observational data constrain the existence of these worlds.

For Miller the same paper gives r = 1.0000379, 1−a* = 1.3×10⁻¹⁴
and Φ ≈ 420 kW/m². The clock rate is within 2% of seven years per hour.
The flux **misses** its 10% allowance with 302.47 kW/m², about 28% lower.
We have no established explanation for this discrepancy. The extra ship
orbit at r = 5 is a comparison clock at the same spin and mass. Dividing
the two clock rates compares proper times at a common coordinate interval.
There is no transfer trajectory, signal propagation estimate or lifetime
calculation. Local years per billion distant years use fixed parameters
throughout, even for orbits that fail the tide screen.

### Additional numerical check after seeing the flux discrepancy

In units G = M = c = 1 let λ and η be the angular momentum and Carter
constant divided by the photon energy and its square, respectively. On the
equatorial plane the local angular element for one polar sign and radial
branch is dΩ = dλ d√η / (g²√R), where g is the frequency ratio and R the
radial potential. This follows by transforming the local transverse
direction cosines, with Jacobian 1/(r√Δ g³), and dividing by the absolute
radial cosine √R/(r√Δ g).

For the leading incoming flux as r approaches 1 and 1−a* scales as (r−1)³,
√R approaches 2−λ and g approaches (dt/dτ)(1−λ/2) for λ away from 2.
The extremal capture boundary follows [Gates, Hadar & Lupsasca, Eq. 17](https://arxiv.org/pdf/2010.07330#page=4).
At photon radius x it has λ = 2−(x−1)² and η = x³(4−x).
Integrating g⁴ dΩ for both polar signs gives this leading estimate.

```text
Φ ≈ (σ Tcmb⁴ / π) (dt/dτ)² ∫₁⁴ (x−1)³ √[x³(4−x)] dx
```

[The independent quadrature](../tests/kerr.py) uses x = 4−u² and the
finite-radius clock ratio. It gives 302.49 kW/m² for Miller. This checks
the leading behaviour of the same model. It cannot settle the literature
discrepancy or provide a new observation.

## Reproduce

From the repository root with the pinned engine in `AIVERSE_ROOT` and an
external Release directory in `BUILD_ROOT`, run the following commands.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_kerr0 genesis_kerr1 --parallel 2
python3 -B tools/reproduce/kerr/report.py "$BUILD_ROOT/genesis_kerr0" "$BUILD_ROOT/genesis_kerr1" --out "$BUILD_ROOT/kerr-results"
ctest --test-dir "$BUILD_ROOT" -R '^kerr_' --output-on-failure
```

Choose a new report directory for each run. Each executable supports
`--verify` and `--scan` (CSV to standard output). Both SDK modes use
double precision for this offline calculation. The report requires identical
scans on the same host. Tests also compare the archived fields across hosts
at relative tolerance 10⁻⁷ or absolute tolerance 10⁻¹⁷ for very small values.

[The raw grid](kerr/scan.csv) records the spin deficit, coordinate radius,
sample family, mass in solar units, dimensionless horizon, ISCO and approximate
tidal radius, surface gravity and two flags. Supported rows add the clock
ratio, orbital period at infinity in seconds, stretching in m/s², two clock
conversions, global mean and incident flux, both equilibrium temperatures,
UV, photon count, hottest sky temperature, unshadowed sky fraction and the
sub-100 nm flux. The spectrum uses W/m² for energy and photons/(m² s) for
counts. Zero can represent a negligible Wien tail below machine range.
