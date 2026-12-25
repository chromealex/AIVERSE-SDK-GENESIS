# Enceladus and Dione in a 2:1 mean-motion resonance

[Orbit.h](../tools/reproduce/coupled/Orbit.h) evolves orbital size and eccentricity, then transfers the integrated heat from Enceladus to the thermal solver. This is a **conditional forward calculation** from present-like elements to +100 Myr. It assumes an existing lock in one experiment and removes the resonant exchange in a control. It does not simulate capture, libration, escape from resonance or the ages of the moons.

## Data and assumptions

[The JPL SAT441 mean elements](https://ssd.jpl.nasa.gov/sats/elem/sep.html) give 238,400 km and 0.005 for Enceladus, 377,700 km and 0.002 for Dione. We keep the rounded eccentricities and the inner semimajor axis but set the outer axis to 238,400 × 2^(2/3) = 378,436.41 km. Both experiments start on this ideal Kepler commensurability. The difference of about 736 km from the catalogue value is intentional. The real resonance includes precession, which this point-mass approximation omits.

The [JPL satellite parameters](https://ssd.jpl.nasa.gov/sats/phys_par/sep.html) supply the gravitational parameters of Saturn, Enceladus and Dione (37,931,206.23, 7.21037 and 73.11607 km³/s² respectively) and the 252.10 km mean radius of Enceladus. We use Saturn's [equatorial radius](https://ssd.jpl.nasa.gov/planets/phys_par.html) of 60,268 km and G = 6.67430 × 10⁻¹¹ m³ kg⁻¹ s⁻². The imposed Saturn k₂/Q = (1.59 ± 0.74) × 10⁻⁴ follows the [Cassini astrometric analysis by Lainey et al.](https://www.sciencedirect.com/science/article/pii/S0019103516304183). The two endpoints are sensitivity cases, with one constant value applied at both orbital frequencies. They do not form a distribution over future orbits.

Only Enceladus dissipates heat in this model. Its fixed k₂/Q = 0.01 preserves the [original experiment's parameter](moon-history.md). Dione responds to Saturn and the resonance but has no internal dissipation. We neglect inclinations, oblateness, apsidal precession, obliquity tides, mutual potential energy, spin angular momentum of the moons and other satellites.

## Exchange of energy and angular momentum

For each moon use µ = GM of Saturn, mean motion n = √(µ/a³), circular action Λ = m√(µa) and eccentricity action Γ = Λ(1 − √(1 − e²)). Angular momentum is Λ − Γ. The orbital energy E = −µm/(2a) obeys dE/dΛ = n. Both eccentricities are recovered from e² = (Γ/Λ)(2 − Γ/Λ), including Dione's small change at constant Γ.

The positive external torque on each orbit follows [Meyer and Wisdom, equation 16](https://web.mit.edu/wisdom/www/meyerwisdom1.pdf#page=3). The small-eccentricity synchronous power in Enceladus follows [Nimmo et al., equation 3](https://doi.org/10.1007/s11214-023-01007-4).

```text
T_i = (3/2) (k₂/Q)_Saturn G m_i² R_Saturn⁵ / a_i⁶
P   = (21/2) (k₂/Q)_Enceladus (n_E R_E)⁵ e_E² / G
u   = T_E − P/n_E
v   = T_D
```

The inner eccentricity resonance uses the angle 2λ_D − λ_E − ϖ_E, with mean longitudes λ and inner longitude of periapse ϖ. [Meyer and Wisdom](https://web.mit.edu/wisdom/www/resonances.pdf) study additional resonances and passage through them. Here the coefficients of that single angle specify the action exchange (−1, 2, 1, 0), using −ϖ_E as the conjugate angle of Γ_E. The mean exchange h follows by imposing equal fractional drift of both axes. With r = Λ_D/Λ_E,

```text
h = (r u − v)/(r + 2)   for a locked pair
h = 0                    for the free control
dΛ_E/dt = u − h         dΛ_D/dt = v + 2h
dΓ_E/dt = h − P/n_E     dΓ_D/dt = 0
```

Thus the internal transfer cancels in total angular momentum. Its orbital work is (2n_D − n_E)h, zero for either experiment. Dissipation removes orbital energy at fixed angular momentum. The source of orbital work is Saturn's spin. The calculation counts work delivered to the orbits using Σ nᵢ Tᵢ and excludes heat dissipated inside Saturn. It does not deplete an evolving spin reservoir.

## Checks and transfer to ice

Fourth-order Runge–Kutta advances the actions, external impulse, work and heat every 0.025 Myr. Repeating at 0.0125 Myr tests convergence at all 100 checkpoints spaced 1 Myr apart. A run with zero external torque and no resonance retains total angular momentum while orbital energy pays for all heat. Each positive-age row in [orbit.csv](coupled-history/orbit.csv) reports changes reconstructed independently from a and e. The [predefined tolerance](../tools/reproduce/coupled/protocol.json) is 10⁻⁶ for each ratio.

```text
|ΔE + ∫P dt − W| / (W + ∫P dt)       W = ∫(n_E T_E + n_D T_D) dt
|ΔL − J| / J                         J = ∫(T_E + T_D) dt
```

The maximum residuals in the archived CSV are below 2 × 10⁻¹¹ in both ratios. For the nominal lock at +100 Myr, the external work 5.489 × 10²⁶ J supplies orbital energy gain 5.188 × 10²⁶ J and heat 3.007 × 10²⁵ J. The control accumulates 2.148 × 10²³ J of heat. The tiny numerical tail after circularization is physically indistinguishable from zero in this approximation.

`meanPowerW(locked, t, dt)` returns the instantaneous power for dt = 0 and the interval-average power for positive dt in Myr. Local accumulation preserves small residual heats. The thermal solver uses the integral over its own step, while each CSV reports instantaneous power. This coupling is one-way. Ice rheology and composition do not change the prescribed tidal coefficients. The past thermal initialization uses fixed present-day forcing. The orbit solver covers only t ≥ 0.
