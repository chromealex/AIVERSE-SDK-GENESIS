# Mineral exchange in one liquid parcel

## Protocol fixed before execution

Test synthetic liquid cases only. Include every test below regardless of outcome.
No parameter choice from pH residuals, nutrient surveys or biology.

* Recover the three measured Fe partition slopes and the opal solubility curve at
  the reference composition (relative error below 1e-12).
* More Si or higher pH weakens Fe scavenging in the selected model. Loss of
  oxide releases retained P. Al uptake must be site-limited. Changing the
  conditional Ca-P saturation threshold reverses the direction of exchange.
* Pressure and temperature increase saturation concentration in separate tests.
  Verify changes with salinity and pH. Excess Si precipitates, undersaturated
  fluid dissolves opal, no exchange crosses saturation in the isolated process.
* No overdrafts, no Fe or O2 debits and element residual below 1e-12 mol in
  each synthetic case including a long step. Dry and nonphysical inputs must
  fail before transfers. A disabled process must move nothing.
* These tests exercise signs and budgets. They cannot establish field accuracy.

## Results and scope

The first five-test run caught a zero transfer request when Ca-P was
undersaturated but its solid pool was empty. Empty donors now skip the
callback. All five tests pass with the original criteria and forcings.
Run `python3 -B test_minerals.py` from this directory. The long step is
a positivity stress test. Accuracy requires a separate dt refinement.

This is a scalar offline label refinement. The SDK's `SpatialChemistry`
and `Geochemistry` own dissolved P and its allocation. On integration,
convert their allocated mmol once to mol and return the updated inventory.
Do not add this box on top of existing geological or biological ledgers.
Only the caller transfers aqueous matter across parcels. Surface exchange
requires effective contact with particles or sediment, which C3 must specify.
Set the corresponding rates to zero for isolated water.

`step` takes liquid solution kg, temperature in °C, sea pressure in dbar,
practical salinity SP, pH on the SWS scale, and optional density in kg/L.
Use supplied density for the experimental μM conversion. The flagged dummy
1 kg/L represents a synthetic unit-volume mapping, with unknown error.
Do not use it to convert measured kg concentrations. Aqueous labels
represent **total inorganic orthophosphate** and **dissolved silicic
acid plus its first conjugate base**, in mol P or Si. The module
tracks no reduced P, polymers, charge, Ca or Al balances. Unknown forcing
requires withholding predictions. Caller must bypass dry or ice-only boxes.
Temperature −10…100, SP 0…250, pressure 0…12000, pH 0…14 and density
0.1…3 are numerical stress guardrails, not phase or validity criteria.
The numerical cap 1e60 on stocks, rates and dt and kg floor 1e−60
avoid intermediate overflow. The caller must enforce narrower C3 bounds.
The conditional flag remains on even inside the nominal marine window
0…30 °C, SP 33…40 and pH 6…10, a screening choice, not a validation.

## Sequential exchange and provenance

At fixed forcings, the transferred fraction for first-order relaxation
is f(k) = 1 − exp(−k dt), dt in years. Compute each flux from updated
stocks, capped by its donor. Only the aqueous and indicated solid labels
exchange. Every synthetic input in `example()` below has unknown uncertainty
and applies only to the stated numerical tests. Rates are nonnegative
assumed capacities chosen to exercise slow and fast exchange within
one year, without a survey fit.

