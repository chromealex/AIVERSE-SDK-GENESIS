# Science S11 · Mutual gravity, spin and heating

[`Dynamics.h`](../tools/reproduce/systems/Dynamics.h) integrates a dynamically sized vector of massive stars, planets and moons. Every pair exerts mutual forces. The kind field controls illumination and reporting. It imposes no prescribed parent orbit. Cost per step grows quadratically with body count. Storage is linear. The [companion protocol](../tools/reproduce/systems/dynamics-protocol.json) fixes the cases and checks before the runs.

GPU-TWIN: exempt — optional offline reference calculation, outside the real-time engine.

## Supplying a system

The [complete input example](../tools/reproduce/systems/example.txt) starts with the CLI's step count, step duration in days and sampling stride. Next, `load(stream)` reads the body count and zero-based target index followed by one whitespace-delimited record per body in this order.

```text
kind massSolar radiusSolar tempK x y z vx vy vz wx wy wz primeX primeY primeZ inertiaFactor k2 lagSeconds
```

* Use `star`, `planet` or `moon`. At least one star and a rotating nonstellar target are required. Stellar temperatures are positive kelvins. Enter zero for other bodies. Mass and radius must be positive in [nominal solar units](https://www.iau.org/static/resolutions/IAU2015_English.pdf#page=7).
* Position and velocity are Cartesian in au and au/day, in one inertial frame. Spin is a vector in radians/day. The prime meridian is represented by a unit equatorial vector in the same frame. For example, with spin along z use (1, 0, 0).
* The scalar inertia is I = inertiaFactor × M R² with 0 < inertiaFactor ≤ 1. The degree-two potential Love number k₂ and the time lag in seconds are nonnegative. Setting k₂ to zero disables deformation of that body. A zero lag retains its static bulge and removes its dissipation. `step(system,dt,false)` disables both for every body. Use the same switch for `energy(system,tides)`.
* Local days contain 86,400 seconds. `System.heat` and each `Body.heat` are cumulative mechanical energy converted to heat in solar mass × au²/day². For watts, `Body.powerW` uses that body's heat increment over the last step. The conversion to kilograms divides nominal solar GM by [G = 6.67430 × 10⁻¹¹ SI](https://physics.nist.gov/cuu/Constants/index.html). Dividing watts by 4πR² in m² would give a uniform surface heat flux only under an additional instantaneous redistribution assumption.

The parser reads exactly the indicated records. It rejects invalid types, overlapping bodies, nonfinite states and inconsistent orientations. The stream can contain subsequent data for a caller. The example uses the same initial conditions as `multi` at 96 steps per day.

## Presets

* `solar` starts with a Sun and an Earth analogue, circular separation 1 au.
* `kepler16` takes the [S10b binary and orbit scale](multiple-orbits.md) with a massive Earth analogue on an initially circular orbit of radius 0.7048 au. This is a hypothetical terrestrial replacement for the observed planet. In either case the orbital speed uses the combined mass, and the system is recentered on its barycentre.
* `multi` begins with an Earth–Moon analogue at 384,400 km separation. Their barycentre orbits at 1 au. A giant planet starts at 5.2 au from the barycentre of the interior system. These circular launch conditions are coplanar and initially aligned. All forces subsequently use individual bodies.

The Earth analogue has radius 6371 km, obliquity 23.44° and period 0.99726968 day. The giant has radius 71,492 km and period 0.41354 day. Their k₂, inertia factors and lags (698 and 0.001842 seconds) follow the idealizations in [Bolmont et al. (2015), Table 1](https://arxiv.org/abs/1507.04751). The Moon analogue is initially synchronous. Its parameters approximate [DE430 lunar data](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de430_moon_coord.pdf#page=8) with a rounded lag of 0.1 day compared with [0.09583 day in DE430](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de430_and_de431.pdf#page=51). The stars have imposed periods of 25 days, inertia factors of 0.07 and zero k₂. They still raise tides on the other bodies. These are comparison systems, without ephemeris fitting, measured present-day phases or frequency-dependent interior models.

## Mechanics and dissipation

For the tide raised on body i by j, let **r** point from i to j, d = |**r**| and **v** = **v**ⱼ − **v**ᵢ. Follow the first-order constant-lag equilibrium tide in [Bolmont et al., equations 5–6](https://arxiv.org/pdf/1507.04751#page=2) for each direction separately. With radii in au and lag τ in days,

```text
B = G k₂ᵢ Mⱼ² Rᵢ⁵ / d⁶
static potential = −B/2
static radial force on j = −3B r/d²
slip u = v − ωᵢ × r
A = 3B τᵢ / d²
dissipative force on j = −A (3 u_radial + u_tangential)
```

Newtonian gravity and both static bulges are central forces. The dissipative operator is integrated analytically with positions fixed during a kick. Write g = 1/Mᵢ + 1/Mⱼ. For radial slip use effective inverse mass b = g and rate coefficient a = 3A. For transverse slip use b = g + d²/Iᵢ and a = A. Over kick duration h, each component decays by f = exp(−abh). The impulse on j is (f−1) **u**/b, with its opposite on i. Transfer minus **r** cross the transverse impulse into spin angular momentum of i. The heat released in i is (1−f²)|**u**|²/(2b) for each component. This nonnegative expression avoids subtracting two nearly equal total system energies. A synchronous circular pair has zero instantaneous slip. Pure radial motion heats without changing the spin.

The solver uses a symmetric sequence of half kicks, a position and orientation drift, then half kicks in reverse pair and tide order. The equatorial frame follows changes of the spin axis by minimal rotation. At zero spin or a reversal it retains the projected meridian where possible. During drift the prime vector rotates about the spin vector. The spin axis is an instantaneous spherical-body convention, without free rigid-body wobble or a permanent quadrupole.

The model sums pairwise bulges. It omits three-body tide terms, resonant internal modes, relativistic corrections, fluid flows, mass loss, collisions and structural evolution. It rejects steps outside (0, 1] day, steps exceeding 0.05 of a local inverse angular frequency or separation-crossing time, and contact including the straight drift segment. With active deformation it also requires τ (|ω| + |**v**|/d) ≤ 0.2. These are numerical and weak-lag guards. The user must still ensure meaningful orbital, spin and small-deformation regimes. A rejected step leaves the original state unchanged.

## Independent checks

Mechanical energy includes internal translational energy, rotational energy, Newtonian potential and both static potentials when enabled. The conserved total is mechanical energy plus heat. `angular` returns the full barycentric orbital-plus-spin angular momentum vector. `momentum` returns its magnitude. Pair differences remove the common velocity of the input frame.

`verify()` isolates a pair to compare kinetic loss to heat and check torque reversal, synchronism, zero net impulse and the purely radial limit. It also checks a system with more than three stars, malformed geometry, parser boundaries, both tide settings and step refinement in all presets. The year-long checks compare 96 and 192 steps/day, position, spin, energy plus heat, angular momentum and heat with their predefined tolerances. Short integrations cannot demonstrate geologic synchronization, long-term orbital stability or a thermal equilibrium.
