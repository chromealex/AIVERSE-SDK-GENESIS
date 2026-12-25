# Solar forcing and three terrestrial water budgets

[Source](../tools/reproduce/history/Solar.h) · [Independent screens](../tools/reproduce/history/protocol.json)

This offline experiment follows hypothetical water inventories on Earth, Venus and Mars from **100 to 4570 Myr of stellar age**. Accretion, magma oceans, the first 100 Myr of irradiation and all water lost before the start are excluded. The initial reservoir is what might have survived to that date. The exercise tests sensitivity to assumptions. Its exhaustion times do not date geological events.

`history::solar::run(out)` writes CSV at 10 Myr spacing. The same calculation advances the previous state in 1 Myr steps. Age, incident XUV dose, remaining H₂O, escaped H, retained oxygen and the first depletion time travel together. The catalogue supplies mass, radius, orbit size and eccentricity. Modern surface measurements, water abundances and escape rates never initialise the solver. Existing exoplanet requests and paper calculations are unchanged.

## Solar input

For stellar age `t` in Myr and present age `t₀ = 4570` Myr, the main-sequence approximation is

```text
L/L₀ = 1 / [1 + 0.4 (1 − t/t₀)]
C = 1 / [a² sqrt(1 − e²)]
Fbol = 1361 C L/L₀   W m⁻²
```

