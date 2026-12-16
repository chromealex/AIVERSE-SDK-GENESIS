# Science S6 · Incident spectral energy and photons

[`Spectrum.h`](../tools/reproduce/absorption/Spectrum.h) supplies the spectrum before attenuation in [the S6 experiment](../tools/reproduce/absorption/protocol.json). Every band contains the energy flux in W/m² and photon flux in photons/(m² s), **integrated over the band and averaged over the entire sphere**. Divide by the bin width for a mean spectral density on a finite interval. The local wavelength is in vacuum nanometres.

GPU-TWIN: exempt — optional offline reference calculation, outside the real-time engine.

## Source and normalization

* `absorption::spectrum::evaluate(1 - a*, r, stepNm)` uses the [S5 microwave sky](kerr-radiation.md), including its shadow, 2.726 K bath and 1024-interval angular quadrature. The caller chooses a stable prograde circular orbit with dimensionless radius r in GM/c². Each visible beam has its own temperature g T₀ and contribution dF = σ T₀⁴ g⁴ dΩ/(4π). The code integrates the shifted beams individually before summing. Replacing the sky with a single blackbody at the equilibrium temperature would lose the high-frequency tail.
* `absorption::spectrum::solar(stepNm)` is a comparison blackbody using the [IAU 2015 nominal solar effective temperature and irradiance](https://www.iau.org/static/resolutions/IAU2015_English.pdf#page=7). At 5772 K the normalization is 1361 W/m² on a perpendicular disk, hence 340.25 W/m² averaged over the sphere. The idealized spectrum omits spectral lines and solar activity.

Both sources use bins from 0 to 700 nm at steps of 1 (default), 0.5 or 0.25 nm plus one long-wavelength bin to infinity. This accounts for both tails even though transfer is unresolved below 100 nm and above 700 nm. A bolometric flux dominated by the short tail can coexist with a much smaller 100–400 nm flux. The resolved UV bands alone cannot measure ionizing exposure.

## Integration and checks

For x(λ) = hc/(λ kT), let Jₙ(x) be the integral of tⁿ/(exp(t)−1) from x to infinity and ΔJₙ = Jₙ(x(high wavelength)) − Jₙ(x(low wavelength)). Each beam contributes

```text
energy flux = dF × ΔJ₃ / (π⁴/15)
photon flux = dF × ΔJ₂ / ((π⁴/15) kT)
```

The [S5 Planck functions and angular integral](../tools/reproduce/kerr/Radiation.h) are shared. Fully visible, cold angular intervals use analytic integrals of g² dg for energy and g dg for photons. These intervals contribute only to the last bin after the code checks x(700 nm) > 745 even in the hottest direction of each interval. For the other intervals, adjacent bins share their cumulative integrals at the common edge. Midpoint evaluation belongs only to the subsequent attenuation coefficients.

`verify()` checks contiguity, positivity, photon energies within the edges, total energy and the integrated solar photon count. At both Kerr radii it separately sums radiation below 100 nm, energy in 100–400 nm and photons in 400–700 nm against S5. Those checks detect a duplicated geometric factor, lost tails or an incorrect conversion between energy and photons. The S6 resolution sweep tests the separate effect of using [water](absorption-water.md) and atmosphere coefficients at bin centres.

The angular average over local incident directions in S6 is valid for a uniform sphere with the same vertical column everywhere. For each ray illuminating the sphere the projected area has normalized weight 2μ dμ. This is a global diagnostic. It does not specify the illumination of any particular site or the response of the atmosphere to heating.
