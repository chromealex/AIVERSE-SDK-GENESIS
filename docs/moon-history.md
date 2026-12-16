# Science S2 · Ice and melt under prescribed orbital forcing

[Ice.h](../tools/reproduce/history/Ice.h) integrates a spherical water layer on Europa, Enceladus and Titan. The three experiments ask how much ice can remain if eccentricity is maintained, decays, or is zero throughout. The output is conditional on the energy supply, transport law and initial heat inventory. It cannot determine whether melt forms a connected ocean.

## Reproduction and scope

The shared history runner calls `history::ice::run(out)` for the CSV and `history::ice::verify()` for numerical checks. The C++17 header is self-contained and reads no files. The [observational screens](../tools/reproduce/history/protocol.json) are separate from the calculation. Neither a measured shell thickness nor a measured thermal power enters the integration. No calibration uses the comparison results.

One run contains 72 rows, with ages 0, 100, 500, 1000, 2000, 3000, 4000 and 4500 Myr since an idealized warm start. At age zero half the **depth** of the active layer is melted. This initializes stored energy, including the unresolved effects of earlier formation and heating. It does not imply a known age or initial state for any moon. In particular, Enceladus may have a shorter history.

* `maintained` holds eccentricity at the tabulated value from start to finish. It presupposes an external supply of orbital energy. The calculation does not establish that a resonance or any other mechanism could sustain the forcing for 4.4 billion years between the 100 and 4500 Myr checkpoints.
* `damped` starts with the same eccentricity and prescribes an exponential decline with an illustrative e-folding time of 100 Myr.
* `no_tides` sets eccentricity to zero, eliminating all tidal heating in this model. Radiogenic heat and the initial inventory remain.

These are forced histories. Semimajor axes and surface temperatures are fixed. The model omits migration, resonance capture, spin evolution, librations, obliquity and feedback of changing rheology on the orbit. Even the damped case does not close an orbital energy budget.

## Input data and units

