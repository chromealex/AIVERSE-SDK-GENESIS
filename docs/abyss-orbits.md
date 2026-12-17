# Science S19. Resonant migration and tidal heat

[Orbits.h](../tools/reproduce/abyss/Orbits.h) supplies the interval-mean
power to the S19 thermal calculation. See the [orbital registration](../tools/reproduce/abyss/protocol-orbits.json)
and [joint protocol](../tools/reproduce/abyss/protocol.json). The engine
GPU twin exemption applies to this optional offline calculation.

## What is assumed

The forward experiment starts from present-like geometry and lasts
100 million Julian years (365.25 d each). Two existing locks maintain
4:2:1 mean motions for Io, Europa and Ganymede, and 2:1 for Enceladus
and Dione. Callisto evolves alone. The free control starts from the same
axes and removes all internal resonant exchanges. Another control retains
the locks and removes planetary torques. The constraints do not determine
capture probabilities, libration amplitudes, the stability of either
lock or the occurrence of past disruptions.

[JPL mean elements](https://ssd.jpl.nasa.gov/sats/elem/sep.html) supply
the rounded eccentricities and the axes anchoring the groups. We use
[JPL satellite masses via GM, mean radii and planet-only GM](https://ssd.jpl.nasa.gov/sats/phys_par/sep.html).
For point-mass Kepler orbits the exact ratios require small changes to
the other axes. This convention matches the approach in the
[S4 pair calculation](orbit-history.md).

| Body | Initial e | JPL axis, km | Model axis, km | Radius, km |
|---|---:|---:|---:|---:|
| Io | 0.004 | 421800 | 421800 | 1821.49 |
| Europa | 0.009 | 671100 | 669565.76 | 1560.80 |
| Ganymede | 0.001 | 1070400 | 1062869.40 | 2631.20 |
| Callisto | 0.007 | 1882700 | 1882700 | 2410.30 |
| Enceladus | 0.005 | 238400 | 238400 | 252.10 |
| Dione | 0.002 | 377700 | 378436.41 | 561.40 |

Planetary equatorial radii are 71492 and 60268 km. Jupiter starts at
a [rotation period of 0.41354 d](https://ssd.jpl.nasa.gov/planets/phys_par.html).
Saturn starts at 10 h 33 min 34 s. The [Militzer & Hubbard models](https://doi.org/10.3847/PSJ/acd2cd)
supply this Saturn period and the dimensionless moments of inertia
0.26393 and 0.2181 relative to equatorial radius. The dissipation factors
k₂/Q are [1.102 × 10⁻⁵ for Jupiter](https://doi.org/10.1038/459920a)
and [1.59 × 10⁻⁴ for Saturn](https://www.sciencedirect.com/science/article/pii/S0019103516304183).
One value applies at all frequencies for a planet, a substantial
simplification. Satellite dissipation uses the S2 and S18 scenario
k₂/Q = 0.01 with 0.1× and 10× controls, including Io. The astrometry
constraining Jupiter also involves Io, so the observational checks share
some underlying information. No measured heat flux sets the coefficients.

## Power available from migration

All equations use SI. G = 6.67430 × 10⁻¹¹ m³ kg⁻¹ s⁻². For each moon
of mass m, radius R, mean motion n = √(μ/a³) around a parent of
gravitational parameter μ and radius Rp, use the [positive torque from
the planet](https://doi.org/10.1016/j.icarus.2007.03.001) and
[small-e synchronous dissipation](https://doi.org/10.1007/s11214-023-01007-4)

```
T = 1.5 (k₂/Q)planet G m² Rp⁵ / a⁶
P = 10.5 (k₂/Q)moon (n R)⁵ e² / G .
```

A group has a common scale z = √(aᵢ/aᵢ₀) and circular actions
Λᵢ = mᵢ√(μaᵢ) = z Λᵢ₀. Its angular momentum is ΣΛᵢ − D, where D is
the angular momentum deficit ΣΛᵢ(1 − √(1 − eᵢ²)). Its energy is
−B/(2z²) with B = Σ nᵢ₀ Λᵢ₀. Define

```
n̄ = Σ(nᵢ Λᵢ) / ΣΛᵢ
W = Σ nᵢ Tᵢ                         orbital work rate from the planet
R = W − n̄ Σ Tᵢ                      excess above circular migration
Q = Σ Pᵢ                             deposited satellite heat rate
dz/dt = z³ (W − Q) / B
dD/dt = (R − Q) / n̄ .
```

The last two equations enforce orbital energy and angular momentum
conservation. For a singleton R = 0. For a locked group the incoming
torque can be concentrated on the fast inner orbit while angular momentum
moves to the slower outer orbits. This leaves power for eccentricity and
heat. When Q exceeds R the group consumes its finite deficit. Even at
zero torque, orbital contraction can support temporary heating.

The closure keeps one mode per group. The shares fᵢ of the deficit are
fixed to their initial values. Each satellite's e² is reconstructed as
xᵢ(2 − xᵢ) with xᵢ = fᵢD/Λᵢ. Thus the mode amplitude evolves while
the relative shape cannot adjust independently. The [more detailed
resonance dynamics](https://web.mit.edu/wisdom/www/resonances.pdf)
of periapses and resonant angles, inclinations, oblateness, mutual
potential energy, moon spin and obliquity are omitted. Dissipation does
not respond to temperatures, melting or chemical state. The calculation
stops outside the 100 Myr horizon, above 50000 years per step, at
e ≥ 0.1 or if the spin ceases to exceed orbital frequency.

The signed internal energy transfer to moon i is
Pᵢ + nᵢ(Λᵢ₀ dz/dt − Tᵢ). This sums to zero within the group and must
not be added to the heating. At elapsed time t the planet has supplied
angular impulse J = ∫ΣTᵢ dt. It rotates at Ω = Ω₀ − J/I and has lost
rotational energy J(Ω₀ + Ω)/2. Subtracting ∫W dt gives the energy
dissipated **inside the planet**. This reservoir is unavailable to the
satellites. The two host budgets are evaluated separately.

## Delivery and layer controls

At setup, `tidalW` and `exchangeW` are instantaneous. After each step
these are interval averages, while `energyJ` accumulates tidal heating.
The separate `availableJ` and `workJ` accumulate R and W, respectively.
All spins are rad/s. State totals include Dione even though only five
moons enter the geological comparison.

The [possible sites of tidal dissipation](https://doi.org/10.1007/s11214-025-01136-y)
motivate four bookkeeping compartments. The initial weights for core,
silicate mantle, ocean and ice are 0.1, 0.4, 0.1 and 0.4 on icy moons.
The rock factor 0.5, 1 or 2 multiplies the first two weights before
normalization. A dry opening state routes the ocean share to ice. Io
always has weights 0.1, 0.9, 0 and 0. Core and mantle are effective
inner and outer rocky reservoirs on small satellites with uncertain
differentiation. The numbers are hypotheses, with no inference of
radial viscosity or ocean modes. Calling `repartition` rebuilds all
four powers from the original total. Radiogenic heat is separate.
The single thermal budget receives the sum once. Only the chemical
energy pathways use the subdivision. Changing the subdivision alone
cannot change the modeled global heat input.

## Diagnostics

RK4 uses 16 substeps per interval, integrating each heat and work rate
at the same stages as the orbit. Independent checks in `verify()`
recover total energy changes and angular momenta from final axes and e,
test the free and unforced controls, replay the nominal solution, and
repeat all combinations of lock, external torque and the three nonzero
loss factors at 50000 and 25000 yr. At 100 Myr the maximum of relative
axis change between grids, absolute e difference and relative integrated
satellite heat difference was below 1.54 × 10⁻⁹. Across the coarse
runs the largest normalized orbital energy residual was 1.65 × 10⁻⁹ or
less. Momentum and heat partition residuals were below 1.1 × 10⁻¹³.
For each group energy is scaled by cumulative heat plus work, and
angular momentum by initial deficit plus absolute circular-action change
and supplied impulse. These checks quantify numerical closure only.

| Nominal group, 100 Myr | ∫W dt, J | ∫R dt, J | Satellite heat, J |
|---|---:|---:|---:|
| Io–Europa–Ganymede | 3.73334 × 10²⁹ | 1.97464 × 10²⁹ | 1.97457 × 10²⁹ |
| Callisto | 7.36101 × 10²⁴ | 0 | 2.85050 × 10²⁵ |
| Enceladus–Dione | 5.48862 × 10²⁶ | 3.00198 × 10²⁵ | 3.02072 × 10²⁵ |

Both planets lose 1.63622 × 10³⁰ J in total. Of this, 1.26233 × 10³⁰ J
heats the planets and 1.76374 × 10²⁹ J raises orbital energy. The moons
receive 1.97516 × 10²⁹ J. Dropping the locks reduces the latter to
6.20046 × 10²⁶ J. Keeping the locks while setting planetary torques to
zero gives 4.85311 × 10²⁶ J, paid by the orbits alone.

For a matched 100 Myr interval the [S18 fixed-e experiment](../tools/reproduce/horizons/Moons.h)
would require 1.34046 × 10²⁸ J for Europa and 5.24391 × 10²⁵ J for
Enceladus, using its original axes and system GM. S19 gives
1.34432 × 10²⁸ and 2.37139 × 10²⁵ J respectively. The former differs
by +0.29%. The latter is 45.22% of the fixed-e value. The entire
Enceladus–Dione excess power integrated over the interval is smaller
than the S18 requirement for Enceladus alone. Neither comparison proves
that the simplified lock or assumed heat partition is realized in nature.
