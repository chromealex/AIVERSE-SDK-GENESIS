# C2 → C1, C23
morphospace/r4/refine.py prepare(primitives, config) returns
decide(center, size, values) per C23 462913bb. Cube SIDE in metres.
Eight finite corner scalars in bit order x=1,y=2,z=4.
Each C6 primitive supplies lo, hi, radius. Optional curvature_radius
and length in metres may only tighten the local scale.
Example with lo=(0,0,0), hi=(.25,.25,.25), radius=.125,
samples_per_radius=4 and eight +1 values at center=(0,0,0)
returns split for side 1, leaf for side .03125, skip at (2,2,2)
for side 1. A uniform leaf must not be interpreted as proof of absence.
Propagate failure on finest-level split. Do not retry at coarser scale.
