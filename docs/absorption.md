# S6 · Absorption through gas and water

[Results](absorption/README.md) · [Atmosphere](absorption-atmosphere.md) · [Spectrum](absorption-spectrum.md) · [Water](absorption-water.md)

At the near orbit the incident power is close to the solar control, but
UV and visible light behave very differently. In the 300 DU ozone-only
experiment, mean UVB just above the water falls from 11.57 to 0.920 W/m².
UVA falls only from 18.44 to 17.20 W/m². At 1 m depth the modeled
100–400 nm flux is 17.034–17.044 W/m² compared with 63.914 W/m²
without gas. The 400–700 nm photon count there is 4.973×10¹⁹/(m² s).

A large amount of UV remains at depth in this **pure water** experiment.
[Mason et al. (2016)](https://pubmed.ncbi.nlm.nih.gov/27607297/) measured
a low absorption coefficient near 344 nm. Natural waters can contain
strongly absorbing material and scatter light. The result cannot be
applied directly to lakes or oceans.

**At Miller, 99.17% of the power falls outside the transfer model.**
Even a small value of the transmitted UV in one band cannot tell us what
happens to this remainder.

## What is illuminated?

Each experiment covers a uniform sphere. The reference solar spectrum is a
5772 K black body with incident power 1361 W/m², using [IAU 2015 nominal
values](https://www.iau.org/static/resolutions/IAU2015_English.pdf#page=7).
It has no spectral lines or chromosphere. It serves as an energy and geometry
control. It cannot predict terrestrial UV.

The other skies use the [S5 calculation](kerr.md), with 1−a* = 1.3×10⁻¹⁴.
The dimensionless Boyer–Lindquist radii are 1.00057 (near) and 1.0000379
(Miller). We use the surface means and the frame of the orbiting planet
for every wavelength, photon rate and energy flux. Miller retains the
roughly 28% incident-flux discrepancy in S5. Varying the hole mass at
fixed spin and dimensionless radius would leave these spectra unchanged.

## Prescribed columns

The [sampling plan](../tools/reproduce/absorption/protocol.json) was frozen in
`cef5f3df6bddd172e9bc3e07d3a35cce5577b5be` before the transport calculation.
It includes no gas, 30 and 300 Dobson units of ozone alone, 4.5×10²⁸
O₂ molecules/m² alone and that oxygen column together with 300 DU.
One DU corresponds to 2.687×10²⁰ molecules/m². The [NASA Ozone Watch
reference](https://ozonewatch.gsfc.nasa.gov/facts/dobson_NH.html) gives
roughly 300 DU as an Earth average. These are imposed absorber amounts.
Ozone-only and oxygen-only runs isolate their effects. We do not calculate
oxygen production, ozone photochemistry or whether the gas or liquid water
could persist under the specified irradiation.

Let μ denote the positive cosine of incidence. A uniform, plane-parallel
column of vertical optical thickness τ transmits exp(−τ/μ) along a direct
ray. The fraction of a sphere's projected disk with incidence between μ
and μ+dμ is 2μ dμ. Every incident direction sees the same distribution of
surface normals on this sphere. We can therefore integrate the incoming
sky first and then average the **product** of gas transmission, Fresnel
entry and water transmission with weight 2μ dμ. The same angle is used
throughout each ray, with refraction below the interface. For a transparent
column the weight integrates to one. For τ = 1 the integrated direct
transmission is 2E₃(1) ≈ 0.2193839344, a [generalized exponential
integral](https://dlmf.nist.gov/8.19) used as a numerical check.

This is a global average, with small projected weight near grazing incidence.
We ignore spherical path corrections near the limb. There are no clouds,
aerosols, molecular scattering, diffuse sky, multiple reflections, rough
waves, suspended particles or internal sources. The reflected part leaves
the direct path at the interface. Depth 0 means just below it. Water
absorption at positive depths is cumulative. Interception by a gas does
not imply that all of the absorbed energy heats the local gas.

## Reading the numbers

The [scan](absorption/scan.csv) uses W/m² in each band and also photons/(m² s)
in 400–700 nm. The first six outgoing terms conserve the incident budget.

```text
incoming = gas + unresolved_air + reflected + water + unresolved_water + passed
surface = reflected + water + unresolved_water + passed
surface_upper = surface + unresolved_air
```

The two outer ranges below 100 nm and above 700 nm have no transfer model.
All their power remains in unresolved_air. The corresponding bounds are
trivial, from zero to the full input. Within 100–700 nm, gas absorption
uses only available coefficients. If a positive column lacks a coefficient,
gas is a lower bound and the remaining beam goes to unresolved_air. In
particular, the visible portion of a mixed column cannot be fully resolved.
A zero in the resolved field does not imply darkness.

Surface means the resolved flux just above water. Passed means its resolved
part at the specified depth. The upper limits assume missing absorbers add
no attenuation. To compute passed_upper, we carry that limiting beam through
the angle-dependent interface and the available water model. These bounds
capture missing wavelength coverage only. They are conditional on the
chosen optical constants, column geometry and direct-ray approximation.
They do not quantify uncertainty in cross sections or establish a
biological dose, safe depth or photosynthetic yield.

## Reproduce

Use the engine revision from the SDK instructions and an external Release
directory. The report command expects a fresh destination.

```sh
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_absorption0 genesis_absorption1 genesis_kerr0 genesis_kerr1 --parallel 2
python3 -B tools/reproduce/absorption/report.py "$BUILD_ROOT/genesis_absorption0" "$BUILD_ROOT/genesis_absorption1" --out "$BUILD_ROOT/absorption-results"
ctest --test-dir "$BUILD_ROOT" -R '^(absorption|kerr)_' --output-on-failure
```

The [CLI](../tools/reproduce/absorption/Absorption.cpp) supports `--verify`
and `--scan`. The latter produces the full 1800-row CSV with four numerical
resolutions for every source, column, depth and band. Integrated energy and
photon bins use the midpoint for optical coefficients. Refining bins does
not create new laboratory measurements. The published tables use 0.25 nm
and 32 Gauss–Legendre directions. The [convergence table](absorption/convergence.csv)
also compares 1 to 0.5 nm, 0.5 to 0.25 nm and 16 to 32 directions. Limits
for the last spectral and angular changes are 1% and 0.1% of the respective
incident band. The [checks](../tests/absorption.py) require energy and PAR
closure to 10⁻⁹ of input, agreement with S5 to 10⁻⁶ and exact parity on one
host. Archive comparisons allow 10⁻⁷ relative or 10⁻¹² absolute differences
for cross-platform arithmetic. The numerical bounds are separate from
the missing-opacity limits above.
