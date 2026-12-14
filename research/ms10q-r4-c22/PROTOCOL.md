# C22 · R4 · stage 1 before implementation

Base 8558f9816f8e20aeef382d0cc75a3305467a0c5e, C23
462913bb27defbcab4a37680e11c94de65cb3a5e and C18 54ef9877.

Call morphospace.r4.rig.build(plan, surface) after mesh.finish and C8 UV.
Require faceParts, joins with source-index loops, positions in metres,
flat indices and source_indices retaining originals first. Return bones,
joints and weights for glb.export. Raise ValueError on inconsistent maps.
No input changes. GPU-TWIN: exempt — offline asset serialization.

Hypothesis: canonical UV source binding keeps exact shared motion and
restores bind coordinates while representing every incident owner.
Reuse existing skeleton and single-owner interpolation. At a junction
share equally by owner. For two owners project on each nearest segment,
for three or four keep its stronger endpoint per owner (lower ID on tie).
Reject more than four. Round to multiples of 2^-23, residual to largest,
ties by joint ID. No nonincident influence. Validate source copies,
directed boundary edges and complete coverage. C18 and mesh.finish
remain responsible for manifold topology and part connectivity.

Synthetic controls before C23 FREEZE.md only. Check closed junction,
nonincident nearby axis, seam copies, bad source, label, index and loop,
repeat and reordering. Require unchanged palette, valid four uint16
indices, finite nonnegative float32 weights summing exactly to one,
identical copies even under joint displacement. Inspect GLB bind pose
per coordinate within 2e-6 times max(1 m, maximum absolute coordinate).
No adjustment of Q1 gates. Keep R2, E2, 12046 probes in both directions,
plans, both seeds and S1.1 intact. Only C17 runs the full package.