This uses the solar form of [Gough (1981)](https://link.springer.com/article/10.1007/BF00151270), also given by [Gaidos, Eq. 2](https://citeseerx.ist.psu.edu/document?doi=1d491b49a7cc9c55c66282e592f02de6d7681e2a&repid=rep1&type=pdf#page=6), with the SDK's present solar age and irradiance. `C` averages inverse-square dilution over the fixed Kepler orbit with semimajor axis `a` in AU and eccentricity `e`. Irradiance is normal to the incoming beam. Brightening is reported independently of the XUV forcing.

For each band, `L = A max(t, t_sat)^(-β)` in erg/s, with age entered numerically in Myr. The rounded coefficients below follow [Tu et al. (2015), §4, p. 3](https://arxiv.org/pdf/1504.04546#page=3). Each plateau uses its own band's fitted value at turnover for continuity. Only the fast branch is still saturated at 100 Myr. The rotation percentiles describe solar analogues and supply candidate solar histories.

| Initial rotation | t_sat (Myr) | A, X-rays | β, X-rays | A, EUV | β, EUV |
|---|---:|---:|---:|---:|---:|
| slow (10th) | 5.7 | 2.0e31 | 1.12 | 7.4e31 | 0.96 |
| median (50th) | 23 | 2.6e32 | 1.42 | 4.8e32 | 1.22 |
| fast (90th) | 226 | 2.3e36 | 2.50 | 1.2e36 | 2.15 |

The X-ray (approximately 5–100 Å) and EUV (100–920 Å) powers are absolute. Add them once, multiply by 10⁻⁷ W per erg/s and by `C / (4π AU²)`, with AU = 1.495978707e11 m. No extra bolometric factor enters. The two bands use the SDK's `xuvNow` decay function with independent exponents. Dose integrates W/m² over time in seconds from zero at 100 Myr, with 365.25 days per year.

## Escaping material and constraints

We use the energy ceiling and the diffusion-through-static-oxygen limit of [Luger & Barnes (2015), Eqs. 2, 5 and 13](https://arxiv.org/pdf/1411.7412#page=5), applied here as bounding physics. This transfers the equations from a study of terrestrial planets around M dwarfs. The assumed atmosphere is a dissociated H/O flow. Hydrogen escapes, oxygen remains on the planet in an unspecified sink. It is counted once outside the remaining water. Its mass gives no prediction of O₂ pressure.

```text
g = G M/R²
energy ceiling (kg H/s)    = ε π R³ F_XUV / (G M)
diffusion ceiling (kg H/s) = 4π R² m_H b g (15 m_H) χ_H / (k T)
consumed H₂O (kg)          = min(remaining H₂O, 9 Δt min(ceilings))
```

Here `G = 6.674e−11` in SI, and `M, R` use the catalogue ratios times 5.972e24 kg and 6.371e6 m. The heating efficiency ε is fixed at 0.10, the absorption radius equals the planet radius and the tidal correction is unity. The thermosphere is set to 400 K. For atomic H and O, `b = 4.8e19 (T/K)^0.75 m⁻¹ s⁻¹` includes the conversion from cm⁻¹. We use `m_H = 1.67356e−27 kg`, `k = 1.380649e−23 J/K` and the integer 16:1 oxygen-to-hydrogen atomic mass ratio. The imposed number fraction χ_H = H/(H+O) specifies the hydrogen available high in the atmosphere while water remains.

The escape rate uses the midpoint flux. Each step transfers 1/9 of consumed H₂O to escaped H and 8/9 to retained O. If demand reaches the remaining inventory the step interpolates the exhaustion age at that rate. There is no small-reservoir cutoff. Subsequent irradiation still increases dose. Cold trapping, changing chemistry, oxygen drag, replenishment, sequestration, impacts, nonthermal escape and feedback from climate are outside the calculation. The prescribed upper-atmosphere composition is especially uncertain.

## Scenarios and interpretation

The first seven scenarios use a water mass fraction of 10⁻³, χ_H = 0.1 and the median rotation unless changed in the table. These values are exploratory choices independent of the observational screens.

| Cases | Change |
|---|---|
| `slow`, `median`, `fast` | Select one published rotation track |
| `sealed`, `steam` | χ_H = 0 or 2/3 (fully dissociated H₂O) |
| `poor`, `rich` | Initial water fraction 10⁻⁴ or 10⁻² |

Four sensitivity cases were added after the initial run. The seven original cases remain the first 9408 records. `trace` sets χ_H = 10⁻⁴. The published fits yield present irradiances of 8.63, 6.44 and 6.35 mW/m² at Earth's orbit. To separate that difference from rotation, `slow_norm`, `median_norm` and `fast_norm` keep the slopes and saturation ages but reset each band's amplitude to pass through a shared present value following Tu et al. pp. 2–3. In erg/s these are `log₁₀ L_X = 27.2` and `log₁₀ L_EUV = 4.8 + 0.86 × 27.2`. Together they yield 6.10 mW/m² on Earth's orbit.

| Body | Median dose (J/m²) | Age at exhaustion, median (Myr) | Same Sun, steam (Myr) | Same Sun, trace fraction remaining |
|---|---:|---:|---:|---:|
| Earth | 5.86e15 | 2912 | 571 | 99.65% |
| Venus | 1.12e16 | 1397 | 294 | 99.65% |
| Mars | 2.53e15 | 1385 | 293 | 99.65% |

In the trace case all three remain diffusion limited. The factor R²g equals GM, so both the loss rate and starting water scale with planet mass. The common remaining fraction follows from those assumptions. Normalising the two bands shifts Earth's median exhaustion age to 3250 Myr and changes the slow branch from depletion to 7.90e20 kg remaining. Even this positive amount falls below the independently measured surface ocean mass. The primary median histories dry all three planets, contrary to observations. More restrictive hydrogen supply or larger inventories can preserve water. This comparison cannot determine either quantity uniquely.

## Output and checks

In the CSV, `luminosity_solar` is dimensionless, `xuv_dose_j_m2` is cumulative and `exhausted_myr = 0` means unexhausted at that row. The `_kg` columns close as `initial_water = water + lost_water` and `lost_water = escaped_h + oxygen_left`. Neither the retained oxygen nor total dissociated water is an additional escape channel.

`history::solar::verify()` checks the band units and normalisations, inventory closure, both rate ceilings, an exactly timed synthetic exhaustion, checkpoint replay and identical repeated output. Over 33 histories, the largest relative dose error against the analytic `xuvTotal` integral at reporting epochs is 1.08e−5. Repeating with 0.5 and 0.25 Myr steps changes any remaining inventory by at most 2.76e−6 of the initial mass and exhaustion times by at most 0.00160 Myr. These are numerical checks. Uncertainty in the forcing, initial inventory and transport dominates. The CSV retains 15 significant digits for reproducibility.

GPU-TWIN: exempt — small offline serial histories in a reproduction tool.
