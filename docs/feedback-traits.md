# Inherited consumer traits and the isolation test

[Calculation](../tools/reproduce/feedback/Traits.h) · [Study design](../tools/reproduce/feedback/protocol.json) · [Isolation protocol and sensitivity](../tools/reproduce/feedback/addendum.json)

Can two patches of one lineage become reproductively isolated under contrasting selection? The diagnostic requires **both** low compatibility on contact and little effective transmission between occupied patches. A physical barrier alone cannot satisfy it. S9 follows two original consumer lineages. An isolated pair is a reversible candidate for divergence within one founder. It never inflates the founder count used for the extinction comparisons.

## One inherited distribution per occupied patch and founder

The 64 profiles combine six binary characters. The first three buffer UV damage, warm conditions and low oxygen. The others describe preference for detritus, investment in microbial services and propensity to move. A local trait value is the frequency-weighted fraction of profiles carrying that character. Frequencies are deterministic and continuous. There are no individuals, finite-population sampling, molecular sequences or new founder IDs.

Both patches begin with the same distributions. The six initial characters are independent. Founder 0 starts with hypoxia buffering and detritivory each at 0.2. Founder 1 starts with both at 0.8. All other frequencies are 0.5. The size swap exchanges the two profiles between 10 g and 100 g consumers. The diet reversal changes only the initial diet frequency. Parentage stays fixed through selection and movement. A local absence can end through recolonisation from the partner patch. A founder disappears globally only if neither patch contains its biomass. A saved frequency vector for an empty patch carries no animals and cannot qualify for isolation.

The contrast in physiological buffering is a proxy for the [end-Permian comparison of Clapham & Payne (2011)](https://doi.org/10.1130/G32230.1). Diet flexibility is motivated by [evidence on end-Cretaceous energy pathways](https://doi.org/10.1038/s41586-026-10541-4). The two linked starting characters, tiny number of lineages and simplified stressors prevent direct inference about fossil extinction rates or causes.

## Selection, costs and inheritance

The [food web](../tools/reproduce/feedback/Web.h) computes a vector of marginal log fitness effects at each step. For normalised UV damage D, warm anomaly H = clamp(ΔT/10 K, 0, 1), and satisfied respiratory fraction q, the three survival effects per local day are

```text
UV         0.001 D       − 0.0002
heat       0.001 H       − 0.0002
hypoxia    0.1 (1 − q)   − 0.0002
```

Each character thus incurs a cost even without stress. Movement costs 0.0001/day. The diet and service terms use marginal food gains at the prevailing competitive shares. The selection coefficients are local approximations. S9 does not award fitness for matching a historical outcome.

Over 365 local days the effects accumulate into a vector s. For profile x and starting frequency p(x), relative recruitment is proportional to p(x) exp(s·x). Subtracting the highest occupied log fitness before exponentiation preserves ratios. The update redistributes frequencies only. Mortality and assimilation already affect biomass in the ecological calculation. Each character then independently reverses with probability 0.001. The `fixed_traits` control skips both annual selection and mutation. This assumes one inheritance update per model year irrespective of the demographic turnover of each cohort.

## Contact, transmission and the barrier

The matching rule draws on the ecological assortment models of [Dieckmann & Doebeli (1999)](https://personal.math.ubc.ca/~doebeli/reprints/DieckmannDoebeli1999.pdf#page=4). The contrasting and common selection controls follow the logic of [Rundle et al. (2000)](https://pubmed.ncbi.nlm.nih.gov/10634785/). The kernel, thresholds and matching of all six traits are model assumptions. The characters under selection also serve as mate cues, which can facilitate isolation.

For two profiles i and j, let Kᵢⱼ = 0.25ᵈ where d counts differing characters. This is a Gaussian in squared distance for binary profiles. The random-mating control sets every Kᵢⱼ to one. The six independent factors let the code apply K without storing a dense matrix.

For resident frequencies p and a snapshot of donor frequencies q, let m be incoming biomass divided by retained plus incoming biomass. A fraction m of local recruits encounter a potential migrant parent. On acceptance the recruit inherits either parent's entire profile with equal probability. Otherwise the resident profile remains. There is no recombination. The expected immigrant share g and updated resident frequencies are

```text
g   = 0.5 m pᵀ K q
p'ᵢ = pᵢ [1 − 0.5 m (K q)ᵢ] + 0.5 m qᵢ (K p)ᵢ
```

Both directions use pre-transfer snapshots. Carbon moves in the food web independently of mating. With no residents and positive immigration, the new patch copies the donor distribution and g = 1. This resets the isolation test. With no immigration g = 0.

After exchange, compare updated frequencies u and v. Relative compatibility is (uᵀ K v) / √[(uᵀ K u)(vᵀ K v)]. This is one for identical distributions, even if a diverse population has low absolute acceptance. For **20 consecutive annual observations**, both populations must be present, relative compatibility must be at most 0.10, and the larger directional g must be at most 0.005. Any failure resets the count and removes the flag. The diagnostic applies no new forced barrier once flagged.

## Controlled checks

For 100 synthetic generations start both patches from founder 0, set the three stress coefficients to +0.4 each on the left and either +0.4 or −0.4 each on the right, and set other coefficients to zero. Use 5% incoming biomass in each direction every generation. These deliberate contrasts test the algorithm separately from the S9 environmental runs.

| Selection | Matching | Final relative compatibility | Final immigrant share | Consecutive qualifying generations |
|---|---|---:|---:|---:|
| Same | Random | 1 | 0.025 | 0 |
| Same | Assortative | 1 | 0.006892 | 0 |
| Opposite | Random | 1 | 0.025 | 0 |
| Opposite | Assortative | 0.017054 | 0.000116 | 95 |

Both numeric modes reproduced the table. Direct summation of all 4096 pairs per annual comparison differed from the factored immigrant share by less than 1.3×10⁻¹⁵. `verify()` also checks selection odds, mutation from a single profile, normalisation, identity preservation, recolonisation, the exact 20-year threshold and loss of the barrier. A positive control demonstrates that the mechanism can produce an isolation signal under imposed contrasts. It cannot demonstrate historical speciation.
