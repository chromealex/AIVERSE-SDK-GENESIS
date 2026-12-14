# C23 R4.1 · stage 1 · before implementation
Base 804d1c000cb5558a358d952dff3ab2ce5443309e, control 35cca8e9
and its exact FREEZE.md overlay. Preserve the old path. New overlay ONLY
in external BUILD_ROOT. Peer commits use their same relative source paths
morphospace/r4/*.py on isolated r41-cN branches. No new dependencies.
Old R4 APIs, units, sign, limits, E2 inputs and strict Q1 plus S1.1 unchanged.
No real measurements until separate C23 FREEZE.md.

## Binding API
C12 contacts.py prepare(primitives,distance=None) -> classify(owners).
Keep dict kind (overlap/gap/unknown), point, indices, values. C7 union.py
prepare(primitives), checked(plan,primitives) must call this classifier on
required edges, refuse unresolved contacts and never change field geometry.
C18 attribution.py assign(plan,surface,sample), C2 refine.py
prepare(primitives,config), C19 extract.py extract(leaves,config,value)
same as R4. No relaxation, smoothing by relabeling or dropped triangles.
C23 orchestrates unmodified R4 entry point with these pinned overlays.
All other files at the R4 pins. Preserve deterministic tie and iteration order.

## Fixed extra search budget per owner query
Retain complete R4 witness scan first, unchanged order and positive results.
Only unknown with positive-volume intersecting boxes permits extra search.
At most 4096 additional candidate points TOTAL per owner query, including
any analytic seeds. Deterministic breadth-first dyadic cell centres in
overlapping boxes, split all three axes, child order x=1,y=2,z=4, maximum
8 subdivisions per axis. Round-robin across intersecting primitive tuples.
C12 may first probe deterministic segment-axis points inside the boxes
within the same budget, with exact order preregistered before coding.
All fields must be strictly negative at one finite common point inside all
open bounds. No epsilon. Exhaustion, tangency or unproved contact remains
unknown. Gap only by certified disjoint closed support. No new bridge.
A witness proves common interior only, never a valid exterior seam.
Preserve all original R4 geometry budgets. GPU-TWIN: exempt — offline asset check.

## Acceptance and evidence
Synthetic signed cylinder GLB, floor and neighbours, local resolution,
budget, gap, tangent, hidden small overlap, coincident boundary and replay.
Freeze exact code, dependencies and schedule before real probes. Replay
the same six R4 jobs twice (PYTHONHASHSEED 1,2), both seeds, E2 plan
digests and reflection. Compare all 109 parent edges pairwise to R4
(92 witnesses, 17 unknown, zero gaps). Require no lost witness, verify
new points independently and report residual unknown. Report every stop
by stage, counters and reason. Contact progress requires >92 proved.
Export progress requires >0 exports. Strict success requires all six
exported, all decoded Q1 gates plus S1.1, identical bytes and audit on
repeat. No retries or substitution. C17 owns native package and full matrix.