The [JPL satellite physical parameters](https://ssd.jpl.nasa.gov/sats/phys_par/) supply mean radius and satellite gravitational parameter. The [JPL mean elements](https://ssd.jpl.nasa.gov/sats/elem/) supply semimajor axis and rounded eccentricity for JUP365 and SAT441 at J2000. Rounding matters because the heating rate scales as eccentricity squared. The code converts km to m and km³/s² to m³/s².

| Satellite | R (km) | GM (km³/s²) | a (km) | e₀ | Fixed surface temperature (K) |
|---|---:|---:|---:|---:|---:|
| Europa | 1560.80 | 3202.71210 | 671100 | 0.009 | [100](https://doi.org/10.1029/2024JE008928) |
| Enceladus | 252.10 | 7.21037 | 238400 | 0.005 | [75](https://doi.org/10.1002/2017JE005404) |
| Titan | 2574.76 | 8978.13710 | 1221900 | 0.029 | [93.7 at the Huygens landing site](https://archives.esac.esa.int/psa/ftp/CASSINI-HUYGENS/HUYGENS_HK/HP-SSA-HK-2-3-V1.0/DOCUMENT/PUBLICATIONS/HUYGENS_OVERVIEW_NATURE2005.PDF#page=2) |

[JPL astronomical parameters](https://ssd.jpl.nasa.gov/astro_par.html) give G = 6.67430 × 10⁻¹¹ m³ kg⁻¹ s⁻², a Julian year of 365.25 × 86400 s and system GM values of 126712764.1 and 37940584.8418 km³/s² for Jupiter and Saturn. System GM approximates the point-mass gravitational parameter for each orbit.

## Heat and water budget

The mean motion is `n = sqrt(GM_system / a³)` in rad/s. For a synchronous body at small eccentricity the global power in W is

```text
P_tide = (21/2) (k₂/Q) (nR)⁵ e² / G
P_rock = M_rock Σ C_i H_i exp(−λ_i t)
```

The [synchronous heating law, equation 3](https://doi.org/10.1007/s11214-023-01007-4) provides a common dimensionless reference scale k₂/Q = 0.01. It is an experiment parameter for all three bodies. Independent histories also use 0.005 and 0.02. Halving or doubling this factor scales tidal power linearly at fixed orbital elements, while ice responds nonlinearly. All power reaches the base of the active layer immediately. The calculation omits storage in the rock, short-lived radionuclides, localization of dissipation and transport delays.

[Chen et al., tables 1 and 2](https://doi.org/10.1029/2024JE008928) supply the reference densities, ice thermal properties and four chondritic isotope inputs. Here age is in Myr and the published decay rates per year are multiplied by 10⁶.

| Isotope | Initial mass fraction Cᵢ (kg/kg rock) | Hᵢ (W/kg isotope) | λᵢ (Myr⁻¹) |
|---|---:|---:|---:|
| U-235 | 5.4 × 10⁻⁹ | 5.687 × 10⁻⁴ | 9.8485 × 10⁻⁴ |
| U-238 | 19.9 × 10⁻⁹ | 9.465 × 10⁻⁵ | 1.5514 × 10⁻⁴ |
| Th-232 | 38.7 × 10⁻⁹ | 2.638 × 10⁻⁵ | 4.9405 × 10⁻⁵ |
| K-40 | 738 × 10⁻⁹ | 2.917 × 10⁻⁵ | 5.4279 × 10⁻⁴ |

A two-density mixture estimates the water inventory from satellite mass and radius alone. For `V(r) = 4πr³/3`, rock volume is `(GM_sat/G − ρw V(R))/(ρr − ρw)`. Rock mass is its volume times 3300 kg/m³. The rest is an equivalent layer of water at 1000 kg/m³ in either phase. This neglects porosity, metal, compression, expansion upon freezing and salinity. All depths are therefore **water-equivalent**.

With constant surface `g = GM_sat/R²` the pressure beneath ice of thickness d is `ρw g d`. The active layer ends at the shallower of the inferred rock boundary and 208.566 MPa. Its melting point is approximated by a straight line from 273.16 K at negligible pressure to 251.165 K at the upper pressure bound, using the [IAPWS ice Ih endpoints](https://iapws.org/technical-guidance/release/MeltSub). This secant omits the curvature of the melting line. Deeper high-pressure phases are excluded from the heat capacity and melt inventory. The simplification is especially severe for Titan.

For basal radius b = R − d, surface temperature Tₛ and basal temperature Tᵦ, conductivity `k(T) = 566.8/T` W m⁻¹ K⁻¹ gives a source-free steady profile at each step. Spherical Fourier conduction makes log temperature linear in reciprocal radius.

```text
ln(T(r)/Tₛ) = ln(Tᵦ/Tₛ) (R − r) b / (d r)
P_loss     = 4π × 566.8 R b ln(Tᵦ/Tₛ) / d
h(T)       = (T − Tₛ) [185 + 3.5185 (T + Tₛ)]
E          = ∫[b,R] 4πr² ρw h(T(r)) dr + M_liquid [h(Tᵦ) + L]
```

The integral uses four-point Gauss–Legendre quadrature. The specific sensible enthalpy h in J/kg integrates the heat capacity of ice relative to Tₛ. Melt is isothermal at the interface melting point with a fixed [latent increment L = 333535 J/kg](https://nvlpubs.nist.gov/nistpubs/jres/81A/jresv81An1p5_A1b.pdf#page=4). Liquid mass comes from the volume between the active layer bottom and b. After freeze-out the model cools the base instead of accumulating an unphysical negative mass. A secondary experiment multiplies heat loss by three throughout the history while keeping the same profile closure. This tests more efficient transport. It does not solve solid-state convection or determine its onset.

Each 0.5 Myr step carries the previous stored energy into a scalar bisection. The inputs are integrated analytically over the step, including the squared eccentricity decay. The outgoing power uses the average of both end states.

```text
E_new − E_old = Δt_seconds [mean(P_rock + P_tide) − (P_loss_old + P_loss_new)/2]
```

## Outputs and interpretation

`eccentricity` and the three `*_gw` powers are instantaneous at `age_myr`. `ice_km + liquid_km = active_km`. `liquid_kg` counts only active melt. `unresolved_km` holds the excluded deep layer. `base_k` is the temperature beneath the ice and `stored_j` is E above. `enhanced_ice_km` and `enhanced_liquid_kg` come from the tripled-transport history. `half_k_ice_km` and `double_k_ice_km` vary k₂/Q with normal transport.

| At 4500 Myr, maintained | Tides (GW) | Rock (GW) | Ice (km) | Melt (kg) | Ice with tripled heat loss (km) | Ice with half / twice k₂/Q (km) |
|---|---:|---:|---:|---:|---:|---:|
| Europa | 4247.68 | 168.47 | 3.93 | 1.87 × 10²¹ | 11.69 | 7.54 / 2.01 |
| Enceladus | 16.62 | 0.215 | 30.52 | 2.78 × 10¹⁹ | 73.63 | 53.86 / 16.35 |
| Titan | 295.29 | 331.17 | 73.58 | 6.12 × 10²¹ | 154.00 | 92.31 / 51.87 |

**All three maintained outcomes miss their independent screens.** The damped and zero-eccentricity outcomes also miss. Numerical reproducibility gives no evidence that the physical parameters are accurate.

* Europa freezes through the 67.85 km inventory without maintained eccentricity. [Juno's roughly 29 km estimate](https://www.nasa.gov/missions/juno/nasas-juno-measures-thickness-of-europas-ice-shell/) concerns the conductive layer in a regional footprint under assumptions about pure ice. The comparison with a global water-equivalent thickness is conditional.
* Enceladus retains 1.05 × 10¹⁹ kg at 100 Myr in the damped run and has frozen by the 500 Myr checkpoint. The zero-eccentricity case is already frozen at 100 Myr. The two reach 90.15 km of ice by the end. [Cassini gravity, shape and libration models](https://doi.org/10.1002/2016GL068634) give a mean shell of 18–22 km. No south polar flux was used to set global forcing.
* Titan has 154.00 km active and 550.57 km unresolved. The damped case keeps 32.23 km of conditional melt, while tripled transport freezes even the maintained case. [Petricca et al. (2025)](https://www.nature.com/articles/s41586-025-09818-x) infer 3–4 TW of dissipation and favor high-pressure ice near melting without a global ocean. The imposed forcing here gives only 0.295 TW and this model cannot represent their dominant dissipation mechanism. A positive computed melt equivalent does not establish an ocean on Titan.

## Numerical checks

The verification routine checks mass, the pressure bound, zero eccentricity, quadratic eccentricity scaling, linear dissipation scaling, analytic source averaging, monotonic profiles, energy closure at every step, a steady state, transient memory, repeatability and the Enceladus contrast. Halving the time step to 0.25 Myr across all 288 reported states of the four parameter variants changed ice depth by at most 0.072 m, basal temperature by 0.00155 K and energy by a relative 0.0000161 in the reference run. These numerical differences do not quantify uncertainty in the underlying physics. Two successive CSV exports on the same build matched byte for byte. The calculation uses double precision and the standard math library, so cross-platform bit identity is not assumed.