1. For opal, reference saturation C₀ = 10^(6.44 − 968/T) μmol/kg,
   T in K, follows [Ridgwell et al., eqs. 4–6](https://doi.org/10.1029/2002GB001877)
   for marine biogenic opal. Applying it to abiotic hydrated amorphous
   silica is a test proxy. Endmember and sediment history can dominate.
   Multiply C₀ by (1 + KSi(T,SP) 10^pH)/(1 + KSi(T,35) 10^8) to
   isolate an assumed first-dissociation correction relative to a
   chosen reference, and by exp(−ΔV Δp/RT). Δp = 10⁴ × dbar Pa,
   R = 8.314462618 J mol⁻¹ K⁻¹. The [aged amorphous silica experiment](https://www.sciencedirect.com/science/article/pii/0016703782900151)
   gives ΔV = −9.9 ± 0.4 cm³/mol (SE) at 0–2 °C. Constant volume
   and extension to other temperatures or different solids are uncertain,
   especially at high pressure. [Earlier experiments](https://www.sciencedirect.com/science/article/pii/0304420374900188)
   indicate nonlinearity. Salinity enters through dissociation only.
   The small scalar KSi port in Python follows
   [the SDK](../../src/MarineAlkalinity.h) for SWS, mol/kg solution,
   because the public API does not expose this constant at prescribed
   pH. Use the existing implementation on integration. No second carbonate
   solver. The anchored correction is a sensitivity assumption, not a
   thermodynamic activity model.
2. With M = kg × Csat × 10⁻⁶ mol and D dissolved Si, precipitate
   f(opalRate) × (D−M) when D > M. Otherwise return up to M−D mol from
   Si.opal using f(opalRate × (1−D/M)). `opalRate` = 0.2 yr⁻¹ is
   illustrative within the range of Table 1 of Ridgwell et al. for
   sediment dissolution. Symmetric precipitation rate is an assumption.
   Next transfer f(clayRate) of D into Si.clay, secondary silicate,
   `clayRate` = 0.01 yr⁻¹. This optional buffered sink presumes available
   cations, without balancing their inventories. [Porewater observations](https://www.geomar.de/fileadmin/personal/fb1/p-oz/mfrank/Ehlert_et_al_2016.pdf)
   motivate the distinction. Biological Si incorporation is external.
3. For Fe, [Konhauser et al., Fig. 1C](https://doi.org/10.1126/science.1136328)
   measured partition slopes 0.075 ± 0.003, 0.011 ± 0.004 and
   0.002 ± 0.002 μM⁻¹ at 0, 0.67 and 2.2 mmol Si/L, pH 8,
   initially 0.2 mmol Fe(II)/L. Interpolate linearly and flag values
   held above the last abscissa. For aqueous P and P.onFe combined
   amount A, target bound mol = min(maxPPerFe × F, A r/(1+r)).
   Here F is reactive Fe.oxide in mol Fe, r = Kd × (10⁶ F / litres)
   × 2/(1+10^(pH−8)). The last factor is an assumed one-site sensitivity
   normalized at experimental pH, qualitatively motivated by Fig. 1A.
   `maxPPerFe` = 0.2 mol/mol is a stress ceiling at the top of
   Fig. 1C's plotting range, not measured site density. Relax with
   `feRate` = 0.5 yr⁻¹. P.onFe includes a lagged releasable stock
   after oxide disappears. Read redox-driven oxide once. Do not spend
   Fe or O₂ again. Si modifies the partition, with no explicit consumption
   by the sorbent. Temperature affects Fe partition indirectly through Si.
   Reversibility and use on existing surfaces are assumptions.
4. For Al use a finite-site Langmuir test y = B (A−y)/(H+A−y),
   A now combined P.aq and P.onAl, B = 0.2 μmol/kg site capacity
   (`alSitesUmolKg`), H = 1 μmol/kg half-saturation (`alHalfUmolKg`),
   both converted to mol. Relax to the physical root at `alRate` =
   0.1 yr⁻¹. [Al hydroxide experiments](https://doi.org/10.3390/soilsystems3010020)
   motivate a distinct pathway but do not identify these parameters
   for seawater. For a seeded, buffered Ca reservoir relax P.aq toward
   `caEqUmolKg` = 10 μmol/kg via P.CaP at `caRate` = 0.1 yr⁻¹.
   The specified threshold is a synthetic conditional saturation input.
   A [measured or calculated local boundary](https://doi.org/10.5194/bg-12-723-2015)
   must replace it for a given pH, calcium, Mg, temperature, solid and
   induction history. No intrinsic solubility product is inferred.
5. Bury f(burialRate) of each active solid into its element's deepSolid,
   `burialRate` = 0.02 yr⁻¹. No uplift is implicit. This is a label budget
   for P and Si only. Sites are buffered per kg in this illustrative forcing,
   so changing water mass at fixed solid area requires rescaling site inputs.

## Why anoxia is ambiguous

Oxide loss can release P, while competing Si suppresses scavenging.
[Seawater cations](https://doi.org/10.1093/pnasnexus/pgad025) change
the inferred partition substantially. [Fe(II)-rich phyllosilicate systems](https://doi.org/10.1038/s41467-026-69293-4)
can instead remove P even without oxygen. [Vivianite and calcium phosphate
constraints](https://doi.org/10.1038/s41467-022-32815-x) depend on
activities and mineral selection. These competing sinks are unresolved
in a ferruginous ocean. No ancient concentration or biological outcome
can be inferred from these stress cases.
