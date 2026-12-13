# Carbon, geological feedback and geological indicators

[Protocol](PROTOCOL.md) · [Reservoirs](stocks.csv) · [Integrated transfers](fluxes.csv) · [Cases](cases.csv) · [Geological constraints](PROXIES.md)

## Two separate questions

1. Can actual SDK chemical forms and a finite exchange be reconciled in a
   physical parcel? [surface.cpp](surface.cpp) directly calls the owners
   [marineAlkalinity](../../../src/MarineAlkalinity.h) and
   [airSeaCarbon](../../../src/AirSeaCarbon.h). Both numeric builds agree on
   [two parcels](surface.csv). The 100000 L control at SP 35, 15 °C,
   101325 Pa holds 102597.275 kg solution by the SDK density function.
   TA 2300 µmol charge/kg and DIC 2100 µmol/kg are the schema 25 test
   composition. No nutrient measurements are asserted. CO₂(aq), HCO₃⁻
   and CO₃²⁻ sum to DIC to 4.55e−13 µmol/kg. Charge residual printed
   as zero. The SDK free-CO₂ input is rounded once to whole mmol.
   With 1000000 mmol inert gas and transfer setting 250‰, the finite
   transfers to DIC are −69 and +108 mmol for 100 and 1000 mmol initial
   gaseous CO₂ respectively. These inputs are synthetic, spanning both
   signs. Transfer from air to DIC changes neither TA nor total C. The
   undated SDK exchange setting cannot supply a geological rate.
2. Can geological inventories be compared without assigning historical
   outcomes? [carbon.py](carbon.py) uses a separate **normalized closed
   parcel** with a single atmosphere, ocean, land and interior. Atmospheric
   and dissolved carbon remain distinct. The dated long-run control sets
   direct gas exchange to zero in the absence of a common exchange history.
   It tests throughput and conditional feedback signs only. No steady-state
   chemistry, pH or equilibrium climate is inferred from this control.
   Before coupling, debit the signed SDK transfer from the sole gas
   reservoir and credit DIC exactly once over a physically dated interval.
   Re-evaluate the SDK with the new DIC and TA in the supported surface
   domain only. Keep the diagnostic experiment separate.

## Model and parameter register

[stocks.csv](stocks.csv) gives every opening and closing amount in mol per
parcel. Units are mol C for all twelve C pools, mol of formula units for
CaSiO₃, mol Ca for aqueous and residual mantle calcium, mol Si for dissolved
silicon, mol molecular O₂ and mol of charge equivalents for TA. Carbonate
sediment and crust each represent CaCO₃ and include one Ca per C. Do not
add this Ca as another stock. The mantle carbon is an oxidized equivalent.
The initial composition is a hypothetical finite allocation designed to
test orders of magnitude and exhaustion. It has no empirical uncertainty
model. Using altered initial CO₂ or DIC moves matching C from or to mantle,
so comparisons condition on total C and alter subsequent degassing.

For Δt = (end_s − start_s) / 31557600, the requested first-order loss is
opening stock × [1 − exp(−k Δt)]. The fixed interval is a Julian year, not
an orbit. Each requested extent is capped by the least remaining donor
divided by its reaction coefficient. The signed lane matrix is serialized
in [fluxes.csv](fluxes.csv) with interval bounds, substep count, total
mol extent and average mol extent/Julian yr. Prefix each coefficient with
its reservoir unit above. The process order is the file order. Requested
fluxes use opening stocks. The remaining stocks impose final donor limits.
The closed system assumes a large water background. No explicit water or
proton transport is applied in this reduced geological model.

### Weathering, mineral and mantle reactions

