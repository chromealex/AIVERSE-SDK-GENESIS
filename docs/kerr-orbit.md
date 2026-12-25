# Clocks and tides on circular Kerr orbits

[Orbit calculation](../tools/reproduce/kerr/Orbit.h) · [Experiment protocol](../tools/reproduce/kerr/protocol.json)

The experiment follows the centre of a small test planet on a prograde, circular, equatorial geodesic around an isolated Kerr black hole. It reports the coordinate clock, radial stability and two measures of tidal stress. A stable orbit and a small instantaneous tide leave many hazards unresolved. Neither result establishes habitability.

## Coordinates and clocks

`kerr::orbit::evaluate(massSolar, spinDeficit, r, planetMassEarth, planetRadiusEarth)` uses the Boyer–Lindquist radius in gravitational radii r_g = GM/c², the spin deficit δ = 1 − a* in (0, 1], and positive finite masses and radii. The last two inputs default to one. The [IAU 2015 nominal mass parameters](https://www.iau.org/common/Uploaded%20files/IAUGA2015-Resolution-B3-recommended-nominal-conversion.pdf#page=3) are GM☉ = 1.3271244×10²⁰ and GM⊕ = 3.986004×10¹⁴ m³/s². We use c = 299792458 m/s and the GENESIS mean Earth radius of 6371000 m.

With a = a*, the outer horizon is r₊ = 1 + √(δ(2−δ)). The radial stability boundary follows [Bardeen, Press & Teukolsky (1972), Eqs. 2.16 and 2.20–21](https://articles.adsabs.harvard.edu/pdf/1972ApJ...178..347B#page=5). Substituting x = √r − 1 gives the equivalent equations

```text
r² − 6r + 8a√r − 3a² = 0
x³(4+x) − δ(2+8x+3δ) = 0.
```

The latter has one positive root. Bisect on r−1 in [0,5], computing x = (r−1)/(√r+1). This avoids cancellations among order-one terms when δ is near 10⁻¹⁴. Supply δ directly since rounded a loses much of this information. Exactly extremal and retrograde holes are excluded.

The angular velocity is Ω = c³/[GM(r³ᐟ²+a)]. Normalising the four-velocity proportional to (1,0,0,Ω) in the equatorial Kerr metric gives

```text
d = r³ᐟ² − 3√r + 2a = x²(3+x) − 2δ
dt/dτ = (r³ᐟ²+a)/√(r³ᐟ² d)
orbitalPeriodS = 2π / Ω.
```

The period is in coordinate seconds as measured at infinity. The clock ratio converts elapsed proper time into elapsed coordinate time. It does not by itself specify a photon's frequency shift or the rate at which a distant observer receives pulses. An orbit is marked stable only when r > r_ISCO. The ISCO itself has finite diagnostics and marginal radial stability. Below it this experiment leaves both clocks and the tidal acceleration undefined, including in the region where unstable circular orbits exist.

## Two different tidal tests

Let Rₚ and μₚ denote planet radius in metres and GMₚ in SI. Let μ = GM for the hole. The `rocheRadius` field reproduces the rough scale in [Bakala, Dočekal & Turoňová (2020), Eq. 26](https://arxiv.org/pdf/2001.10991#page=9), (Rₚ/r_g)(μ/μₚ)¹ᐟ³. A simple comparison puts the orbit outside that scale if r > rocheRadius. For an Earth analogue, equating the scale to r = 1 gives about 1.64×10⁸ M☉, consistent with the paper's approximate 1.63×10⁸ M☉ at its hot edge. The unit radius here is a scale comparison only.

For the local stretching test use [Ishii, Shibata & Mino (2005), Eqs. 135–143 and 148–150](https://arxiv.org/pdf/gr-qc/0501084#page=14). In geometrical units B = L − aE for specific axial angular momentum L and energy E. The most stretching direction has negative curvature eigenvalue. Its magnitude gives the leading freely falling differential acceleration across **one** planetary radius.

```text
B²/r² = (x+δ)²/(√r d)
tidalAcceleration = (2+3B²/r²) μ Rₚ / (r r_g)³
surfaceGravity = μₚ / Rₚ²
```

Both accelerations are in m/s². The factor approaches 2 in the Newtonian far field and equals 3 at the ISCO for all supported spins. The local criterion `tideSafe` requires strict orbital stability and stretching smaller than surface gravity. This is a linear curvature estimate with Newtonian self-gravity for a body small compared with the curvature scale. A fluid Roche limit depends on shape, rotation and internal structure. The calculation does not model deformation, tensile strength, tidal heating, orbital decay, spin evolution or inspiral. Coordinate differences in r are unsuitable for measuring physical clearance at the horizon.

## Numerical controls

At δ = 1.3×10⁻¹⁴ and r = 1.0000379, the [Miller example](https://arxiv.org/pdf/2001.10991#page=2) lies above the ISCO (1.00003732633) and horizon (1.00000016125). The computed dt/dτ = 60935.19 gives 6.9513 far Julian years per local hour. For 10⁸ M☉ the coordinate period is 6189.73 s. The radial stretch is 78.77 m/s² versus 9.82 m/s² self-gravity. At this fixed spin and radius the two critical masses are 1.6352×10⁸ M☉ from the rough scale and 2.8322×10⁸ M☉ from the local tensor. The orbit around 2×10⁸ M☉ thus clears only the first test.

`kerr::orbit::verify()` checks both sides of each grid ISCO one representable radius away, the marginal tidal identity, finite mass scaling, invalid spins and the Schwarzschild result dt/dτ = √2 at r = 6. At r = 10⁷ and a* = 0.9 the fractional clock excess is 1.50000034×10⁻⁷, consistent with 3/(2r). The coordinate period and radial stretch approach their Newtonian expressions.

For an independent check, enumerate all 5616 protocol combinations including marginal rows, preserving the binary64 inputs exactly in 72-digit decimal arithmetic. Use the closed-form ISCO in Bardeen et al. Eq. 2.21 and the unfactored formulae above. Of 2752 rows at or above the ISCO, 999 passed the strict stability and local tide tests together. The maximum relative errors were 2.48×10⁻¹⁰ in r₊−1, 2.90×10⁻¹³ in r_ISCO−1, 5.64×10⁻¹⁶ in dt/dτ, 4.50×10⁻¹⁶ in coordinate period and 1.01×10⁻¹⁵ in tidal acceleration. Both SDK numeric modes produced identical orbital rows locally. These errors measure evaluation of the equations at the supplied radii. Rounding a physical radius very close to the ISCO introduces additional uncertainty.

GPU-TWIN: exempt — small prescribed offline reference grid.
