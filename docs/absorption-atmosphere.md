# Absorption by prescribed O₂ and O₃ columns

[Atmospheric calculation](../tools/reproduce/absorption/Atmosphere.h) · [Experiment protocol](../tools/reproduce/absorption/protocol.json)

This S6 calculation describes a direct beam through a plane-parallel column. It tests how much the result changes when an absorber is prescribed. Whether the planet can form or retain that column is an open question. The estimates exclude scattering, diffuse illumination, clouds, other gases, emission and photochemistry. Existing broad-band SDK climate tables mix several processes. The pigment model also estimates scattering and prescribes approximate bands. This separate experiment reuses the SDK's portable exponential and Dobson conversion, with laboratory cross sections in place of the pigment bands.

## Coverage determines the meaning of the result

`absorption::atmosphere::evaluate(wavelengthNm, oxygenColumnM2, ozoneColumnM2, mu)` takes wavelength in nm, vertical columns in molecules/m² and incidence cosine 0 < μ ≤ 1. Negative columns are rejected. In each covered continuum the Beer–Lambert law gives

```text
τ = (σ₂ N₂ + σ₃ N₃) / μ
T = exp(−τ)
```

Here σ₂ and σ₃ are absorption cross sections in m² per molecule of O₂ and O₃, respectively. One [Dobson unit](https://ozonewatch.gsfc.nasa.gov/facts/dobson_NH.html) corresponds to approximately 2.687×10²⁰ O₃ molecules/m². The [protocol](../tools/reproduce/absorption/protocol.json) uses 0, 30 and 300 DU and vertical O₂ columns of 0 or 4.5×10²⁸ molecules/m². The spherical calculation weights incidence directions by 2μ dμ. The slant path 1/μ becomes a poor geometric approximation at grazing incidence in a finite spherical atmosphere.

* With all positive columns covered, `supported=true` and `transmittance=T` within this absorption model. Empty columns transmit exactly.
* With any active absorber missing, `supported=false`. The available terms alone give an **upper bound** on transmission. The absorbed fraction is at least 1−T, with the remaining T unresolved. If all active cross sections are missing, T = 1 as an upper bound and the entire beam is unresolved.
* For a mixture only 205–240 nm has data for both absorbers. On the other bands the results cannot establish surface throughput. In particular a missing O₂ continuum or band never acts as a measured transparent window.

## Laboratory sources

| Absorber | Source conditions | Model range (nm) | Maximum absolute error in ln σ from compression |
|---|---|---:|---:|
| O₃ | [Brion et al. (1998)](https://doi.org/10.1023/A:1006036924364), including the group's [UV measurements](https://igaco-o3.fmi.fi/ACSO/files/malicet_et_al_1995.pdf), 295 K, 1 nm averages | 195–700 | 0.00455 |
| O₂ Schumann–Runge continuum | [Yoshino et al. (2005)](https://doi.org/10.1016/j.jms.2004.08.020), 295 K, 0.05 nm sampling | 131–175 | 0.00500 |
| O₂ Herzberg continuum | [Yoshino et al. (1988)](https://doi.org/10.1016/0032-0633%2888%2990012-8), 298 K, 1 nm recommendation | 205–240 | 0.00499 |

The measurement files come from the [MPI-Mainz UV/VIS Spectral Atlas](https://www.uv-vis-spectral-atlas-mainz.org/uvvis/). Following its citation request, credit [Keller-Rudek, Moortgat, Sander & Sörensen (2013)](https://doi.org/10.5194/essd-5-365-2013) and the original investigators above. The atlas description article carries CC BY 3.0. The atlas pages consulted give no separate blanket licence for redistribution of every underlying measurement file. This repository includes derived interpolation coefficients and the reduction script. Obtain source tables from the atlas and check the original terms before redistributing them.

Only whole-nm endpoints within the laboratory ranges are used, so each 1, 0.5 or 0.25 nm bin lies fully inside or outside the modelled intervals. The short O₂ table originally spans 130.04–175.24 nm. The O₃ file extends past the 700 nm experiment cutoff. No interpolation crosses the gap between O₂ continua. The calculation uses nominal wavelength labels without air-to-vacuum corrections. Interpolation of 1 nm averages cannot resolve narrow features. The assigned temperatures, spectral averaging and absence of pressure corrections introduce uncertainties beyond the fit errors.

## Reproducing the coefficients

Save the original atlas files with their original filenames and line endings in `$ATLAS_DIR`.

* [O₃ at 295 K](https://www.uv-vis-spectral-atlas-mainz.org/uvvis_data/cross_sections/Ozone/O3_Brion%281998%29_295K_195-830nm%281nm%29.txt)
* [O₂ at 295 K](https://www.uv-vis-spectral-atlas-mainz.org/uvvis_data/cross_sections/Oxygen/O2_Yoshino%282005%29_295K_130.04-175.24nm.txt)
* [O₂ at 298 K](https://www.uv-vis-spectral-atlas-mainz.org/uvvis_data/cross_sections/Oxygen/O2_Yoshino%281988%29_298K_205-240nm%28rec%29.txt)

```sh
python3 -B tools/reproduce/absorption/fit_atmosphere.py "$ATLAS_DIR" > "$BUILD_ROOT/AtmosphereFits.h"
cmp "$BUILD_ROOT/AtmosphereFits.h" tools/reproduce/absorption/AtmosphereFits.h
```

The [generator](../tools/reproduce/absorption/fit_atmosphere.py) checks SHA-256 of each input, multiplies cm² by 10⁻⁴ for m² and interpolates ln σ within each table. It inserts knots at the largest deviations until all tabulated points in range agree within 0.005 in ln σ. This bounds compression error in σ to about 0.51% relative to the piecewise log-linear reference. A small relative change in σ can produce a large relative change in a tiny transmission. Very large optical depths may underflow to a numerical zero even in covered bands.

## Checks

At 253.65 nm the O₃ interpolation yields 1.11718×10⁻²¹ m², 1.39% below the [CCQM reference](https://doi.org/10.1088/1681-7575/ab0bdd) of 1.1329×10⁻²¹ m². This comparison uses broad laboratory averages and a line reference. No renormalisation is applied. For normal incidence through 300 DU alone, T is 0.043145 at 300 nm, 0.44113 at 310 nm and 0.95958 at 600 nm. At 220 nm the same ozone column plus the protocol oxygen column gives T ≈ 1.21×10⁻¹⁵.

`verify()` checks measured cross sections in SI units, coverage flags at each endpoint, slant scaling, independent absorber multiplication, monotonicity with column, transparent vacuum, invalid inputs and the exponential down to numerical underflow. Both numerical modes reproduced the same test spectrum locally.

GPU-TWIN: exempt — offline reference attenuation for a small prescribed sample.