* CaSiO₃ + 2 CO₂ + 3 H₂O → Ca²⁺ + 2 HCO₃⁻ + H₄SiO₄.
  Carbonate rock instead follows CaCO₃ + CO₂ + H₂O → Ca²⁺ + 2 HCO₃⁻.
  Each mol reacted raises TA by two equivalents. For modern context see
  [marine alkalinity and elemental cycles](https://oceanrep.geomar.de/60471/7/3-s2.0-B9780323997621000371-main.pdf).
  Integrated catchment capacities are 2e−6 and 1e−6 mol/yr respectively
  multiplied by

      W = land × rain × yield × renewal × B × (1 − ice)
          × (CO2 / 1 mol)^0.3 × exp[(40000/R)(1/288.15 − 1/T)] / (1 + age).

  T is 273.15 plus catchment temperature in °C, R = 8.314462618 J/mol/K
  ([CODATA](https://physics.nist.gov/cgi-bin/cuu/Value?r)). CO₂ amount
  represents relative partial pressure under a fixed gas conversion factor.
  The exponent and 40000 J/mol are **assumed sensitivities**. The structure
  reflects [hydrologic limitations on weathering](https://doi.org/10.1126/science.1250770)
  and the earlier C4 sensitivity experiment. Inputs are dimensionless
  multipliers. Land 0–1, rain/runoff 0–1, weatherable yield 1–2,
  effective tectonic renewal 0.01–1, age in units of an unspecified
  surface half-yield age 0 or 10, ice 0 or 1. B is 1, increased to 2
  only under the external biotic control. A covered surface prevents
  subaerial throughput. The liquid interior remains active beneath ice.
  The thaw control removes cover at 500000 yr as a forcing experiment.
  This is not a predicted deglaciation.
* Ca²⁺ + 2 HCO₃⁻ ↔ CaCO₃ + CO₂(aq) + H₂O. Net DIC falls by **one**
  per precipitated formula unit and TA falls by two. The dissolved CO₂
  stays in DIC. Precipitation capacity uses k=1e−6 yr⁻¹ of DIC,
  dissolution 1e−7 yr⁻¹ of sediment in separate unresolved environments.
  These competing transformations are assumed integrated boundary
  capacities. A saturation-state prediction requires independent Ca
  activity, pH, kinetics and mineral identity from chemistry owners.
* Sedimentary carbonate → crust (1e−7 yr⁻¹), crust → oxidized mantle C
  plus retained Ca (1e−8 yr⁻¹ × renewal), mantle C → atmospheric CO₂
  (3e−8 yr⁻¹ × volcanic factor 0–4). No creation of silicate rock.
  These labels describe aggregate transfers, not a decarbonation pathway.
  [Geological budget review](https://doi.org/10.1073/pnas.2409333121)
  gives modern global carbonate sedimentation estimates of 24–31 Tmol/yr
  and silicate weathering consumption near 11–12 Tmol C/yr. These are
  literature syntheses, with uncertainties in detrital and buried fluxes.
  They are not imposed on the normalized inventory.

### Organic and reduced carbon

* CH₄ + 2 O₂ → CO₂ + 2 H₂O with 1e−4 yr⁻¹ methane loss capacity.
  Organic pools use CH₂O equivalents. Their oxidative return to DIC
  consumes one O₂ per C. O₂ is finite. No second charge to SDK
  OxygenSinks or C2 is permitted.
* Only explicit externally funded biomass controls permit CO₂(aq) + H₂O
  → CH₂O + O₂ at up to 1e−5 mol C/yr. This is a **conditional C2 fixture**,
  not a C2 population forecast. Its living pool is the projected label of
  that one transaction. Respiration, death to detritus, suspension into
  POC, POC solubilization, DOC oxidative loss, soil leaching and organic
  burial each have 1e−5 yr⁻¹ opening-donor hazards. Leaching scales with
  unglaciated land times runoff. Burial scales with prescribed water
  contact 0.1–1. Exposure from organic sediment to soil uses 1e−8 yr⁻¹
  × renewal. The baseline has inherited organic material and no active
  population, no photosynthesis or living respiration. Abiotic oxidative
  loss is a capacity assumption. No claim is made about its true rate.
  Reduced C has no automated oxidation on burial.
* The contact perturbation isolates particle delivery. It supplies no
  ocean velocity or implied mineral mixing. Physical circulation and C2
  competition are separate experiments. All hazards, scale factors,
  synthetic forcings and opening quantities in this section and above
  have unknown uncertainty and apply only inside these tests. They were
  chosen for turnover and depletion tests before comparisons. No dated
  event, target abundance or survival condition enters the solver.

## Results and audit

[Feedback](feedback.csv) uses the **first year**. Doubling initial CO₂
raises weathering consumption from 5.000 to 6.156 µmol C/yr. Imposing
+3 K raises it further to 7.311, whereas complete ice and −10 K block it.
The corresponding net atmospheric changes for doubled CO₂ are −2.186,
−3.341 and +3.970 µmol C/yr respectively. This is a conditional restoring
tendency in an exposed catchment and a reversal of net forcing under ice.
No radiative response, self-amplifying instability or stable temperature
has been established. A coupled experiment needs C1 gas concentrations,
actual heat forcing and C3 runoff and ice, with pressure converted using the
dated atmospheric inventory. It must not infer the forcing from the outcome.

[19 cases](cases.csv) span one million years each. Atmospheric CO₂ declines
from 1 to 0.18822 mol in the reference. Without weathering contact it
rises to 3.97294 mol. Ice, no runoff and no land are **indistinguishable**
under these equations, as are half land and half rain. Fourfold volcanic
supply yields 5.20708 mol. Without degassing CO₂ approaches depletion.
Only that case passes the registered quasi-plateau test, at 947000 years.
The threshold includes a 1 mol denominator floor, so near-zero residual
stocks alone cannot establish equilibrium. [Three initial states](horizons.csv)
remain different after one million years. The organic control increases
sedimentary organic carbon from 1 to 3.07856 mol compared with 1.08915
in the inherited-only reference. A positive organic deposit alone
does not identify an active biosphere.

For every reaction and step, check total C, Ca and Si, the TA anomaly
TA − 2 Ca(aq), and net oxidizing capacity O₂ − Σ organic C − 2 CH₄ in
mol O₂ equivalents. These are independent linear invariants of the chosen
matrix. TA is not a complete ionic charge inventory. The reaction equations
close formal charge in an externally buffered solvent. A second arithmetic
path reconstructs each stock with 60-digit Decimal from posted extents
and the same matrix. This can expose numerical or posting errors but
shares structural assumptions. The maxima over the 19 standard histories
are 6.48e−13 mol C, 3.56e−13 mol Ca, 1.23e−13 mol Si, 8.2e−14 mol
charge, 1.71e−13 mol O₂ equivalents and 5.40e−13 mol per-stock replay.
Reported CSV values are rounded after the tests. The largest adjacent C
difference under [refinement](resolution.csv) falls from 9.71e−4 to
4.86e−4 mol. At 250 years reversing the donor priority changes at most
3.56e−15 mol C for the baseline. This does not establish order
insensitivity near capacity constraints.

From the SDK root with BUILD_ROOT on the build volume, run
`sh research/planetary-biogeochemistry/carbon/check.sh`. Two native modes,
five synthetic tests and all tables must agree. Add `--write` only for
regeneration. Last digits of native floating point tables may depend
on the compiler and libm.
