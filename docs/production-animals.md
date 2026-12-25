# Science S7 · How many resting animals could a patch support?

[`Animals.h`](../tools/reproduce/production/Animals.h) estimates a **one-year maintenance ceiling** for identical hypothetical aquatic grazers. Each [protocol](../tools/reproduce/production/protocol.json) row represents an independent 1 m² patch with 1 m³ of well-mixed water and the irradiance at one selected depth. The depth labels are alternative light environments. Summing them would spend the same photons repeatedly. Fractional individuals per m² are densities that could be scaled to many identical patches. They give no evidence for the existence, persistence or reproduction of a population.

GPU-TWIN: exempt — optional offline reference calculation, outside the real-time engine.

## Food and respiration

Call `production::animals::evaluate(availableGCm2Day, sustainableGCm2, oxygenGO2m2Day, massG, backgroundGO2m2Day)` with the first three values from [the same primary-production calculation](../tools/reproduce/production/Plants.h). The model uses a local day of 86,400 seconds. Its year comprises 365 such days in the animal's frame, independent of the distant observer's clock, orbit and rotation.

Let P denote signed net algal production in g C/(m² day), after algal respiration. The imposed 1 g C/m² stand requires replacement at 0.1 g C/(m² day). Available production A = max(0, P − 0.1). The equivalent renewable stock S = 10 days × max(0,P) describes the alternative of investing all production in replacement. The grazer calculation reports `foodGCm2` = min(10 days × A, S). It divides that equivalent by ten days to recover a single daily food supply. The initial algal stock, replacement reserve and renewable equivalent supply no additional rations. A stand with insufficient replacement cannot sustain the prescribed turnover. In that case the repeated daily fluxes are conditional diagnostics only.

For wet mass M in grams, use the pooled post-larval teleost regression of [Clarke & Johnston (1999), Fig. 2 and accompanying text](https://doi.org/10.1046/j.1365-2656.1999.00337.x). Natural logarithms give ln(mmol O₂ per hour) = 0.80 ln M − 5.43. This is a resting, cross-species proxy with no explicit water-temperature adjustment. It omits locomotion, digestion costs, growth and reproduction.

```text
R = exp(0.80 ln M − 5.43) × 0.032 × 24    g O₂ per animal per day
Q = R × (12/32) / 0.5                      g C eaten per animal per day
foodLimitM2 = (foodGCm2 / 10 days) / Q
```

The conversion uses 0.032 g per mmol of O₂ and a carbohydrate equivalent of one mole O₂ consumed per mole C oxidized. The 50% carbon assimilation fraction is an explicit scenario assumption. [Feeding experiments with macroalgae](https://www.sciencedirect.com/science/article/pii/0022098185901066) show strong diet dependence. The model lets grazers access all surplus food and oxidize all assimilated C. Unassimilated carbon, uneaten surplus and biomass lost during turnover leave the active budget without local decomposition. Allowing microbial recycling of these losses would require a separate oxygen demand. There is no second subtraction of the oxidized carbon from the ration.

| Wet mass | R, g O₂/day | Q, g C/day |
|---:|---:|---:|
| 10 g | 0.0212394 | 0.0159295 |
| 100 g | 0.134012 | 0.100509 |

At fixed supply, increasing mass tenfold reduces the number ceiling by a factor of 10⁰·⁸ ≈ 6.31. Per-area respiratory demand at that ceiling is unchanged. The two masses are alternatives and cannot both use the same resources.

## Oxygen budget

Dissolved O₂ starts at I = 8 g/m² with a reserve L = 5 g/m². In this water volume these values equal 8 and 5 mg/L. The initial inventory and one-way loss above 8 mg/L are imposed boundaries. The [EPA dissolved oxygen guidance](https://www.epa.gov/national-aquatic-resource-surveys/indicators-dissolved-oxygen) motivates 5 mg/L as a stress screen. Species requirements vary. The gas columns in S6 affect light only. There is no calculation of solubility, atmospheric O₂ replenishment, gas-exchange kinetics or transport between patches.

Net oxygen production G = P × 32/12 already includes plant respiration and can be negative. The independent background demand B is either zero or 0.37 g O₂/(m² day). The latter represents oxidation of reduced substances from an older sediment reservoir, using the mean oxygen-equivalent flux in [Müller et al. (2012), Table 2](https://doi.org/10.1021/es301422r). The magnitude also lies within observed sediment demands reported by [Perner et al. (2025)](https://doi.org/10.1002/rra.70011). These freshwater observations motivate a sensitivity case only. The assumed demand is independent of contemporary algal production and is held constant even as oxygen runs out. The model records unmet demand rather than permitting a negative physical stock.

```text
D = 365 local days
oxygenLimitM2 = max(0, G − B + (I − L)/D) / R
N = densityM2 = min(foodLimitM2, oxygenLimitM2)
consumedGCm2Day = N Q
oxygenUsedGO2m2Day = N R
balanceGO2m2Day = G − B − N R
raw = I + D × balanceGO2m2Day
endGO2m2 = clamp(raw, 0, I)
ventedGO2m2 = max(0, raw − I)
deficitGO2m2 = max(0, L − raw)
```

The same maintenance reaction sets the ration and O₂ demand. Consequently N Q × 0.5 = N R × 12/32. The oxygen ledger charges respiration exactly once. `deficitGO2m2` includes the gap to the reserve and any unmet demand after exhaustion. The unpaid part is max(0, deficitGO2m2 − L), so raw + unpaid = endGO2m2 + ventedGO2m2. If the reserve is already infeasible without animals, density is zero and a positive deficit remains.

Only the initial 3 g/m² above the reserve can subsidize this year. Repeating the calculation with a fresh inventory each year would implicitly import oxygen. **A positive daily mean does not exclude nighttime hypoxia.** The light schedule changes integrated production, but this ledger cannot resolve the overnight minimum, loss of a daytime surplus before night, or oxygen gradients. Actual support can be lower even when the annual balance passes.

## Diagnostic checks

`verify()` exercises both limiting cases with a synthetic P = 0.15 g C/(m² day), hence A = 0.05 and G = 0.4. At 10 g, B = 0 allows 3.139 individuals/m² and food binds. With B = 0.37 the oxygen ceiling binds at 1.799 individuals/m², ending exactly at the reserve. This constructed example tests a change of constraint independently of the S6 irradiance grid. Additional checks cover negative net production, no available food despite positive oxygen, mass scaling, consumption, venting and the oxygen shortfall after exhaustion.
