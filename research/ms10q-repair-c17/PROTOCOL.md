# Q1 E1 · stage 1 · R1 integration · 2026-12-14

Baseline a6201108d121cd40f0f02ca5c33d873f7c5a8167, handoff 1c583c49.
Hypothesis: repairs to seams, contacts, surface construction, smoothing
and portable arithmetic can increase full Q1 acceptance at fixed plan and
reduce byte drift. Record all losses too. No guarantee. Zero passes allowed.
No changes to plans, traits, reference vectors, validators, seed choice,
grid or Q1 criteria. No conditional retry, clipping or geometry substitution.

Primary: number of the 14 original inputs passing every gate for 42 and
43 in both packaged modes. Goal 14, baseline 1. Also report export,
first rejection, geometry, material, detail, smoothing, common validator,
repeatability, boundary seed 0 and 4294967295, invalid seeds and cross-CPU
replay separately. Byte equality is exact. Require both packaged CTest runs.
Test independent owner changes on original inputs before joint shipment.
Use pinned single-file sets C7/23/9/12/6/21, no implicit branch merges.
Diagnostics without a consumer use their owner API and cannot qualify an
endpoint. Compare only coherent combinations. Preserve failed proposals.

E1: 91 pairs, both seeds, both directions, 5455 original plus 568 added
points per seed including guards. Verify frozen schedule, endpoint identity,
all active stations against max(20 micrometres,0.00002 D) and exact
reflection on the grid. Compare every midpoint to the E1 baseline separately.
If any mandatory point refuses, preserve the failure. No extrapolation of
midpoint evidence to full GLB coverage. No H1 or subsequent stages.
