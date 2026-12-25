# Science S6 · Light beneath an ideal water surface

[`Water.h`](../tools/reproduce/absorption/Water.h) computes direct transmission into and through pure, homogeneous liquid water at room temperature. The experiment assumes a flat interface, incident unpolarized light, air index 1 and a semi-infinite water column. It excludes scattering, dissolved and suspended material, organisms, waves, bottom reflection, changes with temperature or pressure and any feedback on water phase. In particular, high UV transparency of laboratory water is a poor proxy for a natural ocean.

GPU-TWIN: exempt — optional offline reference calculation, outside the real-time engine.

## Optical data

Inputs are selected numerical observations and recommended physical constants. Wavelengths are in nm. Absorption coefficients α are in m⁻¹ and describe exponential **intensity** loss. The real index n uses linear interpolation. The coefficient uses linear interpolation of ln α, including across adjacent source joins. This keeps positive coefficients over many orders of magnitude. The public domain of the calculation is restricted to 100–700 nm.

| Quantity and nodes | Source and conversion |
|---|---|
| n, 100–704.69308 nm | [Segelstein (1981)](https://hdl.handle.net/10355/11599), liquid water at 25 °C via [refractiveindex.info](https://raw.githubusercontent.com/polyanskiy/refractiveindex.info-database/master/database/data/main/H2O/nk/Segelstein.yml). Use all nodes through 169.82436 nm then every fourth node starting at 172.18686 nm. The outer node brackets 700 nm. Convert µm to nm. |
| α, 100–169.82436 nm | Same optical constants. Convert imaginary index κ to 4πκ/λ with λ in metres, rounded to seven significant figures. At 100 nm κ ≈ 0.543, so the imaginary part matters at the interface. |
| α, 171–245 nm and 700 nm | [Fewell & von Trojan (2019), Table 1](https://opg.optica.org/ao/abstract.cfm?uri=ao-58-9-2408). Recommended pure-water coefficients at 23 °C, including the steep ultraviolet edge. |
| α, 250–490 nm | [Mason, Cone & Fry (2016), Table 2](https://doi.org/10.1364/AO.55.007163). Divide the tabulated numbers by 1000. Use selected nodes including the 344 nm minimum and 418 and 422 nm bracketing 420 nm. |
| α, 500–690 nm | [Pope & Fry (1997)](https://doi.org/10.1364/AO.36.008710), selected integrating-cavity measurements, with closer spacing around the steep rise near 600 nm. |

The refractiveindex.info compilation is dedicated to the public domain under [CC0 1.0](https://github.com/polyanskiy/refractiveindex.info-database/blob/master/LICENSE). The other sources provide individual physical measurements and recommendations. The SDK includes selected numeric facts in its own grid, with attribution. No paper, figure or full published table is distributed. The CC0 dedication applies only to the optical-constants compilation. The combined grid is an approximation that does not propagate measurement uncertainties or enforce dispersion consistency across experiments. Numerical refinement cannot recover missing spectral features.

## Surface and depth

`absorption::water::evaluate(wavelengthNm, depthM, mu)` takes vertical depth z ≥ 0 in metres and the zenith cosine μ in air, 0 < μ ≤ 1. Unsupported wavelengths return `supported=false` and undefined coefficients (NaN). The caller tracks this power separately. Invalid geometry raises an exception.

Following [Byrnes, sections 2–4](https://arxiv.org/abs/1603.02720), define N = n + iαλ/(4π) and q = √(N² − 1 + μ²) on the decaying branch. The normal component of the wave vector is 2πq/λ. With λ in metres,

```text
r_s = (μ − q)/(μ + q)
r_p = (N² μ − q)/(N² μ + q)
R = (|r_s|² + |r_p|²)/2
T = exp(−4π Im(q) z/λ) = exp(−α z n/Re(q))
```

The second expression for T follows from Re(q) Im(q) = n Im(N). For weak absorption it reduces to the usual exponential loss along the refracted path z/cos θ_water. At normal incidence T = exp(−α z). `reflectance` is R and `transmittance` is T. For a unit flux reaching the water, R reflects, (1−R)(1−T) is absorbed down to depth z, and (1−R)T reaches that depth. At 0 m the surface still reflects.

## Comparison with SDK pigment screening

The coarse [pigment model](../src/Pigment.h) has 50 nm spacing and clamps outside its endpoints. Extending its 350 nm coefficient into the far UV would miss the steep absorption edge. The research calculation keeps the existing pigment model unchanged. Common nodes give these α values in m⁻¹.

| nm | Pigment | S6 |
|---:|---:|---:|
| 350 | 0.012 | 0.00089 |
| 400 | 0.0066 | 0.00222 |
| 450 | 0.0092 | 0.00808 |
| 500 | 0.0257 | 0.0204 |
| 550 | 0.0565 | 0.0565 |
| 600 | 0.2224 | 0.2224 |
| 650 | 0.34 | 0.34 |
| 700 | 0.65 | 0.624 |

At 350 nm the 100 m vertical bulk transmission changes from 0.301 to 0.915, illustrating the sensitivity to the UV data. At 200 nm the S6 calculation gives about 7.17 × 10⁻²⁷. Neither value includes atmospheric loss or reflection.

`verify()` tests boundaries and missing data, depth monotonicity and path composition, normal incidence including UV reflection and the weak-loss refracted angle at 550 nm. The [source](absorption-spectrum.md) and transfer resolution tests are separate from these monochromatic invariants.
