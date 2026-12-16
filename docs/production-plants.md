# Photon-limited primary production

[Calculation](../tools/reproduce/production/Plants.h) · [Experiment protocol](../tools/reproduce/production/protocol.json) · [S6 irradiance](absorption/scan.csv)

How much organic carbon could a prescribed algal layer supply if it received the S6 light? Each calculation represents an independent horizontal square metre at one depth. Zero depth means just under the interface. A deeper layer tests a different placement of the same hypothetical culture. **Never add yields from different depths.** That would reuse photons and ignore shading by the intervening biomass.

## Local light budget

Use the S6 PAR band (400–700 nm), 0.25 nm step and 32 angular nodes. Pass `passed_photons_m2_s` and `passed_upper_photons_m2_s` separately to `production::plants::evaluate`. These fluxes already account for the illumination geometry and the resolved losses through air and water. A zero lower endpoint can reflect missing spectral coverage. In particular S6 does not resolve visible O₂ absorption. The two endpoints bound the light calculation under its assumptions. They are not confidence limits.

One day here means 86400 local seconds. A distant clock, orbital period and any true light cycle play no role in this conversion. From the mean flux I in photons m⁻² s⁻¹ compute D = I × 86400 / Nₐ, in mol photons m⁻² day⁻¹, using the [SI Avogadro constant](https://www.bipm.org/en/si-base-units/mole). The illumination experiment concentrates the same D into a fraction f of the day at flux I/f, with zero incident flux during the rest. The two choices are f = 1 and 0.5. Both use a spatial mean. With a saturating response, production at the mean light can exceed spatially averaged production.

## Carbon and oxygen budgets

The assumed standing biomass B is 1 g C/m². The [López-Sandoval et al. (2014) culture study, Table 3](https://em.webs.uvigo.es/lopez-sandoval_et_al_2014.pdf#page=6) reports mean exponential-phase carbon-specific photosynthesis and respiration of 0.08 and 0.005 h⁻¹. We use these as nominal scales. The first comes from short ¹⁴C uptake measurements under laboratory illumination. Assigning it to the gross capacity and subtracting a full day of respiratory demand is a modelling choice. The actual gross rate, respiration in light and spectrum-dependent efficiency are uncertain.

The layer intercepts an assumed 25% of PAR with a weak-light yield of one carbon per ten intercepted photons. The ideal two-photosystem ceiling uses four electrons and two excitations per electron, or [eight photons per O₂](https://www.mbl.ku.dk/MKuhl/pages/PDF/Al%20Najjar%20et%20al%20suppl%202009.pdf#page=9). Assume one mole of O₂ per mole of C in both production and respiration. The [Jassby–Platt response](https://doi.org/10.4319/lo.1976.21.4.0540) integrates analytically for this imposed light schedule. A dimensionless factor n of 1 or 0.25 reduces capacity only, as a sensitivity to resource limitation.

```text
photon ceiling = 12 D / 8
weak-light production L = 12 D × 0.25 / 10
capacity K = B × 0.08 × 24 × n × f
gross production = K tanh(L/K)     (zero for K = 0)
respiration = B × 0.005 × 24
net production P = gross production − respiration
net O₂ = P × 32/12
```

All carbon fluxes are g C m⁻² day⁻¹. The signed O₂ flux is g O₂ m⁻² day⁻¹. Since tanh(x) ≤ min(x,1) for nonnegative x, the gross flux cannot exceed capacity or the photon budget, even after restricting the budget to intercepted photons. Increasing I increases gross production monotonically, so both S6 limits propagate in order. The model omits photoinhibition, UV damage, biological acclimation, temperature, actual nutrient supply and carbon transport. It describes a conditional production ceiling under those exclusions.

A prescribed 10-day turnover requires B/10 = 0.1 g C m⁻² day⁻¹ of replacement. The requirement holds even when production cannot meet it. Only max(P−B/10,0) is offered to consumers. The separate `sustainableGCm2` diagnostic is 10 × max(P,0) g C/m², the stock that this daily flow could replace if entirely reinvested. It is a turnover equivalent at the imposed production rate. It does not predict biomass after growth or provide additional food. Neither stock is added to a daily flow. At P < B/10 the prescribed layer cannot maintain itself under those conditions. Repeating a deficit in the oxygen budget assumes the same demand throughout and does not simulate decline of that layer.

## Checks and interpretation

In the `near` case without an atmosphere at zero depth, S6 supplies 5.7255×10¹⁹ photons m⁻² s⁻¹. The daily photon budget is identical in each row.

| Capacity factor | Light fraction | Net g C/m²/day | Available g C/m²/day | Net g O₂/m²/day |
|---:|---:|---:|---:|---:|
| 1 | 1 | 1.5262 | 1.4262 | 4.0700 |
| 1 | 0.5 | 0.8288 | 0.7288 | 2.2100 |
| 0.25 | 1 | 0.3600 | 0.2600 | 0.9599 |
| 0.25 | 0.5 | 0.1200 | 0.0200 | 0.3200 |

Under continuous light and full capacity, moving the culture to 100 m reduces the available flux to 0.2870 g C/m²/day. At zero depth with the mixed gas column, the range is 0–1.4094 g C/m²/day. The upper endpoint alone cannot establish positive production. Even in full darkness the imposed layer consumes 0.32 g O₂/m²/day.

`verify()` checks darkness, replacement shortfall, saturation, the one-mole photon conversion, monotonicity, oxygen and carbon balances and invalid inputs. Both numeric modes agreed on the 600 plant calculations (75 placements × 2 endpoints × 2 capacity factors × 2 schedules). Recomputing gross production with the exponential form of tanh and hourly photon accounting changed it by at most 4.45×10⁻¹⁶ g C/m²/day locally.

GPU-TWIN: exempt — small prescribed offline sensitivity grid.
