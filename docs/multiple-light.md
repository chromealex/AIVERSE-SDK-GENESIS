# Science S10b · Radiation from multiple stars

[Light.h](../tools/reproduce/multiple/Light.h) evaluates one common epoch.
Pass a span of N ≥ 1 luminous bodies and one target position in AU, or an
[Orbits.h](../tools/reproduce/multiple/Orbits.h) system with one to three stars
followed by the dark test particle. The result retains input order. Each beam
reports distance, visible projected fraction, bolometric and ultraviolet
irradiance, photosynthetic photon flux and two dimensionless climate indices.
The five fluxes and indices are also summed over all beams.

This optional offline reference is GPU-TWIN exempt. It reads positions without
advancing the orbit. Instantaneous geometry omits travel time, aberration,
lensing, scattering, reflections, limb darkening, spots and flares. All bands
use the same opaque, spherical photospheres. Require positive radii, disjoint
photospheres, an exterior observer and 2600–7200 K. The temperature limit
comes from the climate fits. Invalid inputs are rejected before evaluating
those fits.

## Energy and photons

For star i with temperature T, radius R, distance d and visible fraction v,
the incident beam is F = v σ T⁴ (R/d)² W m⁻². This is irradiance normal to
the star-centre direction. The sum is the sum of the incident beams from
their respective directions. To illuminate a particular surface element
one would also need its normal, horizon and incidence angles. The S10b
global-mean climate approximation uses one quarter of the summed beam
flux, appropriate for distant sources.

Use the S5 [Planck integrals](../tools/reproduce/kerr/Radiation.h) with
x(λ) = hc/(λ kT) and Iₙ(x) = ∫ₓ^∞ tⁿ/(exp(t)−1) dt. Then

- UV = F [I₃(x(400 nm)) − I₃(x(100 nm))] / (π⁴/15) in W m⁻².
- PAR = F [I₂(x(700 nm)) − I₂(x(400 nm))] / [(π⁴/15) kT]
  in photons m⁻² s⁻¹.

Temperature-dependent coefficients use exact temperature keys in a bounded
cache. UV here is an unweighted blackbody estimate above the atmosphere.
Real stellar line emission and activity can change short wavelengths strongly.
No dose, atmospheric transmission or biological response follows from this
calculation alone.

The [IAU nominal constants](https://arxiv.org/abs/1510.07674) give R☉ =
695700000 m, T☉ = 5772 K and the irradiance reference S⊕ = 1361 W m⁻².
The independently rounded constants give 1361.16323 W m⁻² for the ideal
unobstructed emitter at 1 AU. As a cross-check, midpoint quadrature at
0.01 nm in wavelength of π(2hc²/λ⁵)/(exp(x)−1) times (R/d)², weighted by
λ/(hc) for photon counting, gives 165.74828114 W m⁻² UV and
1.37148310203 × 10²¹ PAR photons m⁻² s⁻¹.

## Overlapping occultations

Every apparent disc is a spherical cap on the unit sky, with axis n and
sin α = R/d. On any shared ray the entry and exit distances through a star
have product d²−R². For disjoint spheres their intervals cannot interleave.
Ordering by √(d²−R²) therefore identifies foreground blockers even at unequal
angular radii. A star can be both a source and a mask. Masks hidden by
other masks are redundant.

For each source intersect its visible cap with the complement of the union
of foreground caps. Split each small-circle rim at pairwise intersections.
A midpoint suffices to classify each open arc. Retain the source arcs outside
all masks, and subtract mask arcs inside the source and outside all other
masks. This counts a doubly blocked patch once. As in the boundary-integral
approach of [Luger et al. (2019), §2.3](https://arxiv.org/abs/1810.06559),
compute area from oriented boundaries. Here the sky circles project to
ellipses. With source axis n, arc axis m, endpoint vectors p and q, angular
span Δ around m and sine radius s, the projected contribution is

    [n · ((p − n) × (q − n)) + s² (n · m) (Δ − sin Δ)] / 2.

This adds the triangle area to the projected circular segment. Divide the
signed sum by π sin² α of the source and clamp roundoff to [0,1].
Floating-point cancellation is most important for grazing events or tiny
remaining slivers. The time series samples instantaneous visibility, so
short contacts can fall entirely between two time steps.

## Spectral weighting and checks

Following [Müller and Haghighipour (2014), equations 1–3](https://arxiv.org/abs/1401.0601),
compare weighted irradiance at each edge separately. For edge e the weight
is Sₑ(5780 K)/Sₑ(T), so the ratio to that edge's solar threshold reduces to

    Hₑ = Σᵢ Fᵢ / [S⊕ Sₑ(Tᵢ)].

Use the SDK [Exoplanet.h](../src/Exoplanet.h) coefficients from
[Kopparapu et al. (2014), table 1](https://arxiv.org/abs/1404.5292)
for a one-Earth-mass runaway greenhouse and maximum greenhouse. This updates
the edge calibration used in the original multiple-star work. At 5780 K the
two effective fluxes are 1.107 and 0.356. The instantaneous screen requires
inner ≤ 1 and outer ≥ 1. Only physical flux heats the climate model. A
screen crossing during an eclipse need not change the climate appreciably.

`multiple::light::verify()` checks the spectral reference, inverse square
law, HZ normalization, four separated stars, complete and concentric
eclipses, coincident masks, input order and invalid geometry. For two equal
overlapping masks entirely inside a source, stretching their common
projected minor axis reduces the reference overlap to the analytic
two-circle lens. The test spans sine radii 10⁻⁵ through 0.1.

An independent left-endpoint check sampled 3652.5 days at 96 and 192
steps per day. In each series consecutive samples with any visible fraction
below one count as a single event. The energy deficit compares ΣF to the
same positions with visibility set to one for every beam.

| Case | Events at either resolution | Days with overlap at 192/day | Energy deficit at 192/day |
|---|---:|---:|---:|
| Solar | 0 | 0 | 0 |
| S | 9 | 6.568 | 0.0002704% |
| P, Kepler-16 example | 145 | 42.031 | 0.07581% |
| Triple | 21 | 13.104 | 0.0002718% |

For the P case, the mean beam sum changed from 438.469596 to 438.469778
W m⁻² and the fraction passing the two-edge screen from 0.916570 to
0.916600. Event lengths depend on the assumed phases and coplanarity.
These are synthetic trajectories, with no claimed observations of eclipses
from the planet.
