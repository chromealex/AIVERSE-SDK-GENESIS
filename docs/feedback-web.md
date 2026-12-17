# Science S9 · Connected patches and a changing food web

[`Web.h`](../tools/reproduce/feedback/Web.h) couples two equal-area water patches to [inherited traits](../tools/reproduce/feedback/Traits.h). Each patch can contain the same two founder lineages. Individuals, biomass and the number of occupied patches are distinct observables. A founder disappears globally only when both of its local stocks are zero. A recipient can be recolonized without creating a third lineage.

GPU-TWIN: exempt — optional offline reference calculation, outside the real-time engine.

## Migration and local loss

`migrate` exchanges live animal carbon once per model year. For each lineage with mean mobility m, the proposed departure is (0.02 + 0.08m) times its stock. Both proposals use the states **before either transfer**. Subtract emigrants from each patch and add the other patch's emigrants once. The common organic C/N/P ratio moves with the animals. Dissolved nutrients and water stay in their patches. Density transfers are valid directly because the areas are equal.

The [S8 local threshold](persistence-animals.md) is one animal equivalent per hypothetical hectare. Reject a departure that would leave the donor below threshold or send too small a group to establish on an empty patch. Rejected transfers stay with the donor. An accepted transfer carries its outstanding UV damage. Recipient damage is the carbon-weighted mean of the remaining residents and incoming animals. Local production, mortality and tissue oxidation counters remain local. The stock identity therefore includes cumulative immigration minus emigration. These terms cancel over both patches.

`toRight` and `toLeft` measure actual g C/m² moved. `flowRight` and `flowLeft` measure expected parental contributions among recruits through `traits::mix`. Reproductive assortment can limit the latter even when physical migration occurs. On an empty patch all ancestry comes from the donor, overwriting any stale trait frequencies. Without a source, migration cannot restore a globally lost founder. Local loss refers to a positive stock falling to zero. Recolonization refers to a zero stock receiving a viable transfer. An existing stock receiving immigrants is a distinct event.

The exchange fraction and settlement rule are explicit scenarios. [An experimental study of Daphnia metapopulations](https://doi.org/10.1098/rspb.2009.1153) found environment-dependent extinction risk, while [experiments on protist metapopulations](https://doi.org/10.1038/s41559-017-0271-y) show the importance of recolonization and synchrony. No benefit of migration is forced into the survival rule. Compare `no_migration` with `control` under the same forcing.

## Competing pathways and symbiosis

The [protocol](../tools/reproduce/feedback/protocol.json) and [sensitivity cases](../tools/reproduce/feedback/addendum.json) keep two possible carbon pathways per grazer. The inherited mean fraction d determines the effort devoted to detritus, with 1 − d devoted to algae. This permits evolving interaction strengths and vanishing flows when a resource, consumer or service is absent. The set of possible links is fixed. No new resource type or microbial lineage evolves.

For an animal stock B in g C/m², S8 maintenance rate r per day, temperature anomaly ΔT in K and local step h in days, request h r B × 1.83^(ΔT/10) grams of carbon equivalent per square metre for respiration. This sensitivity uses the cross-species mean Q₁₀ in [Clarke & Johnston (1999)](https://doi.org/10.1046/j.1365-2656.1999.00337.x) as a scenario. It does not resolve thermal acclimation or species-specific tolerance. The caller grants a common oxygen fraction q to the grazers and accounts for 32/12 grams of O₂ per gram of carbon oxidized.

For available algae A, detritus L and S8 mean UV damage D, intake capacity remains tied to baseline maintenance. Feeding capacity and respiration therefore have different temperature responses. Using the [S8 saturating response](persistence-animals.md),

```text
capacity = 4 h r B q (1 − D)
green demand = (1 − d) capacity A / (A + K)    K = 0.25 or 0.35 g C/m²
brown demand = d capacity L / (L + 0.20)
```

Sum simultaneous claims and ration each resource proportionally if demand exceeds its stock. Let a and l be the resulting consumptions by a given lineage. The `algae_only` control sets d = 0 throughout. The grazer gains 0.5a from algae.

The detrital link is a stylized digestive partnership. [Observations of microbial degradation in herbivorous fish](https://pubmed.ncbi.nlm.nih.gov/35907589/) motivate enhanced access to refractory carbon. S9 represents service with the existing reducer pool R. It does not model gut colonization, enzyme chemistry or anaerobic metabolism. The payment, costs and yields below are scenario assumptions.

For mean inherited contribution c, set service b = c R/(R + 0.02). Scale all service down together if the combined enzyme cost would exceed available reducer biomass. The `no_symbiosis` control sets b = 0 at the same potential diets. Per detrital intake l,

| Carbon transfer | g C/m² over the step |
|---|---:|
| Gross digestion | (0.20 + 0.30 b) l |
| Payment from digestion to reducers | 0.10 b l |
| Retained by grazer after payment | (0.20 + 0.20 b) l |
| Undigested return to detritus | (0.80 − 0.30 b) l |
| Reducer enzyme cost returned to detritus | 0.05 b l |

Gross digestion is a subtotal. Both partners pay a cost when service occurs. The assumed direct marginal returns are positive for both. The controls test the wider consequences of this imposed trade, including competition and resource depletion. They cannot establish spontaneous emergence or evolutionary stability of mutualism.

The grazers use retained carbon for maintenance, recruitment and tissue oxidation as in S8. `algaeC` and `detritusC` are withdrawals. `respiredC` goes to dissolved carbon and associated nutrients. `wasteC` already contains undigested matter, enzyme loss and dead animals. The reducer stock changes by `rewardC − enzymeC`. Birth and death fields are diagnostics. At step level,

```text
Σ B_start + algaeC + detritusC + enzymeC
    = Σ B_end + respiredC + wasteC + rewardC
```

## Fitness contributions

Let u, t and p denote mean UV, thermal and hypoxia buffering traits and H = clamp(ΔT/10, 0, 1). The daily loss hazard is

```text
1/365 + 0.002 D (1 − u/2) + 0.002 H (1 − t/2)
      + 0.2 (1 − q) (1 − p/2) + 0.0002 (u + t + p) + 0.0001 m
```

These coefficients prescribe trade-offs. Mobility incurs a local cost, while its potential benefit depends on which habitat receives migrants. Each migration samples the source profile without explicit sorting by individual mobility. The annual genetic update receives six summed local derivatives of log stock growth. The four hazard terms contribute −h times their derivatives. For diet and service, differentiate retained carbon at fixed resource abundance, allocation fractions and service capacity, then divide by the stock after feeding and respiration and before deaths. This is a local approximation at the population mean. It omits a rare variant's effect on communal rationing and the discontinuity at local extinction. There is no direct survival bonus for a historical extinction pattern.

## Separate controls

`web::verify()` tests an empty patch against an isolated twin. From 0.1 g C/m² of the small grazer with mean mobility 0.5, 0.006 g C/m² moves, 0.094 stays and the recolonized population inherits its donor's profile. The closed corridor transfers zero. Separate tests cover bidirectional damage conservation, absent founders, a subthreshold departure, zero oxygen, the temperature multiplier, resource and demographic budgets, missing partners and both network controls. A centred finite difference independently checks the signs and magnitudes of the diet and contribution derivatives. These checks isolate the mechanisms from any survival contrasts measured by the full experiment.
