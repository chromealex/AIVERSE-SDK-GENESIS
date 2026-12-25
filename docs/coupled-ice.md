# Science S4c and S4d · Core heat, convection and ice at depth

The [radial model](../tools/reproduce/coupled/Interior.h) and [coupling](../tools/reproduce/coupled/Ice.h) extend the [S2 experiment](moon-history.md). The previous calculation and its inputs remain intact. S4 carries rock temperature and the enthalpy of every water cell forward. In S2 all heat arrived at the base instantly and ice above 208.566 MPa was outside the calculation. S4 follows the whole water inventory up to the IAPWS ice VI limit and gives a conditional melt equivalent. A positive equivalent can represent disjoint pockets or partially melted cells. It does not imply an ocean or connection to a rocky seafloor.

## Interior and forcing

The model reuses S2’s [JPL satellite parameters](https://ssd.jpl.nasa.gov/sats/phys_par/), fixed surface temperatures, radiogenic decay and two-density inventory. The mean rock density is 3300 kg/m³. All water phases use 1000 kg/m³ to conserve the specified mass and geometry. Depths are water-equivalent. A sphere of radius R with rock radius c has pressure at water radius r

```text
P(r) = (4πG/3) ρw [ρw (R² − r²)/2 + (ρr − ρw) c³ (1/r − 1/R)].
```

This integrates the gravity of the enclosed mass. Compressibility, phase-dependent density, porosity, metal segregation and pressure of any atmosphere are omitted. For a uniformly heated conductive sphere the difference between mean and surface temperature is P_core/(20π k_r c). We use that steady resistance as a closure on a time-dependent mean rock temperature. The temperature of the innermost water cell approximates the rock boundary. Rock conductivity is 4 W/(m K) and heat capacity is 1200 J/(kg K) from [Chen et al., table 1](https://doi.org/10.1029/2024JE008928). Only the rock receives radiogenic heating. Its thermal inertia allows heat flow out of the core to differ from instantaneous radioactive power.

All cases start 4500 Myr before the model present with 500 K rock. The inner half of the water layer starts at its local liquidus. The outer half interpolates towards the surface temperature. These are imposed warm-start conditions. The prehistory assumes constant present-day tidal power and an external energy supply. It provides common initial conditions for the two future orbital branches and makes no claim that resonance could persist for billions of years. The model omits accretion, short-lived radioactive sources, orbital capture, secular changes to the solar flux and tidal feedback from the temperature-dependent ice.

All tidal power enters the innermost water cell. Europa and Titan use the previous forced orbit with a common illustrative k₂/Q = 0.01. Enceladus receives [orbit-integrated power](../tools/reproduce/coupled/Orbit.h) at the same dissipation factor. Its spin-up uses the instantaneous present orbit. From age 0 through +100 Myr the solver takes the mean power over each actual time step for the 2:1 locked pair or the free control. The CSV gives instantaneous values at the checkpoints. This distinguishes the energy deposited during a step from the power at its endpoint.

## Melting curves and composition

The [IAPWS melting-pressure release, equations 1–4 and table 3](https://iapws.org/public/documents/MdUFK/MeltSub2011.pdf) defines the pure-water liquidus. The code inverts the Ih curve by bisection and the other branches analytically. It checks all four published verification points. The very low pressure limit uses the water triple-point temperature. No extrapolation above 2216 MPa is allowed.

| Liquid in equilibrium with | Pressure interval (MPa) | Temperature at low and high ends (K) |
|---|---:|---:|
| Ih | ≤208.566 | 273.16 to 251.165 |
| III | 208.566–350.1 | 251.165 to 256.164 |
| V | 350.1–632.4 | 256.164 to 273.31 |
| VI | 632.4–2216 | 273.31 to 355 |

The branches describe melting. They do not identify stable cold solid phases, resolve ice II or simulate solid–solid transitions. Titan enters the VI melting-pressure interval. The old conductance and latent-heat laws are proxies at high pressure and the model does not resolve high-pressure ice convection.

The `salt` and `ammonia` scenarios impose 0.5 mol NaCl or 1.5 mol NH₃ per kg of water. For a pure melting temperature Tₘ we subtract `Rgas Tₘ² (2 b_NaCl + b_NH3) / L`, the [ideal dilute freezing-point depression](https://copland.udel.edu/~dougr/Exp1.pdf#page=1) with L in J/kg and [Rgas](https://physics.nist.gov/cgi-bin/cuu/Value?r=) in J/(mol K). The multiplier assumes complete NaCl dissociation and molecular ammonia. This ideal sensitivity holds local molality fixed, even with partial freezing. It omits saturation, precipitation, nonideal activity, eutectics, freeze concentration and pressure-dependent chemistry. In particular these shifts of high-pressure liquidus temperatures are illustrative.

## Heat transfer

A linear 2 K interval below each cell liquidus regularizes latent heat. The melt fraction f runs from 0 to 1 across this interval. Integrated heat capacity follows S2 up to the liquidus, then uses 4180 J/(kg K) for water. The latent contribution per unit mass is f times 333535 J/kg. Each interior face carries the outward power

```text
4π r₁ r₂/(r₂ − r₁) × [Nu × 566.8 ln(T₁/T₂) + Kmix ∫[T₂,T₁] f(T, P_face) dT].
```

The radii are the two cell centres, or the last centre and the surface. The face integral accounts for the temperature dependence of the mixing term. The effective coefficient Kmix = 1000 W/(m K) is a prescribed proxy for liquid mixing, including cells in partial melt. It represents neither the molecular conductivity of liquid water nor a resolved ocean circulation. Melt near the transition is sensitive to this regularization.

The outer ice uses [Arrhenius viscosity](https://doi.org/10.1029/2024JE008928) and [stagnant-lid scaling, equations 9–12](https://doi.org/10.3847/PSJ/ad6744). Tᵢ approximates the hot interior by the warmest low-pressure cell capped at its liquidus, D is the integrated solid equivalent in that pressure range and ΔT is Tᵢ minus the surface temperature.

```text
η = η₂₇₀ exp[(59400/Rgas)(1/Tᵢ − 1/270)]
Ra = ρw g α ΔT D³/(κ η)
θ = 59400 ΔT/(Rgas Tᵢ²)
Ra_crit = 20.9 θ⁴
Nu_scaled = 0.53 Ra^(1/3) θ^(−4/3)
```

The activation energy is 59400 J/mol, α = 1.6 × 10⁻⁴ K⁻¹, κ = 1.77 × 10⁻⁶ m²/s and g is surface gravity. The baseline uses η₂₇₀ = 10¹⁴ Pa s, the `stiff` variant 10¹⁵ Pa s. Nu is unity through the critical threshold. A linear ramp from 1 to Nu_scaled spans one to two times the critical Rayleigh number to avoid a discontinuous heat flux. The `conductive` variant keeps Nu at 1 but retains liquid mixing. This is a global transport approximation for the low-pressure shell. It cannot resolve the geometry or velocity of convection cells. All sensitivity cases on Enceladus use the locked orbit.

## Integration and CSV

The implicit finite-volume update equates each change in enthalpy to time-integrated heating plus incoming minus outgoing face power. The same flux enters neighbouring cells with opposite signs. The nonlinear tridiagonal solve uses Newton steps with backtracking. The global Nu is evaluated once per step. A failed implicit solve retries from the saved state with half the step, including recomputation of both integrated heat sources. Nominal steps are 1 Myr before the model present and 0.125 Myr during the orbital experiment. The solver checks the energy residual at each step and the inventory at each checkpoint.

The shared runner calls `coupled::ice::run(out)` and `coupled::ice::verify()`. Ages in Myr are relative to today. Powers in GW include radioactivity, heat from the core to water, tides and surface loss. `core_k` is the rock mean temperature. `base_mpa` is pressure at the rock boundary. `ice_km` and `deep_ice_km` respectively integrate the solid fraction below and above 208.566 MPa in pressure. A cell straddling this threshold contributes separately to each region. Their sum plus `liquid_km` equals `water_km`. `liquid_kg` uses each cell’s spherical volume. `nu` and `eta_pa_s` record outer-shell transport and hot-end viscosity. `stored_j` sums rock sensible heat relative to 0 K and water enthalpy relative to surface ice. Only changes in this convention-dependent quantity enter the energy balance.

## Results and limitations

| At t = 0 | Tidal power (GW) | Core heat flow (GW) | Solid in Ih pressure range (km) | Deeper solid (km) | Melt equivalent (km) | Nu |
|---|---:|---:|---:|---:|---:|---:|
| Europa, forced | 4247.68 | 298.0 | 5.59 | 0 | 62.27 | 1 |
| Enceladus, locked or free | 16.61 | 0.219 | 40.34 | 0 | 49.81 | 1 |
| Titan, forced | 295.29 | 463.2 | 151.92 | 471.77 | 80.88 | 2.79 |

**The present-day comparisons still fail.** No parameters were estimated from observed shell thickness or heat output. The [Juno result for Europa](https://www.nasa.gov/missions/juno/nasas-juno-measures-thickness-of-europas-ice-shell/) estimates a conductive pure-ice thickness in a regional footprint, so its use as a global comparison is conditional. For Enceladus the model is thicker than both the [Cassini gravity and libration estimate](https://doi.org/10.1002/2016GL068634) and the separate [25–28 km conductive north-pole extrapolation](https://doi.org/10.1126/sciadv.adx4338). [Petricca et al.](https://www.nature.com/articles/s41586-025-09818-x) infer 3–4 TW on Titan and favor a dissipative high-pressure solid region without an ocean. Here Titan reaches 1.053 GPa at the rock boundary, but prescribed heating is only 0.295 TW. The model omits the rheological feedback needed to test that interpretation.

Enceladus begins both orbital runs from identical thermal states. At +50 Myr, the free orbit has no remaining melt and the locked orbit retains 12.36 km equivalent. By +100 Myr both nominal cases have frozen. Under lock at +100 Myr, the imposed salt and ammonia cases retain 0.92 and 3.78 km respectively. The stiff and conductive controls each retain 28.77 km. The large sensitivity to transport, phase regularization and composition precludes interpreting these checkpoints as a freeze-out date. In an exploratory 64-cell run with a 1 K transition interval instead of 2 K, nominal present-day Enceladus ice dropped from 40.34 to 35.64 km. The wider interval regularizes the moving front on the coarse pressure grid. Both widths are numerical choices.

`verify()` checks the IAPWS points, rejection beyond the pressure limit, inventory closure, viscosity and convection, paired histories, deterministic replay and orbital power. The grids have 64 water cells on Europa and Enceladus and 128 on Titan. Across all 80 checkpoints a half-step replay changed integrated melt depth by at most 0.092 km and core temperature by 0.031 K. Doubling radial resolution separately changed melt depth by up to 0.130 km for Europa, 0.066 km for Enceladus and 5.61 km for Titan. That last value occurs in the stiff case. Small changes compared with a grid error cannot be interpreted as robust differences. Physical uncertainties remain independent of these numerical checks.
