# Science S5 · The microwave sky of a circular Kerr observer

[The radiation model](../tools/reproduce/kerr/Radiation.h) integrates an isotropic 2.726 K cosmic microwave background at infinity over the local sky of an equatorial, prograde circular geodesic. The event horizon is dark. The planet is small compared with the scale of the field and has a uniform blackbody emission temperature. This experiment excludes starlight, accretion, particles, atmospheric absorption, greenhouse effects and internal heat. As [Schnittman, section 3.3](https://arxiv.org/abs/1910.00940) emphasizes, ambient starlight can dominate in a galactic environment. A match in total power alone provides no habitability verdict.

GPU-TWIN: exempt — optional offline reference calculation, outside the real-time engine.

## Observable quantities

`kerr::radiation::evaluate(spinDeficit,r,order)` takes 1 − a*, the Boyer–Lindquist radius in GM/c², and an even Simpson order (default 1024). The [survey protocol](../tools/reproduce/kerr/protocol.json) applies the orbital stability screen separately and includes the marginal ISCO for comparison. At fixed dimensionless radius and spin this particular sky calculation is independent of mass.

A photon beam from infinity is Planckian at T = g T₀ in the planet frame, where g is the local frequency divided by frequency at infinity. Radiance divided by frequency cubed is invariant. The bolometric radiance is σT⁴/π. Following [Bakala, Dočekal & Turoňová, equations 1–9](https://arxiv.org/abs/2001.10991), each beam illuminates a cross section πR², while the emitting area is 4πR². For a general sky the reported surface mean is

```text
F = σ T₀⁴/(4π) ∫visible g⁴ dΩ
T_eq = (F/σ)^(1/4)
Φ = 4 F
```

| Result field | Meaning |
|---|---|
| `fluxWm2` | F in W/m², averaged over the whole sphere before reflection |
| `temperatureK` | Blackbody T_eq in K at zero Bond albedo. A specified grey albedo A multiplies this by (1 − A)^(1/4). |
| `hotK` | Limiting temperature of the hottest visible direction in K |
| `visibleFraction` | Fraction of 4π steradians receiving background photons |
| `uvWm2` | Surface mean in the 100–400 nm band, W/m² |
| `shortWm2` | Surface mean below 100 nm, W/m² |
| `parPhotonsM2S` | Surface mean in 400–700 nm, photons/(m² s) |

Compare **Φ**, the power per projected cross section, with the published incident values. A distant isotropic bath gives F = σT₀⁴. All wavelength bands refer to the local observer before any atmosphere. The UV band omits shorter photons. The <100 nm diagnostic has no weighting by absorption, ionization or tissue response. Photon availability in a nominal photosynthetic band gives no estimate of biological productivity.

## Angular reduction

The construction uses the Kerr radial potential and local boost in [Bakala et al., section 2.1 and Appendix A](https://arxiv.org/pdf/2001.10991). The following reduction avoids binning a hot spot only a few arcseconds across. Write a = a*, Δ = (r−1)² − (1−a²), μ for the **propagation** direction cosine along increasing azimuth in the planet frame, and λ = Lz/E for a photon with positive energy E at infinity. Let ϖ be the azimuthal metric scale and α the lapse. With orbital speed β relative to a zero-angular-momentum observer,

```text
ϖ² = r² + a² + 2a²/r         α = √Δ/ϖ        ωϖ = 2a/(rϖ)
β = (r² − 2a√r + a²) / [√Δ (r^(3/2) + a)]      γ = (1 − β²)^(−1/2)
A = γ(α + ωϖ β)             B = γ(αβ + ωϖ)
1/g = A + B μ               g = uᵗ(1 − Ωλ)
Ω = 1/(r^(3/2) + a)          uᵗ = γ/α
```

Thus g and λ are constant around a ring of fixed μ. For an unstable spherical photon orbit of radius p = 1+d, the radial potential R and its radial derivative vanish at p. Solving this double-root condition gives its axial impact parameter λ and normalized Carter constant q = Q/E²,

```text
δ = 1 − a²
λ = (2 + δ − d² + 2δ/d)/a
q = p³ (3 − d − 4δ/d²)/a²
R(r) = (r² + a² − aλ)² − Δ [q + (λ−a)²]
     = (r−p)² [(r−1)(r+3+2d) + d² + 4δp/d²].
```

The equatorial light rings bound the family at q = 0. Denote the offsets of the prograde and retrograde rings by d₋ and d₊. Along this family g grows monotonically with d. At the shadow boundary the transverse and radial momentum components are proportional to √q and ±√(R/Δ). The radial sign switches as the spherical photon orbit passes the observer. The fraction of a μ-ring receiving photons from infinity is therefore

```text
f = atan2(√(Δq), (p−r) √[R/(r−p)²]) / π.
```

The code uses the factored expression at p = r. The visible arc is smaller than a semicircle for p > r and larger for p < r. All directions between g = 1/(A+B) and the prograde boundary are visible. A second wholly visible interval extends from the retrograde boundary to 1/(A−B) only when the observer lies outside the retrograde light ring. Otherwise the retrograde boundary sets the supremum of g. These rules exclude negative-energy directions inside the ergoregion.

Integrating around each ring gives dΩ/(4π) = f dg/(2B g²). The visible fraction integrates this measure, and F/(σT₀⁴) integrates f g² dg/(2B). The full-ring intervals have analytic integrals. Their temperatures are low enough that even the 700 nm tail is below double precision range for every orbit in the survey. The partial-ring integral uses t = sin²(ψ/2), 0 ≤ ψ ≤ π, to regularize both endpoints. For rapidly rotating holes d is logarithmically spaced in t to resolve the small prograde offset. At small spin the finite coordinate (d−2)/a avoids a singular Schwarzschild limit. Products of root differences replace nearly cancelling polynomials in q. The lapse, speed and time dilation use the supplied spin deficit and differences from r = 1 directly.

## Spectrum

For each weighted beam put x = hc/(λ_wave kB T) with wavelength in metres. The code integrates the moments x³/(exp x − 1) for energy and x²/(exp x − 1) for photons over each band, reversing the limits when converting wavelength to x. Divide the first by π⁴/15 and the second by (π⁴/15) kB T, then multiply by the beam's bolometric contribution. This retains the mixture of temperatures across the sky. Using T_eq as the source spectrum would lose the hot directions.

The moments use a Bernoulli expansion below x = 1 and a convergent exponential sum above it. A zero in a cold optical band can indicate numerical underflow. [NIST CODATA](https://physics.nist.gov/cuu/pdf/wallet_2022.pdf) supplies the SI constants h, c, kB and σ.

## Independent checks and discrepancy

* At r = 6 in Schwarzschild spacetime a static observer has a circular shadow with angular sine √27 √(1−2/r)/r. Integrating the azimuthal boost over the complement of that cone gives 0.87796447 of the sky visible and g_max = 2.12132. The checks include the exact boosted flux and solid angle at r = 6, 10 and 30 and the far-field limit.
* For ε = r−1 → 0 with 1−a = O(ε³), the leading terms are g ≈ 2d²/(√3 ε), B ≈ 2/√3 and f ≈ ε√[(1+d)³(3−d)]/(πd²). Consequently ε² F/(σT₀⁴) tends to 4/(3π) times the integral of d³√[(1+d)³(3−d)] over 0 ≤ d ≤ 3. Substitution 1+d = 4 sin²θ gives the limit **208/9 + 21√3/π**. The hottest shift tends to 6√3/ε.
* The test also compares the band moments with direct frequency quadrature. On 688 admissible radius and spin evaluations from the S5 grid, increasing 1024 subintervals to 2048 changed bolometric flux by at most 1.93 × 10⁻⁹ relative and the visible fraction by 5.25 × 10⁻¹¹ absolute. These are numerical checks within this idealized model.

| 1 − a* | Orbit | Incident Φ (W/m²) | T_eq (K) | Mean UV (W/m²) | Mean below 100 nm (W/m²) |
|---:|---|---:|---:|---:|---:|
| 1.64 × 10⁻¹⁰ | ISCO | 574.47 | 224.34 | 96.86 | 14.92 |
| 4.5 × 10⁻¹¹ | ISCO | 1361.31 | 278.34 | 200.74 | 102.66 |
| 1.75 × 10⁻¹¹ | ISCO | 2555.88 | 325.81 | 292.83 | 306.96 |
| 1.3 × 10⁻¹⁴ | 1.0000379 | 302471 | 1074.62 | 603.29 | 74980.95 |

The first three rows use the calculated marginal radii. Substituting the rounded paper radii 1.00090, 1.00057 and 1.00042 instead gives 536.23, 1337.05 and 2462.71 W/m². Neither set was used for calibration.

For the Miller example the limiting expression gives Φ ≈ 302474 W/m² and the full calculation gives 302471 W/m². The latter is about 28% below the ≈420000 W/m² quoted by [Bakala et al., introduction](https://arxiv.org/pdf/2001.10991). This discrepancy remains unresolved. The peak shift is about 274202 and approximately 99.16% of the total energy arrives below 100 nm. The equilibrium temperature alone hides this spectral distribution.
