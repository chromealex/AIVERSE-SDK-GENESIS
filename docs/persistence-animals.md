# Science S8 · UV stress, competition and demographic turnover

[`Animals.h`](../tools/reproduce/persistence/Animals.h) evolves two hypothetical grazers in a [homogeneous patch](../tools/reproduce/persistence/protocol.json). The animals share the same light exposure, algae and dissolved oxygen. Each stock is a density in g C/m², and each transfer is in g C/m² **over the step**. The common carbon, nitrogen, phosphorus and oxygen ledgers belong to the cycle integrator. A local day is 86,400 seconds. A model generation is a reporting interval of 365 local days.

GPU-TWIN: exempt — optional offline reference calculation, outside the real-time engine.

## Stress and repair

Use the S6 UVA (315–400 nm) and UVB (280–315 nm) irradiances in W/m² at the patch. During a half-day light interval use twice the daily mean, with zero at night. A separate control blocks these bands while preserving PAR. The experiment adds the two UV bands with equal energy weights. **This is a conditional stress index.** It has no biological action spectrum, DNA dose calibration or ionizing-radiation model. UVC and the unresolved extreme shortwave flux are excluded. The index cannot establish radiation safety, particularly for the Miller spectrum.

[`stress`](../tools/reproduce/persistence/Animals.h) is called once per step before production. Damage D ranges from 0 to 1. For constant irradiance U = UVA + UVB during a step of duration h in days,

```text
dD/dt = k (1 − D) − r D
k = sensitivity × U / (100 W/m²) per day
E = k / (k + r)     z = (k + r) h
D_end = E + (D_start − E) exp(−z)
D_mean = E + (D_start − E) (1 − exp(−z)) / z
```

| Stock | Sensitivity | Repair r per day | Effect |
|---|---:|---:|---|
| Algae | 1 | 1 | Multiply gross production by 1 − D_mean |
| 10 g grazer | 0.6 | 0.5 | Multiply intake by 1 − D_mean and add mortality |
| 100 g grazer | 0.4 | 0.5 | Same rule with lower sensitivity |

This first-order form follows the damage and recovery balance discussed by [Neale et al. (2001), Fig. 1 and eq. 8](https://rchn.biologiachile.cl/pdfs/2001/2/Neale_et_al_2001.pdf#page=5). [UVB experiments on trout larvae](https://doi.org/10.1039/b807469k) illustrate the importance of exposure and repair conditions. All S8 sensitivities and rates are prescribed scenario choices. The same equations apply at night, so damage relaxes gradually even without light. Specific photoreactivation pathways, developmental stages and taxon-specific responses are omitted. Each cohort shares a single damage state, including new recruits. Only living stocks participate. A lost cohort retains its last endpoint value in memory and has no subsequent metabolic effect.

## Competing claims and respiration

The two classes have wet masses of 10 and 100 g. We assume 10% of wet mass is carbon, giving 1 and 10 g C per animal equivalent. [Ikeda, McKinnon & Doherty (2011)](https://doi.org/10.3354/meps09230) measured water contents of 66.0–81.4% of wet mass and carbon contents of 36.2–44.4% of dry mass in much smaller teleosts. This motivates the scale only. The common C/N/P ratio is imposed across compartments.

For each class i with stock Bᵢ, reuse the [S7 resting regression](production-animals.md) of [Clarke & Johnston (1999)](https://doi.org/10.1046/j.1365-2656.1999.00337.x). Multiply its g O₂ per animal per day by 12/32, then divide by carbon per animal. This gives maintenance mᵢ ≈ 0.007965 and 0.005025 per local day. S8 uses the respiration rate and 50% assimilation from S7. The S7 ceiling and its annual oxygen subsidy do not enter the dynamic ledger.

1. `oxygenRequest` requests h Σ mᵢ Bᵢ in grams of carbon equivalent per square metre. After allocation among oxygen users, the grazers receive the common fraction q of this request, between zero and one. Their actual oxidation is Rᵢ = h q mᵢ Bᵢ.
2. With A g C/m² available algae, both cohorts make simultaneous claims Fᵢ = 4 Rᵢ (1 − D_mean,ᵢ) A/(A + Kᵢ). This uses a [Holling type II functional response](https://doi.org/10.4039/Ent91385-7). The factor 4 and half-saturation values Kᵢ = 0.25 and 0.35 g C/m² are assumptions. If total claims exceed A, scale every claim by A/Σ Fᵢ. Denote the resulting intake by Jᵢ. Oxygen limitation reduces both foraging and respiration.
3. Half of Jᵢ goes directly to detritus. Of the assimilated half, maintenance has priority. Positive surplus Yᵢ = Jᵢ/2 − Rᵢ recruits new body carbon immediately. Negative surplus draws −Yᵢ from living tissue, recorded as `catabolized`. That tissue is included in Rᵢ and cannot also become detritus.
4. Apply mortality to Bᵢ + Yᵢ using the loss fraction 1 − exp(−h λᵢ), with λᵢ = 1/365 + 0.002 D_mean,ᵢ + 0.2 (1 − q) per day. These phenomenological terms represent baseline loss, UV stress and oxygen starvation. Dead tissue goes to detritus. The oxygen ledger pays only for actual respiration.

`advance` returns the transfers. The integrator subtracts consumedC from algae, puts respiredC in dissolved nutrients, spends respiredC × 32/12 in O₂ and adds detritusC to detritus. Birth and death fields are diagnostics. Reapplying them would duplicate carbon. At every ordinary step and pulse,

```text
Σ B_start + consumedC = Σ B_end + respiredC + detritusC
Bᵢ(t) = Bᵢ(0) + bornᵢ − diedᵢ − catabolizedᵢ
```

## Replacement, loss and recovery

`turnovers[i]` accumulates Σ max(0,Yᵢ)/Bᵢ,start while parents exist. This counts reproductive output in units of the contemporaneous parental stock. A value of 1 corresponds to biomass equivalent to one replacement, even if subsequent mortality removes it. Cumulative `born` divided by carbon per animal gives recruited individual equivalents per m². These diagnostics distinguish elapsed years from actual recruitment. The model omits maturation delays, pedigrees, sex, mutation, size changes and immigration. A turnover does not prove a genealogical generation or evolution.

The pulse after model year 1000 transfers 90% of surviving animal and algal stocks to detritus. `shock` handles only the animal part. This is a mass mortality event. Local disappearance is a separate threshold. For a density represented on a hypothetical hectare, less than one animal equivalent means less than 0.0001 g C/m² for the small grazer or 0.001 g C/m² for the large grazer. At that threshold the whole remainder is transferred to detritus and the local population stays at zero. The hectare is a convention for interpreting fractional densities. All budgets remain per m². A population absent from the outset has not gone extinct, and a local loss says nothing about global species extinction.

`verify()` checks exact UV subdivision, repair in darkness, inhibition of recruitment, shared versus separate feeding, starvation, oxygen limitation and both carbon identities. In a separate positive control the small cohort recovers above its initial stock within four model years after 90% mortality when given 1 g C/m² of algae **every step**, sufficient oxygen and zero UV. A subthreshold remnant stays extinct even under those conditions. This artificial feeding check isolates the recovery mechanism. Only the coupled experiment tests whether its own resources can sustain recovery.
