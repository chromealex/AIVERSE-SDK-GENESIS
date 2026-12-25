# Science S12. Ocean heat and stellar wind

[Climate.h](../tools/reproduce/geologic/Climate.h) consumes the S11 annual
maps and S10 geological background. The [frozen climate protocol](../tools/reproduce/geologic/protocol-climate.json)
specifies the parameters and checks. The [joint protocol](../tools/reproduce/geologic/protocol.json)
defines SST calibration, held-out rows and event durations. This optional
offline CPU reference is exempt from the engine GPU twin requirement.

## Spatial heat balance

Let μ = sin(latitude), λ = longitude, R = 6,371 km, and T be temperature in °C.
The 16 × 16 annual-mean S11 grid has constant Δμ = 2/16 and Δλ = 2π/16, hence
equal areas R² Δμ Δλ. Cell 0 starts the southernmost row at the date line.
The surface is a continuous mixed ocean, including cells corresponding to land
on Earth. The initial T is the S10 background. Equilibration runs for 10,000
years at full light before a crisis, with erosion disabled.

```
C ∂T/∂t = (1−α) f Q − A − B(T − H)
          + s D [∂μ((1−μ²) ∂μT) + (1−μ²)⁻¹ ∂λλT]
          − s [∂λ(T ∂μψ) − ∂μ(T ∂λψ)]
H = T_S10(age) − 15 °C + ΔT_crisis
ψ = (C U / R) (1−μ²) sin(2λ)
```

Q is local irradiance in W m⁻². Its annual and day/night averaging is already
in S11. Light fraction f also multiplies the local S11 PAR photon flux.
The linear outgoing flux uses the crisis temperature anomaly as an equivalent
radiative forcing B ΔT. At fixed light a global anomaly takes time to develop.
A separate darkening can add further cooling, so this is a combined stress
scenario. No event temperature is imposed directly on the water.

* The 50 m wind-mixed layer has C = 210 MJ m⁻² K⁻¹ following
  [Vladilo et al. (2013), Appendix](https://doi.org/10.1088/0004-637X/767/1/65).
* A = 203.3 W m⁻², B = 2.09 W m⁻² K⁻¹ and D = 0.649 W m⁻² K⁻¹ follow
  [North, Cahalan & Coakley (1981), pp. 100 and 118](https://eisenman.ucsd.edu/courses/2024-sioc224/files/north-1981.pdf#page=28).
  D represents effective horizontal redistribution in an energy-balance
  model and does not isolate a measured ocean diffusivity. S12 extends
  meridional diffusion to the two horizontal dimensions.
* U = 0.02 m s⁻¹ sets the scale of imposed recirculation. This is a scenario
  choice. The velocity varies with latitude and longitude. There is no
  dynamical ocean momentum equation. The shared multiplier s acts on both
  currents and diffusion. The control s = 0 turns both off. Calibration of
  s and α against modern SST cannot identify either transport term separately.
  S10 fossil losses play no part in this fit.

Each face contributes equal and opposite heat fluxes to its two cells.
Eastward flow is the north-minus-south corner difference of ψ divided by
Δμ Δλ. Northward flow is the west-minus-east difference with the same
denominator. Shared corner values cancel around each cell. The seam wraps
and the polar flux vanishes. Advection uses the upstream temperature.
Diffusion uses centered differences with the face metric. Numerical diffusion
from upwinding is additional to the specified D.

A banded implicit Euler solve advances each substep in local seconds.
For blocks up to one year the number of substeps is ceil(48 × years), at
least one. Longer blocks use eight substeps at their prescribed mean forcing.
This favors equilibration over resolving fast transients in long blocks.
Only the first year of a crisis gets the short-step treatment. Comparing 64
and 128 blocks tests sensitivity to the geological sampling. Neither
comparison establishes convergence in spatial resolution.

The reported heat residual in W m⁻² is the largest absolute global mean
of storage minus net radiative input over substeps of a block. All cell
fluxes cancel in that mean. In the uncalibrated solar case at 192 S11
steps per day, α = 0.30 and s = 1, the modern mean after equilibration
was 16.7569 °C and the residual was below 1e−10 W m⁻².

## How temperature reaches biology

The thermal solver retains the unclipped T. For the S10 solubility fit and
consumer interface only, water temperature is bounded to 0–40 °C. Dissolved
oxygen is the S10 equilibrium concentration times the fraction of total
atmospheric mass remaining. This assumes unchanged mixing ratios, surface
gravity and area, rapid equilibration and proportional partial pressure.
Oxygen consumption, vertical gradients, thermal feedback from erosion,
sea ice, latent heat, dry land, clouds and seasonal cycles are unresolved.
Clipped cells can have little liquid habitat in reality. A linear outgoing
law extrapolated into very cold, dark conditions can become nonphysical.
Kepler-16 is a wind sensitivity case with Earth gravity and atmosphere.

## Mechanical wind budget

The calculation follows the energy accounting discussed by
[Blackman & Tarduno (2018)](https://doi.org/10.1093/mnras/sty2640).
It uses the S11 dynamic pressure p = ρv² in Pa with v = 400 km s⁻¹.
A time-weighted pressure input matters because S11 saves more samples near
activity episodes. The annual input is repeated unchanged over each run.
The reference reservoir is 5.148 × 10¹⁸ kg from
[Trenberth & Smith (2005)](https://doi.org/10.1175/JCLI-3299.1).
With GM = 3.986004 × 10¹⁴ m³ s⁻² and R as above,

```
b = max(1, [2 B_eq² / (μ₀ p)]^(1/6))           for p > 0
area = π (b R)²
windKgS = p area / v
incidentW = ½ windKgS v²
escapeKgS = η incidentW / (GM / R)
removedKg = min(remainingKg, escapeKgS × seconds)
actualKgS = removedKg / seconds
```

Here B_eq is the assumed equatorial field in tesla and b is the S11
pressure-balance distance in planet radii, floored at the surface. With no
wind the code uses b = 1 as a bookkeeping convention and all rates vanish.
The intercepted wind and the escaping atmosphere are different mass flows.
At 400 km s⁻¹ even a small intercepted wind mass can in principle supply
the escape energy for more gas. The capped rate is averaged over the entire
block even if the reservoir runs dry earlier.

η is the assumed fraction of incident kinetic power that goes to unbinding
atmospheric gas. The unmagnetized experiment varies η from zero to one.
At fixed η = 0.01 the 3.1 and 31 μT cases change only the collecting area.
A larger obstacle intercepts more power in this construction. The result
does not determine whether a field protects a real atmosphere. Coupling,
reflection, field topology, reconnection, momentum limitations and cooling
can greatly change escape. Evaluating the nonlinear obstacle size at mean
pressure also neglects its time variability. The budget excludes XUV heating,
photochemistry, ion pickup physics, thermal loss and resupply. Its unit
efficiency is an energy ceiling for this channel alone.

## Reproducible checks

The geologic runner calls `climate::verify()`. A passive pulse crosses the
longitude seam, stays bounded and preserves its area mean to 1e−10 K. A
uniform tracer stays uniform. A signed face check distinguishes upstream
transport from symmetric diffusion. With radiation alone the analytic
solution for zero net constant input is T₀ exp(−Bt/C). Starting at 15 °C,
the one-year absolute errors at 48, 96 and 192 substeps were 0.01122, 0.00562
and 0.00281 K. A spatially varying illumination test also checks decreasing
error against 192 substeps and exact repeatability. Wind checks cover the
zero limits, efficiency scaling, pressure balance, energy units, dissolved
oxygen response and exhaustion with no repeat removal.
