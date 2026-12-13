# C4 preregistration, 2026-12-13

Base 447cb6b9008bc9521c3dac8ebc8a392c6839e8dc. Offline research only.
Freeze this and observations/PROTOCOL.md before comparisons. No fitting,
reserved cruises or geological validation data. No inference of survival.

* Run the 15 requested settings plus euxinia and N starvation. A synthetic
  present-day analogue (liquid 1000 kg, SP 35, 15 C, sea pressure 0,
  pH SWS 8, oxic) starts with **zero** aqueous P and Si. Deliver both
  through finite rock/river stocks and vent Si. Record inputs, all final
  stocks, integrated directed transfers, uncertainty status and residuals.
  Compare 1 year at 1, 4, 16, 64, 256 equal steps against 1024 steps
  for the modern case. Expect falling joint max absolute P/Si concentration
  error and <0.01 umol/kg at 256 steps. No enforced success. For spatial
  refinement compare a smooth prescribed concentration times a smooth C3
  export fraction by midpoint cells 4,8,16,32,64 with the analytic integral.
  Expect error ratio 4 within 1%. Verify homogeneous subdivision separately.
* Nonnegative finite stocks, element closure within 1e-11 mol times
  max(1,initial mol), exact same-runtime checkpoint replay, no duplicate
  debit. No transport from a dry donor, no concentrations without liquid.
  Verify paired omissions and zero distinction. Run tests/OceanSamples.cpp
  in both modes with modeled inputs, check its charge and DIC gates <1e-8
  umol/kg and identical outputs. Apply water.csv evaporation to held
  conservative solutes. Compare expected dilution to 1e-11 umol/kg.
* Modern observational failure controls on the independently screened
  A13.5 data (see adjacent protocol). Compare both pressure-band sample
  means with (a) the modern synthetic year above and (b) a single homogeneous
  steady ocean supplied by river dissolved P and Si only, C=1e6 F tau/M,
  F=2.8e10 and 6.2e12 mol/y, tau=19000 and 8000 y, M=1.37e21 kg.
  Use all dissolved P as phosphate only for this explicit optimistic proxy.
  Report signed error and MAE over two bands per analyte and model.
  Expect failure to reproduce vertical gradients. Screening tolerance
  25% of each observed mean (chosen diagnostic, no claim of measurement
  uncertainty). Preserve negative results. Never fit these controls to data.
* Trace elements and biological capabilities are conditional. Check zero,
  single and competing demand, limiting resources, death, recycling and
  burial. No Redfield defaults. Separate scenario stressors from measured
  parameters. No extrapolation to real history.
