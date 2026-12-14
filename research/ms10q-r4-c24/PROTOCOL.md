# C24 R4 · before implementation
Base 8558f9816f8e20aeef382d0cc75a3305467a0c5e. C23 contract
462913bb27defbcab4a37680e11c94de65cb3a5e. Offline analytic and synthetic
controls only until C23 FREEZE. No edits to E2, R2, Q1, S1.1 or generator.
C17 retains both modes, plans, both directions and all 12046 samples.

Require exact XYZ weld, two opposite directed uses of every edge, one vertex
fan, one connected shell of positive signed volume and no non-simplex contact.
Test a legal coarse/fine transition, then split one incident face only, remove
a face, reverse winding locally and globally, pinch a fan, add crossing and
coplanar overlap. Compare analytic mixed-depth sphere against C1/C19 when
available. Require mixed-depth edges, deterministic replay, reject missing
incident cells. Report extraction refusal separately from mesh failure.
For attribution require connected owner patches and exactly all physical
directed child loops to legal hosts. Accept multiple disjoint sibling seams
and UV copies. Reject extra cycles per pair, branches, false claims and gaps.
No thresholds, healing or candidate trials. This cannot certify shape accuracy.
