# Science S14. Gas exchange and the biological carbon pump

[Layers.h](../tools/reproduce/refugia/Layers.h) is an offline ecological
reference, exempt from the engine GPU twin requirement.
The [column protocol](../tools/reproduce/refugia/protocol-ocean.json)
fixes the physics and numerical checks before use. The [study protocol](../tools/reproduce/refugia/protocol.json)
defines the forcing, refuge cases, biological controls and scoring.

## Two reservoirs in every column

Each S12 cell has a 50 m upper layer and a 450 m lower layer. Over one
square metre a tracer in g/m³ has inventories in g/m² equal to concentration
times thickness. Dissolved inorganic carbon (DIC) in mol/kg uses a density
of 1025 kg/m³ and 12 g C/mol. The upper temperature and gas saturation come
from the [S12 climate](geologic-climate.md). The lower layer starts 8 K
cooler with a 0 °C floor. Its temperature relaxes to that offset from
the evolving upper temperature over the lower renewal time. The offset
represents external stratification. The column has no independent heat
budget and cannot reconstruct deep water formation.

The exchange velocity w is 25 m/yr times the mixing multiplier and
(1 + 4v), where v is the local ventilation mask. Each tracer moves at
w times the concentration contrast with equal and opposite fluxes on
the two sides. The lower renewal time is 18 years at v = 0 and 3.6 at
v = 1 for nominal mixing. This is a prescribed effective renewal rate.
For perspective, w times a 250 m separation would correspond to about
2 × 10⁻⁴ m²/s for pure diffusion at v = 0. That exceeds the order of
10⁻⁵ m²/s for an open midlatitude thermocline discussed by
[Banyte et al. (2012)](https://doi.org/10.1029/2011JC007762).
The exchange parameter includes unresolved ventilation. Synthetic
corridors cannot establish the true location or strength of upwelling.

## Air–water boundary

For each gas, transfer velocity follows [Wanninkhof (2014), Table 1](https://doi.org/10.4319/lom.2014.12.351)
at salinity 35. The model uses the gas-specific Schmidt polynomial at
the upper water temperature. With RMS wind U = 5 m/s, a scenario choice,

```
k = 0.251 U² (Sc/660)^(-1/2)               cm/h
gas O₂ = k_O₂ Δt (O_sat − O_upper)          g O₂/m²
gas C  = k_CO₂ Δt 1025 × 12 (K₀ pCO₂ − [CO₂*]_upper)   g C/m²
```

The last two equations use k converted to m per Julian year, including
the transfer multiplier. Positive flux enters the water. Dissolved oxygen
in mg/L equals g/m³. Incoming saturation incorporates the S10 oxygen
fraction and the S12 atmospheric mass correction. For CO₂ the imposed
ppm is converted to a partial pressure at one atmosphere. The forcing
atmosphere remains an external reservoir. Neither exchange alters the
S13 atmospheric carbon pulse. There is no second application of its
emissions or temperature forcing.

The C gradient depends on **dissolved CO₂**, not total DIC. At each step
the solver obtains it from the evolving DIC and the fixed carbonate
alkalinity of 0.0022 mol/kg. The [S13 assumptions](crises-ocean.md)
carry over, including nominal calcium, carbonate-only buffering,
5–35 °C carbonate fits, aragonite saturation and the sulfide stress curve.
Deep pressure effects, variable alkalinity, explicit sulfide outgassing
and dissolved sulfate depletion are absent.

## Organic matter and sediment

The export rate is exactly the same current-block 20% of algal surplus
used by the web, after the replacement reserve. The pump treats this as
net community export. Remaining local production and its consumption
are outside this ledger. Export F in g C/m² over the block removes F
from upper DIC and adds (32/12) F of oxygen there. At depth, degradation
returns the same carbon and consumes the corresponding oxygen equivalents.
There is no lag in which the ocean receives the previous rate over a
different interval. Particle travel time within the interval is unresolved.

The fraction reaching the bed is (500/100)^−0.858, about 25.1%, based on
the open-ocean particle flux relation of [Martin et al. (1987)](https://www.whoi.edu/cms/files/MartinKnauerKarl_CarbonVertex_DSR1987_52929.pdf#page=4).
This identifies the model export with flux at the nominal 100 m reference.
No additional attenuation is imposed between 50 and 100 m. Regional
variation in export depth and attenuation is substantial, as discussed
by [Buesseler & Boyd (2009)](https://cafethorium.whoi.edu/wp-content/uploads/sites/9/2019/08/Buesseler-and-Boyd-Shedding-Light-L_O-544-2009-1210-1232.pdf).

The remainder degrades in lower water. Material reaching the bed enters
an active pool P in g C/m². For constant deposition rate d, the exact
solution is P₁ = 10d + (P₀ − 10d) exp(−Δt/10). Of the processed amount
d Δt − (P₁ − P₀), 10% enters permanent burial B and 90% returns to lower
water. Both the ten-year turnover and the 10% fraction are hypotheses.
Exposure to oxygen affects real preservation, as demonstrated by
[Hartnett et al. (1998)](https://doi.org/10.1038/35351). S14 does not
resolve that feedback. Activated sediment stocks carry over after
preconditioning. Burial accumulated before the event must be subtracted
when reporting event-only totals.

## Conservation and numerical method

The signed oxygen-equivalent tracer R = O₂ − 2S represents immediate
oxidation of reduced sulfur, with S in mg **S**/L. Recover dissolved
O₂ as max(R, 0) and total sulfide as max(−R/2, 0). Transfer at the surface
sees actual O₂. Oxygen debt is carried even when oxygen itself is zero.
Over a complete step, with G the carbon recycled in the lower layer
including sediment returns, the identities per square metre are

```
Δ(P + B) = F − G
Δ(upper DIC + lower DIC + P + B) = gas C
Δ(upper R + lower R) = gas O₂ + (32/12)(F − G)
```

Here all water terms are thickness-integrated masses. Gas, pump and
burial outputs report means across 256 cells for the last block.
Residuals report the largest per-column absolute discrepancy divided
by absolute gas exchange plus F + G in the corresponding mass units,
with a floor of 1 g/m².

Vertical exchange and gas transfer use backward Euler. Substituting
the lower concentration into the upper equation adds a fraction
w Δt/(450 + w Δt) of the lower inventory to the upper solve. For carbon,
the result has the form V DIC(H) + k Δt CO₂(H) = inventory. Substituting
the carbonate-only speciation leaves a quadratic in hydrogen ion
concentration H with a unique positive root. The oxygen solve is linear
on either side of zero. Large blocks resolve equilibrated endpoints,
so rapid excursions within these blocks can be missed. The model
requires sufficient upper carbon to support prescribed export.

## Background before perturbation

The control below used S11 solar annual means at 192 steps/day, S12
transport 0.75, albedo 0.30 and a 10,000-year equilibration step in
each model. S14 ventilation has a shifted corridor in each row where
(column − floor(row/2)) mod 4 = 0. Counts refer to 256 **water columns**.
The biological requirement for surviving reference populations is a
separate test in the joint experiment.

| Age (Ma) | Upper O₂ mg/L | Lower O₂ mg/L | Lower anoxic cells | Lower anoxic at 0.5× / 2× mixing |
|---:|---:|---:|---:|---:|
| 56 | 7.889 | 3.404 | 0 | 192 / 0 |
| 66 | 7.850 | 3.366 | 0 | 192 / 0 |
| 183 | 6.151 | 1.824 | 88 | 192 / 0 |

All surface cells were oxygenated. A separate numerical control with
straight stripes (column mod 4 = 0) gave 92 anoxic lower cells at 183 Ma,
versus 88 for the shifted mask. Initial export was 54.0103 g C/m²/yr.
The maximal normalized residuals across the shifted-mask backgrounds
were below 1.1 × 10⁻¹⁵ for carbon and 3.5 × 10⁻¹⁵ for oxygen equivalents.
These are model controls and provide no validation of ancient O₂ profiles.

The runner invokes `ocean::verify()`. Checks include closed and separated
reservoirs, both gas directions, tracer budgets, anoxic debt and recovery,
deposition, burial, repeatability and time refinement. In a separate
25 °C column starting at 8 mg/L and 280 ppm with export 54 g C/m²/yr,
24, 48, 96 and 192 steps over one year gave lower O₂ of 7.773992,
7.773870, 7.773809 and 7.773778 mg/L. The embedded refinement test uses
20 °C and also checks surface DIC convergence.
