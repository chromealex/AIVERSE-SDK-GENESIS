# R4 · C15 · before implementation
Base 8558f9816f8e20aeef382d0cc75a3305467a0c5e. C23 contract 462913bb.
Stage 1 only. Use immutable synthetic controls, no reference evaluation
before C23 FREEZE.md. No generator, schedule, E2, S1.1 or Q1 changes.
1. Thin segment through a unit cell away from its corners. Every corner
outside, interior negative. Require split or explicit resolution refusal.
No dropped owner. Radius/4 in metres, never coarsen for budget.
2. Disjoint solids with positive clearance cannot own a real attachment.
Reject a forged attachment or an introduced surface across the gap.
3. Two-to-one level change on an analytic sphere. Require paired welded
edges and positive volume. Remove a transition triangle and require refusal.
4. Distinguish an axial staircase from the turned control with the same
angle violations. Require a witness of four distinct alternating patches.
5. Reject reversed winding independently of an invalid normal.
6. Reject zero, nonfinite, reversed and incorrectly directed normals.
Require positive controls, targeted diagnostics, deterministic results
or explicit refusal. Run the actual C23 path on synthetic plans as soon
as available. After freeze additionally probe the two previously accepted
endpoint records, unchanged seeds, no substitutions. Report stage reached,
not a new package acceptance. C17 owns full grid and native gates.
