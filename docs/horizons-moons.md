# Science S18 · Conditional liquid reservoirs on Europa and Enceladus

The reference calculation holds orbital eccentricity fixed for 100 Myr.
At nominal dissipation both satellites retain liquid. An independent
two-body calculation removes external orbital pumping. Both satellites
then freeze through their modeled water inventories in about 30 Myr.
These different outcomes depend on the assumed energy supply.

[Moons.h](../tools/reproduce/horizons/Moons.h) uses the
[initial design](../tools/reproduce/horizons/protocol-web.json). The
[isolated-orbit experiment](../tools/reproduce/horizons/protocol-isolated.json)
was added after inspecting the energy required by the primary grid.
The two histories remain separate in [moons.csv](horizons/moons.csv)
and [isolated.csv](horizons/isolated.csv).

## Inputs and physics

The [S2 model](moon-history.md) supplies the JPL geometry, the
two-density inventory, radiogenic decay, spherical conductive temperature
profile and stored sensible and latent energy. The [S4 model](coupled-ice.md)
supplies an ice viscosity and stagnant-lid transport multiplier.
The [JPL mean elements](https://ssd.jpl.nasa.gov/sats/elem/) give
a = 671100 and 238400 km and rounded eccentricities 0.009 and 0.005.
The [JPL satellite parameters](https://ssd.jpl.nasa.gov/sats/phys_par/)
supply mean radii and GM. Neither observed shell thickness nor observed
thermal power is an input. The observational screens were used in earlier
SDK studies, so this is a repeat comparison.

At small eccentricity e, synchronous rotation and zero obliquity,

```text
n² = GM_host / a³
P_tide = (21/2) (k₂/Q) (nR)⁵ e² / G
P_out = Nu × 4π × 566.8 × R(R−h) ln(T_base/T_surface) / h
```

[The synchronous heating expression](https://doi.org/10.1007/s11214-023-01007-4)
gives power in W. The fixed nominal k₂/Q = 0.01 is common to both bodies.
Use factors 0, 0.1, 1 and 10, each with initially frozen depth fractions
0.1, 0.5 and 1. Surface temperatures stay at 100 and 75 K. Starting with
all ice places the base at the pressure-dependent melting point. Negative
values of the S2 inventory coordinate allow cooling below it.
The experiment begins at a nominal rock age of 4.5 Ga.
The time origin is illustrative, without a reconstructed earlier history.

For ice thickness h in m, thermal conductivity is 566.8/T W/(m K).
The [stagnant-lid approximation](https://doi.org/10.1029/2021JE006963)
motivates enhanced transport. The S4 Nusselt multiplier Nu scales
the conductive loss once, while storage retains the S2 reference
temperature profile. Internal heat reaches this column immediately.
This reduced model omits core inertia, distributed dissipation,
brines and spatial convection. A more resolved [Europa convection
study](https://doi.org/10.1029/2024JE008928) illustrates the limits
of a single global thickness.

At each step bisection solves the backward Euler balance

```text
E_new − E_old = Δt (P_tide + P_radio − P_out,new).
```

Radioactive power is averaged over the step. The ledger residual uses
initial step energy plus incoming work as scale. Ice plus liquid
thickness closes to the S2 active inventory. The reported basal
temperature also exists for fully frozen columns. It must be read with
liquid thickness. The dimensionless deformation proxy
e (GM_host / GM_moon) (R/a)³ enters the common surface opening diagnostic.
A nonzero value does not establish a continuous path to liquid or permit
sunlight in the associated [ecological example](horizons-web.md).

## Primary 100 Myr sensitivity

| Body | Final ice at nominal forcing | Liquid equivalent | Final total input | Ice at 10× | Ice at 0 and 0.1× |
|---|---:|---:|---:|---:|---:|
| Europa | 3.935 km | 63.919 km | 4.411 TW | 0.409 km | 67.855 km |
| Enceladus | 30.590 km | 59.564 km | 16.825 GW | 3.468 km | 90.155 km |

Nominal rows start half frozen. Varying that fraction shifts final
nominal Enceladus ice from 30.497 to 36.050 km. At the two weakest
forcings all three initial states end fully frozen on both bodies.
The largest final thickness difference between 50 and 25 kyr steps
is 2.20 m or less across 24 paired histories. At the central settings
the differences are about 0.0006 m on Europa and 0.219 m on Enceladus.
Numerical agreement does not resolve the uncertain dissipation, ice
transport or comparison between a local observation and a global shell.

## Additional test without eccentricity pumping

Assume a point-mass host, negligible spin angular momentum and a fixed
orbital angular momentum. The circular orbit has radius
a_c = a(1−e²). From the Kepler energy −GM_host m/(2a), the remaining
available energy above that orbit is U = GM_host m e²/(2 a_c).
Thus e²/e₀² = U/U₀. Compute a = a_c/(1−e²) and evolve
dU/dt = −P_tide using an exponential midpoint update of the positive
decay rate (P₀/U₀)(a₀/a)^(15/2). Each thermal step receives the actual
decrement of U divided by its duration. A separate ledger tracks
U plus cumulative work. Held radiogenic and initial-state assumptions
are identical to the nominal case.

| Satellite | Initial U (J) | Maintained tide work (J) | Work / U | First frozen census, 50 / 25 kyr steps |
|---|---:|---:|---:|---:|
| Europa | 3.670 × 10²⁶ | 1.340 × 10²⁸ | 36.53 | 29.850 / 29.825 Myr |
| Enceladus | 2.149 × 10²³ | 5.244 × 10²⁵ | 244.00 | 31.100 / 31.100 Myr |

The largest normalized discrepancies are below 5.7 × 10⁻¹⁵ for orbital
energy and 2.3 × 10⁻¹⁴ for column energy in these four runs.
The liquid-time fraction credits each interval ending with positive
melt. Census times only bracket phase crossings.

Maintained forcing requires replenishment. The [Laplace resonance of
the Galilean moons](https://www.sciencedirect.com/science/article/pii/S0019103596956699)
and the [orbital evolution of Enceladus and Dione](https://www.sciencedirect.com/science/article/pii/S0019103518302665)
motivate exchange with other orbits and the primary's spin. Their
existence alone does not establish the rate assumed here. The isolated
and forced limits do not model resonance capture, orbital migration
or the past or future lifetime of either actual ocean.
