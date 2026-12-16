# Young stars, cold traps and the water available for escape

[Experiment](../tools/reproduce/coupled/EarlyWater.h) · [Comparison protocol](../tools/reproduce/coupled/protocol.json) · [Earlier solar experiment](stellar-history.md)

The four bodies share a controlled atmospheric boundary. The Solar System cases use the catalogue masses, radii, semimajor axes and eccentricities of Earth, Venus and Mars. The fourth, `m_earth`, has Earth's mass and radius in a circular orbit at 0.0485 AU around a Proxima-like star (catalogue mass 0.1221 solar). Its irradiation follows the published approximation based on a 0.120 solar mass track. It is a hypothetical planet. The names identify the gravity and orbit used for each experiment. No present surface temperatures, water measurements or escape rates initialise the calculation.

The main question is how much early irradiation changes the result if atmospheric transport restricts the hydrogen supply. Every run starts with H₂O equal to 0.001 times the planet mass. The stellar age is in Myr. Accretion, magma oceans, disc shielding and the first 10 Myr are excluded. The initial water, dry gas, opacity and albedo are scenario choices. None of the following percentages reconstructs a planet's actual history.

| Run | Start (Myr) | Change from full |
|---|---:|---|
| full | 10 | All three escape limits active |
| late | 100 | Same initial reservoir at 100 Myr and zero dose, excluding ages 10–100 Myr |
| no_trap | 10 | Use surface vapour at the base of escape, keeping the cold trap as a diagnostic |
| no_photo_limit | 10 | Drop the photon cap, still reporting it |

## Measured contrasts

Fraction of initial H₂O lost by age 4570 Myr, in **percent**. Each column changes one condition.

| Body | full | late | no_trap | no_photo_limit |
|---|---:|---:|---:|---:|
| Earth | 0.16005 | 0.15922 | 4.6549 | 0.16005 |
| Venus | 7.3927 | 7.1661 | 10.2566 | 48.758 |
| Mars | 0.00011386 | 0.00011334 | 0.42871 | 0.00011386 |
| M-star analogue | 2.7423 | 0.057695 | 17.264 | 18.767 |

The M-star analogue loses **47.5 times** as much water in `full` as in `late`. It loses 1.60×10²⁰ kg between 10 and 100 Myr out of 1.64×10²⁰ kg over the whole run. That early interval supplies only 3.39×10¹⁵ of 4.55×10¹⁶ J/m² of incident XUV. The early hot column readily supplies vapour. Later, condensation restricts it. On the Earth orbit, about half the XUV dose arrives by 100 Myr, yet water loss increases only 0.52% relative to `late`. Removing the cold trap increases the loss by a factor of 29 on this orbit. Removing the photon cap alone leaves the Earth and Mars results unchanged. It strongly affects Venus and the M-star case.

