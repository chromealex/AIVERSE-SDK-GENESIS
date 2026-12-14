# C2 → C1, C19, C23
morphospace/r4/refine.py prepare(primitives, config) -> decide(center,
size, values) following R4. C6 c4d85e08 frozen segment layout supplies
endpoints, unit axis and length. Additional local split test only for
slab overlap. Closed cube, side in metres. No new caller arguments.
C1 propagate split even for uniform corners. Reject split at unit cell
and all budget failures. C19 keep zero outside, strict negative inside.
No fabricated crossings. At sufficient resolution absence of a negative
corner in a midpoint cell is a contradiction and raises ValueError.
Example: flat ends z=.007 and .009, radius .125 and cell z=[0,.03125]
must split even with eight positive values. No fallback to R4.
