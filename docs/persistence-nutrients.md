# Element budgets and aerobic recycling

[Reservoirs and transfers](../tools/reproduce/persistence/Nutrients.h) · [S8 protocol](../tools/reproduce/persistence/protocol.json)

The experiment uses one square metre containing one cubic metre of water. Its carbon, nitrogen and phosphorus stay inside that patch. Only oxygen has an external exchange term in the integrated model. Time steps are measured in local days of 86400 seconds. The calculations explore consequences of prescribed flux laws. They give no evidence that one fixed elemental composition applies to real algae, animals, decomposers and dead material.

## Inventories

All organic pools carry the same assumed Redfield molar ratio, 106 C to 16 N to 1 P. [Martiny et al. (2014)](https://pmc.ncbi.nlm.nih.gov/articles/PMC4421931/) document substantial variation in marine particulate matter. Using a common composition makes transfers and their consequences explicit. With rounded atomic masses 12, 14 and 31 g/mol, define n = 224/1272 g N per g C and p = 31/1272 g P per g C.

| Pool | Initial amount per m² | Representation |
|---|---:|---|
| Dissolved inorganic carbon | 24 g C | 2 mmol C/L |
| Dissolved inorganic nitrogen | 0.14 g N | 10 µmol N/L |
| Dissolved inorganic phosphorus | 0.031 g P | 1 µmol P/L |
| Detritus D | 0.2 g C | Dead and unassimilated organic material |
| Decomposers B | 0.02 g C | Living biomass |

Algae and both consumer populations are tracked outside this module. For the total organic carbon W, sum their current carbon, D and B exactly once. The inventories to conserve are Cᵢ + W, Nᵢ + nW and Pᵢ + pW, where subscript i denotes the respective dissolved reservoirs. S8 contains no sediment burial, nitrogen fixation, denitrification, dissolved organic intermediate, carbonate buffering or net nutrient import. Nitrogen and phosphorus are element masses, with no explicit ionic forms. Trace nutrients are absent.

## Resource limitation

Given the gross carbon request G for a step, `fix` withdraws exactly F = min(G, Cᵢ, Nᵢ/n, Pᵢ/p) and the corresponding nF and pF. The integrator adds F to algae and credits photosynthetic oxygen only on F. This is a hard supply limit with immediate access to the well-mixed pools. It omits nutrient transport kinetics and internal quotas. At the initial conditions a single large request without recycling is limited to 0.795 g C by nitrogen. With initial dissolved N reduced tenfold that value becomes 0.0795 g C. With dissolved P alone reduced tenfold it becomes 0.1272 g C, limited by phosphorus. These are one-time capacities before replenishment.

Respiration transfers carbon from the donor to dissolved inorganic carbon and releases N and P in the same proportions. Losses through death or unassimilated food enter D instead. A death transfers material without an instant oxygen charge. Processing it later creates oxygen demand.

## Decomposers

Potential detrital uptake per unit B follows a saturating response D/(K+D), adapted from [Monod (1949), Eq. 2](https://garcialab.berkeley.edu/courses/papers/Monod1949.pdf#page=13). The half-saturation stock K = 0.2 g C/m², maximum specific processing rate v = 1/day, maintenance rate 0.02/day and mortality rate 0.03/day are illustrative assumptions. The slow scenario multiplies v by 0.2. The assumed substrate yield Y = 0.2 is motivated by the mean growth efficiency in [Reinthaler & Herndl (2005)](https://doi.org/10.3354/ame039007). Their measurements concern natural dissolved organic matter in the southern North Sea. The effective efficiency in this calculation is lower when maintenance is included.

For step duration h, define q(k) = kh/(1+kh), a first-order sink fraction that stays in [0,1] even for large steps. Rates use the starting stocks. Write s for the processing multiplier and f for the common fraction of respiratory demand satisfied by oxygen.

```text
U = D q(s v B/(K+D))                  potential uptake
M = B q(0.02)                         potential maintenance
R = f [(1−Y) U + M]                   realised respiration, g C/m²
L = (B − f M) q(0.03)                 mortality

D' = D − f U + L
B' = B − f M − L + Y f U
Cᵢ' = Cᵢ + R
Nᵢ' = Nᵢ + nR
Pᵢ' = Pᵢ + pR
```

`demand` returns the unscaled carbon-equivalent respiratory request. The integrator shares oxygen with the other organisms, then calls `recycle` on the same initial D and B with the same h and s. The external oxygen charge is 32R/12 g O₂/m², counted once. Both uptake and maintenance stop at zero oxygen. Mortality continues, returning organic material to D. New biomass and dead material from this update cannot be processed again within that call. Anaerobic recycling, energy storage and alternative electron acceptors are excluded.

## Checks and limitations

`verify()` isolates C, N and P scarcity, mineral return, absent decomposers, zero and partial oxygen supply, and slower processing. In the closed dark test an additional 1 g C enters detritus and 0.1 g O₂ can mineralise just 0.0375 g C. Once the oxygen runs out the remaining organic material stays in the patch. The test checks all three element inventories every step.

In a separate dark reference case with only the table's initial stocks and 8 g O₂ per m², 365 days at h = 0.25 mineralised 0.212872 g C/m² normally and 0.061967 at one fifth speed. At h = 0.125 the respective values were 0.212872 and 0.061624. These are isolated module checks.

A longer arithmetic stress test started with 1 g C/m² of algae and no consumers, unlimited oxygen, and the default, low-N and low-P inventories. At each step algae requested 0.6 times their mass per day for the first half of each day, zero otherwise. After fixation and recycling, respiration and mortality removed 0.12 and 0.10 times the updated algal mass per day. Across 2000 × 365 days at both protocol step sizes the largest absolute elemental residual was below 5.19×10⁻⁹ g/m². Despite that closure, final default detritus was 0.1120 versus 0.0894 g C/m², sensitive to the step. The integrated model's own convergence checks are therefore essential. Conservation alone cannot establish time resolution.

GPU-TWIN: exempt — offline reference equations for a small set of homogeneous patches.