**The Earth cold trap is too wet.** At 4570 Myr the simulated minimum is 80.75 ppmv (215.37 K, 18.04 kPa), about 23 times the 3.5 ppmv entry value from the [Lagrangian reconstruction](https://doi.org/10.1029/2004JD005516). A single global column and air parcels entering the stratosphere are different quantities. Even so, the discrepancy is large. At this epoch diffusion is limiting and the rate is nearly proportional to the small vapour fraction. The excess can therefore bias absolute H escape strongly upward. Applying that ratio to the integrated history would assume the same bias and limiting process at every age. No such correction is made. The controlled one-bar Venus and Mars atmospheres also differ greatly from those planets today. Keeping water in a total reservoir provides no evidence for a liquid ocean or a particular vapour abundance.

## Irradiation

The [BHAC15 stellar evolution calculation](https://doi.org/10.1051/0004-6361/201425481) supplies the early bolometric luminosity of a one solar mass star. In the [authors' table](https://perso.ens-lyon.fr/isabelle.baraffe/BHAC15dir/BHAC15_tracks%2Bstructure), select mass 1.000 and interpolate the fourth column (log₁₀ L/L☉) against the second (log₁₀ age in years) at the 19 ages in `solarLuminosity`. Round to five decimals and interpolate between those nodes in the same coordinates. From 50 to 100 Myr blend the resulting linear luminosity into the [Gough solar law](https://doi.org/10.1007/BF00151270) with weight (t−50)/50 on Gough. Across all 73 tabulated samples between 10 and 100 Myr the maximum relative luminosity discrepancy is 1.19% before the join and 4.07% including it. At and after 100 Myr the earlier experiment's solar law applies exactly.

For the Sun take the [Tu et al. median track](https://arxiv.org/pdf/1504.04546#page=3) of the [earlier experiment](stellar-history.md#solar-input) including the saturated plateau to 23 Myr. X-rays and EUV are absolute luminosities, independent of the bolometric interpolation. At 1 AU use [Ribas et al. (2005), Eq. 2](https://arxiv.org/pdf/astro-ph/0412253#page=6) for the Lyα line, 0.0192 × max(0.1, t/1000)⁻⁰·⁷² W/m². Holding the line fixed before 100 Myr is an extrapolation. Each solar irradiance includes the orbit average 1/(a²√(1−e²)) with a in AU.

For the M star take [Ribas et al. (2017), Table 9 and Eqs. 1–2](https://www.aanda.org/articles/aa/pdf/2017/07/aa30582-17.pdf#page=10) at the planet. Before 300 Myr set B = 57.38 t⁻⁰·⁷¹ and XUV = 16.81 t⁻⁰·⁷¹ W/m². From 300 Myr set B = 1 and XUV = 0.293 W/m². Keep the rounded fits and their small discontinuity. Bolometric irradiance is 877 B W/m². Assume the line scales as 0.130 B W/m². Only its present normalisation is measured. No additional orbital dilution applies. The XUV passbands differ slightly, approximately 0.5–92 nm for the Sun and 0.7–118 nm here. The stars also have different orbits and spectra, so cross-star differences cannot isolate stellar mass.

## Atmospheric supply

Each time step rebuilds a [GENESIS column](../src/ExoplanetColumn.h) with 1 bar dry N₂, Bond albedo A = 0.30, grey thermal optical depth τ = 1 and diffusivity D = 1.5. For absorbed flux F = (1−A) Fbol / 4, prescribe σTskin⁴ = F/2 and σTsurface⁴ = F(2+Dτ)/2. These boundary estimates use the transparent shortwave limit of [Robinson & Catling (2012), Eqs. 18–19](https://arxiv.org/pdf/1209.1833). Between them the SDK constructs a moist adiabat with a skin temperature floor. The approximation skips an iterative radiative–convective solution, changing opacity, clouds and feedback from retained oxygen. Its hot steam regime is particularly uncertain.

Surface vapour pressure cannot exceed gW/(4πR²) for remaining water mass W, or 77% of saturation. Saturation follows the SDK constant-latent-heat liquid law and [Murphy & Koop (2005), Eq. 7](https://doi.org/10.1256/qj.04.94) for ice between 110 and 273.16 K. The SDK lapse rate still uses its liquid approximation. At each of 40 layer centres cap the SDK humidity at saturation, convert partial pressure to mole fraction and carry the running minimum upwards. Condensed water returns to W. The trap is the first minimum including the surface. In a dry run the supply vanishes.

For upper H₂O mole fraction x, approximate the dissociated particle fraction by χH = 2x/(1+2x), counting each dry molecule once and each water molecule as two H and one O. Use the existing [energy and static oxygen diffusion ceilings](stellar-history.md#escaping-material-and-constraints) with this variable χH. The upper diffusion model treats oxygen as the background species even for a dilute water column above N₂. This is a transport proxy. A multicomponent upper atmosphere, oxygen escape, mantle exchange and resupply are absent.

The additional photolysis ceiling is 0.1 πR² mH FLyα / (hc/λ) in kg H/s with λ = 121.6 nm. Following the Lyα-only sensitivity case of [Ribas et al. (2016), Fig. 6](https://ntrs.nasa.gov/api/citations/20230001214/downloads/aa29576-16.pdf#page=9), assume one available H atom per useful photon and 10% useful photons. This bounds supply within that assumption. It omits spectral transfer, shielding and explicit recombination. The escape rate is the smallest of the enabled ceilings. Over Δt seconds the consumed water is min(W, 9 Δt × escape rate). Hydrogen accounts for 1/9 of consumption and retained oxygen for 8/9. Incident dose continues after exhaustion.

## Reproduction checks

`coupled::early::run(out)` writes 7276 data rows at 10 Myr spacing. The trap fraction is dimensionless, multiply by 10⁶ for ppmv. `photolysis_h_kg_s` is the available photon ceiling, `escape_h_kg_s` the instantaneous combined flux at the reported age. Both describe H mass. Dose integrates XUV over seconds (365.25 days per year). State carries the water, escaped H, retained oxygen, age, exhaustion time and dose. Stellar forcing is evaluated at step midpoints and inventory limits at step entry.

A uniform 1 Myr trial changed remaining water by up to 0.001162 of the initial inventory under refinement, driven by the M-star case without the photon limit. The final time steps are 1/32 Myr before 100 Myr, 1/4 Myr to 300 Myr and 1 Myr thereafter. `coupled::early::verify()` halves and quarters these steps. Over all reported epochs the maximum inventory difference is 3.63×10⁻⁵ of the initial mass. The maximum relative dose error against the analytic integrals is 6.73×10⁻⁷. The mass balance residual stays below 2.24×10⁻¹³ of initial mass. Checks also cover both controls, vertical humidity, depletion of a trace reservoir and identical repeated CSV output. These checks cover time integration and accounting. Vertical resolution and physical accuracy remain separate uncertainties.

GPU-TWIN: exempt — small prescribed offline histories in a reproduction tool.
