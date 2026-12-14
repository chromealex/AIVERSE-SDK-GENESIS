## S1.1 · R3 · 2026-12-14 · complete plane intersection

S1 frozen in research/ms10q-sections-c17 at f49127bfe2b9c3e6d5c5428db436885b5f09cb16
remains available. Only change the completeness check of each S1 contour.
Before discarding any singleton intersection, collect every exact XYZ vertex
of that participant with zero signed plane distance under S1 arithmetic.
Require the whole set to belong to the single measured degree-two cycle.
A point shared by two cycle segments remains valid even when other incident
triangles touch only there. An isolated point inside or outside fails with
ValueError. No tolerance weld, perturbation, retry, plane search or added edge.
Keep coplanar edge, simplicity, first-wall and C24 physical boundary checks.
Keep S1 schedule, stations, frames, metres, 10% length, 15% radii, all Q1
gates and E2 641b3118 including 12046 samples and both traversals unchanged.

Use research/ms10q-r3-c4/morphospace_sections_s11.py, same schedule,
inspect and validate(data,plan,audit) API with report version S1.1.
Pre-freeze synthetic tests only. Require S1 accept and S1.1 reject C13
e12f0e42 tangent.check(.984375,True) on identical bytes after C24.
Test shared vertex, isolated contact, triangle order and C15 controls.
Freeze code and dependencies before real evaluation. Compare identical
accessible archived inputs from C17, report missing exports, hash differences,
old and new verdicts separately. No full package run here.
GPU-TWIN: exempt — offline validator of immutable geometry.
