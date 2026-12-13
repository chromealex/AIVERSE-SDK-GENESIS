# C4 spatial registration, 2026-12-13

Schema 25 at 447cb6b. No tuning. A13.5 is already known. [Sections](observations/PROTOCOL.md)
locks I07N and P18, exclusions, bootstrap and primary tests. Neither new
section contributes parameters. [Carbon](carbon/PROTOCOL.md) covers D
and geological F. E has its own prespecified transaction controls.
No access to reserved section or geological archive. No dated transitions.

A. Exact prior tree 822d6b5. Repeat its existing protocols, including
20 cases, A13.5, SDK and earlier failures. Repeat package tests.

B. Unit horizontal area, boundaries 0/50/100/1000/3500/6000 dbar,
hydrostatic kg = 1e4 Δp / 9.81. Approximate 1 m per dbar for export
and mixing distances only. SP 35, temperatures 8,6,4,3,2 °C, pH 8.
Uniform P=2, Si=10 µmol/kg from C3 synthetic tracer initialization,
O2=200, N=12 fixed. Never initialize depth from survey data. Common
total dissolved inventories even for 1 and 2 bins (boundary 100).
Report 100 Julian years, 4 equal windows per year, origin 0, C3
31557600 seconds. Test whether biology is necessary or sufficient for
positive gradients in this family. Prescribed export is conditional on
an external active population with two independently granted removal
channels. Upper 50 m, 1/yr, exponential transfer below 50 m with
P/Si lengths 500/1500 m. B01 homogeneous, B02 two layers, B03 five
layers use identical mixing, export and return without chemistry.
B04 five layers mixing only, B05 geology and bed chemistry only,
B06 mixing and export without return, B07 adds remineralization (B03
replicate), B08 adds deposition and sediment processing, B09 adds a
prescribed closed overturning loop, B10 also rock, atmospheric and
vent supply with redox. No uptake without the export fixture.
K=1e−5 m²/s for adjacent exchange, loop deep to top then down, 2%
of minimum mass per year. Use C3 parcel, commit and mix_fraction.
No pressure solver. Separate controls for complete, off, weak and
strong (1e−3) mixing, loop reversal, isolation, stopping, unequal cells,
ice exclusion and fresh water.

C. Full stack with no export for sterile, anoxic, ferruginous,
sulfidic, oxic surface/anoxic deep, low P, fixed N, or Fe, high Si
and isolated basin. Zero the affected stock and associated sources
for depletion. Enriched Fe(II) or sulfide 100 µmol/kg, vent Si ×10.
Allow simultaneous states across layers. Use legacy redox abiotic
capacities only, no automatic biological rates. Surface oxidized
rainout only, zero without air O₂. Keep soluble and air N₂ distinct.
Pore water 100 kg, remaining solid, burial and return hazards in
[1e−5,1]/yr. Supply by finite river and vent stocks, effective loads
per m² per year P=1e−4, Si=0.02 river, Si≤0.01 vent, scales assumed.
Limit vent release by throughput, available heat and rock. Test time,
temperature, pressure, pH, competing Si, Fe oxide loss and site limits.
Retain uncertainty for absent kinetic and mineralogical information.

F. One day, 1/10/100/1000 years with initial aqueous P/Si ×0,1,2.
Report first 10 consecutive annual changes in all layer concentrations
below 1e−4 µmol/kg/yr, otherwise unresolved. Geological times in D.
Sensitivity at B10, one factor at a time ×0.5 and ×2 for runoff,
weatherable area, composition, dissolution, sorption, mixing, export,
return length, burial, vent, O2 and initial nutrients. Compare output
changes separately by species. Search for indistinguishable forcings
(max profile difference ≤1e−8 µmol/kg for both). No parameter selection.

Audit. Require finite nonnegative stocks, scale absolute residual by
max(1 mol, opening inventory, throughput), threshold 1e−10. Independently
rebuild signed transfers in high precision. Record first fault with
step, stock and process. Reject repeated interval. Compare checkpoint,
order reversal, dt=1,1/2,1/4,1/8 yr at 100 yr. Expect error vs finest
to decrease and <0.1 µmol/kg at 1/4 per species. Retain violations.
Check homogeneous subdivision and smooth tracer quadrature 4/8/16/32/64,
expect decreasing error. Surface SDK charge/DIC residual <1e−8 µmol/kg
in both modes. Unknown inputs stay unknown. No pH score as a proxy.
All illustrative parameters have unknown uncertainty and apply to the
fixtures alone. Mechanism tests do not imply planetary reconstruction.
