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

## C6 public bound

C6 c4d85e08 encloses both centres padded on every axis by the largest
endpoint semiaxis. Thus A = min(hi-lo)/2 is at least that large.
Over a linear taper, the smaller semiaxis is >= b = radius and the
larger is <= A. For an ellipse (a cos t, b sin t), a >= b, the curvature
radius is (a² sin² t + b² cos² t)^(3/2)/(ab), minimized at b²/a.
Use b²/A as a conservative local scale for the transverse sections.
Compute the ratio once per primitive as a rational and round down.
This depends on the padded C6 box contract. A tighter oriented box
would need an explicit major bound. Optional positive curvature_radius
and length further restrict support. No access to private C6 internals.
This does not bound principal curvature at a cap, fold or union crease.

C1 computes the centre and corners separately in binary64. For depth
<=52, dyadic half indices are exact. Each coordinate has a product
and addition error, bounded together by two ulps at the root scale.
Reserve four ulps for both evaluations plus outward rounding of
half-width and each cube bound. Closed tangency stays active.
When supplied without lattice metadata the centre itself defines
the cube. Inconsistent nonpositive field outside all supports refuses.
No distance-magnitude heuristic. BVH pruning is disjointness only.
All intersecting cells, including solid interiors, count against budgets.
