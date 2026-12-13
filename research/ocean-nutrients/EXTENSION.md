# Secondary tests locked after observing first refinement

Baseline Si, 256 vs 1024 steps, differed by 0.056624 µmol/kg and
missed the criterion in PROTOCOL.md. Keep its algorithm and all outputs.
A full step of river export applied to the entire rock input overstates
the exposure of fresh solute. Compare an additional version at identical
settings integrating a constant realized input within each step for a
linear river store (uniform release over dt even when regolith limited).
Use the same reference resolution per method, max norm and 0.01 criterion.
Report any remaining bias and preserve any nonmonotone sequence. No fit.
Also compare 0.5x and 2x individual weathering capacities, runoff
(keeping rain fixed), vent release and Fe relaxation as scenario sensitivity
bounds. No probability interpretation or model selection.

For one transport round send prescribed 10% solution mass from each of
coastal, surface, deep and vent parcels to the next in a ring. Equal mass
1000 kg each. Use their distinct end compositions from the baseline
competition, modern, subglacial and volcanic runs. Verify each tracer
balance to 1e-11 times max(1, opening mol) and compare reported P and Si
with 90/10 mixing. This is a C3 input fixture, not a circulation estimate.
