# C4 carbon preregistration · 2026-12-13

Offline finite mol experiment, no calibration or empirical exclusion, no reserve.
Only independent SDK surface tests will invoke carbonate and gas transfer.
Climate and production are conditional inputs. No historical dates in code.

* C inventories CO2, CH4, DIC, DOC, POC, living, detritus, soil, carbonate,
  organic sediment, crust, mantle = 1, .01, 10, .1, .1, 0, .1, .2, 20,
  1, 50, 100 mol C. Additional Ca-silicate 50, aqueous Ca 10, dissolved
  Si 0, O2 1 mol and TA 10 mol charge. React calcium silicate and carbonate
  with atmospheric CO2, exchange carbonate with DIC and bury minerals,
  oxidize CH4, redistribute and bury organic carbon, subduct and degas.
  Keep a separate ledger of Ca, Si, O2 equivalents and TA increments.
  The C2-enabled control prescribes a gross upper limit of 1e-5 mol C/yr,
  funded outside this test. No production in baseline. All geological
  first-order hazards 1e-9 to 1e-4/yr, organic hazards 1e-8 to 1e-2/yr,
  weathering loads 1e-6 to 1e-4 mol/yr before multipliers. Declare all as
  sensitivity inputs with unknown uncertainty.
* D: compare baseline, no land, no runoff, no degassing, 4x degassing,
  1% renewal, double weathering, frozen, thaw halfway, half land,
  decreased particle delivery through water contact, conditional organic
  burial, doubled initial CO2 at the mantle's expense. Run a reduced
  inventory model to 1 Myr, dt=1000 yr. Refine baseline at 500 and 250 yr,
  compare reverse process order. Report changes of CO2, DIC, carbonate,
  organic sediment and TA. Expect depletion absent degassing, retention
  absent land, all conditional on specified rates. Test analogous pressure
  perturbations with fixed T, +3 K and imposed ice (−10 K) to test whether
  CO2 removal can strengthen or weaken. Compare different surface age,
  rain, rock yield, and a biotic weathering sensitivity conditional on
  supplied biomass throughput. Climate recovery is never a criterion.
* F: use horizons one day, Julian year, 10, 100, 1000, 10000, 100000,
  1000000 yr, origin zero, 31557600 s/yr. Require plateau of atmospheric
  CO2, DIC, and mineral carbon together: relative changes per 1000 yr
  below 1e-4 of max(1 mol, opening inventory for the interval) on ten
  consecutive 1000 yr steps. Report absent plateaus, compare doubled CO2
  and initially halved DIC in addition to baseline.
* Expect interval refinement to reduce adjacent max absolute mol C
  difference. No fixed physical error budget inferred. Independent Decimal
  reconstruction from directed transfers must close each stock and all
  elemental budgets to 1e-10 × max(1 mol, opening, turnover). Reject
  overdrafts. Verify save/reload and depletion. Archive first failing
  step/stock/action on violations. Compare real SDK marineAlkalinity and
  airSeaCarbon with both numeric builds for two synthetic surface parcels
  at 15 C, SP35, TA 2300, DIC 2100, 1 atm and air CO2 100 or 1000 mmol.
  Require all carbon forms sum to DIC and charge residual <1e-8 µmol/kg,
  opposite exchange signs, identical builds. Do not prescribe exchange
  per geological tick from this undated control.
* Diagnostic proxies: compare modeled mineral and organic export fractions,
  O2 availability and C inventories. Isotope ratios only with known isotope
  stocks, supplied standard and domain. Test algebra on synthetic endmembers
  and unknowns. No fitted fractionation or age inversion.
