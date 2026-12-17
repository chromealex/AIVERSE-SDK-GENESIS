# Science S10b · Stellar motion and one test particle

[`Orbits.h`](../tools/reproduce/multiple/Orbits.h) integrates one to three stars and a massless object under Newtonian gravity. The [experiment](../tools/reproduce/multiple/protocol.json) passes all simultaneous positions to the light and climate calculations. Stellar output, temperature and radius do not evolve during the ten Julian years. Gas, tides, relativistic corrections, mass loss, other planets and radiation pressure are omitted.

GPU-TWIN: exempt — optional offline reference calculation, outside the real-time engine.

## Units and initial conditions

All positions and velocities are Cartesian, in au and au/day. Days contain 86,400 s. A mass in solar units multiplies the [IAU nominal solar mass parameter](https://www.iau.org/static/resolutions/IAU2015_English.pdf#page=7) of 1.3271244 × 10²⁰ m³/s². A radius in solar units multiplies 695,700,000 m. Use [149,597,870,700 m per au](https://doi.org/10.3847/0004-6256/152/2/41). The star count is also the zero-based index of the final, massless object.

The built-in examples are coplanar and prograde. At t = 0, each binary relative position lies along positive x at pericentre a(1−e). The relative velocity points along positive y with magnitude √[G M(1+e)/(a(1−e))] for total mass M. Split the relative state inversely to mass about the barycentre. Place the particle at positive x relative to its specified centre, moving at the circular speed √(G M/r) relative to that centre. Only the single-star control remains exactly Keplerian in the continuous equations.

| Case | Stars as (solar mass, solar radius, K) | Relative stellar orbit | Initial particle |
|---|---|---|---|
| solar | (1, 1, 5772) | Single star | 1 au about primary |
| S | solar plus (0.6, 0.6, 4000) | 6 au, e = 0.1 | 1 au about primary |
| P_Kepler16 | (0.6897, 0.6489, 4450) and (0.20255, 0.22623, 3311) | 0.22431 au, e = 0.15944 | 0.7048 au about stellar barycentre |
| triple | S plus (0.4, 0.4, 3500) | Inner S pair, outer 60 au, e = 0.1 | 1 au about primary |

The triple starts with the third star orbiting the inner pair's barycentre. Translate and boost the inner pair together before adding the particle. All subsequent forces use individual stars. The S and triple examples are synthetic. Initial alignment favours eclipses and cannot estimate their occurrence in an isotropic sample.

For the P case, [Doyle et al. (2011)](https://doi.org/10.1126/science.1210923) measured a transiting planet around Kepler-16. We use the binary parameters and temperatures compiled in [Table 1 of Georgakarakos et al. (2021)](https://doi.org/10.3389/fspas.2021.640830), with the observed planetary semimajor axis as a circular launch radius. The osculating binary period [reported for the original solution](https://academic.oup.com/mnras/article/511/3/3561/6515255) is 41.079220 days. The rounded inputs give 41.07978 days by Kepler's third law. We discard the planet's mass, eccentricity, inclination and measured phase, so the resulting series cannot predict actual transit dates or the giant planet's climate.

## Integration and checks

Accelerations use G Σ mⱼ (rⱼ − rᵢ)/|rⱼ − rᵢ|³. All bodies receive a half velocity kick, a full drift and a half kick using the new positions. The last body attracts none of the stars. A step is rejected for invalid inputs, overlapping endpoint radii, a nonpositive interval or more than one day. Pair checks before and after the drift require h √[G (mᵢ + mⱼ)/r³] ≤ 0.05 and h |Δv|/r ≤ 0.05. These resolution guards do not locate the exact time of contact. The code commits the new state only after validation. Users of custom states must supply finite, positive stellar masses, radii and temperatures and a final particle with zero values for those three fields.

`energy` and `momentum` report stellar internal energy in solar masses × au²/day² and the magnitude of orbital angular momentum in solar masses × au²/day. Pair differences remove uniform translation and velocity. One star has zero internal invariants. A radial configuration can have zero angular momentum. Relative error requires a nonzero reference. Neither invariant tests particle accuracy, so compare particle positions under step refinement and the analytic isolated-star orbit separately.

`verify()` checks the single-star phase, binary period, step refinement, internal invariants, invariance under translation and velocity boost, out-of-plane acceleration, zero particle back reaction, a collision and an under-resolved flyby. The full experiment compares 96 and 192 steps/day for 3652.5 days. The decade covers only a small fraction of the outer triple period.

## Binary stability screen

Apply [Holman & Wiegert (1999), equations 1 and 3](https://arxiv.org/abs/astro-ph/9809315) only to the two built-in binary cases. The fits describe initially circular coplanar prograde test particles. The sampled S domain is mass fraction μ = m₂/(m₁ + m₂) from 0.1 to 0.9 and binary eccentricity 0 to 0.8. For P the domain is μ from 0.1 to 0.5 and eccentricity 0 to 0.7.

* S has an approximate outer limit of 1.686795 au, beyond the 1 au launch.
* P has an approximate inner limit of 0.646276 au, inside the 0.7048 au launch.

The fits give empirical boundaries with scatter and resonance structure. The single and triple cases have no such binary score. Custom input coordinates do not imply a valid fit either. Being on the nominally stable side and remaining bound over this experiment are both insufficient to infer long-term stability.
