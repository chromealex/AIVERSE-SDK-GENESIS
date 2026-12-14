# R4 C2 · Stage 1 · before implementation
Base 8558f9816f8e20aeef382d0cc75a3305467a0c5e.
C23 contract 462913bb27defbcab4a37680e11c94de65cb3a5e.
No real shape evaluation before C23 freeze. Preserve R2, E2 and S1.1,
both directions and 12046 samples. Package and real matrix belong to C17.

Hypothesis: closed support overlap prevents rejection of internal thin
features even with identical corner signs. Skip only certified disjoint
boxes. Split every supported cube above the tightest local scale, including
constant-sign cubes. Return leaf at or below target, including uniform
cells (retained for C1, no invented C19 crossing). No assumption about
field slope. A finite resolution does not prove topological completeness.

Use semiaxis / 4 per C23. Where available also constrain by local radius
of curvature / 4 (ellipse minimum b²/a for major a and minor b) and
axial segment length / 4. For acquisition of these data follow C6
metadata. No guessing missing dimensions from corner signs.
Treat tangency as overlap and round bounds out. No relaxation on depth
or budget. C1 must refuse impossible resolution. Metres, exact decisions,
no tolerance. No class, name or outcome branch.

Test hidden off-centre object, negative corners, steep non-distance proxy,
flat and tight curvature, thin, short and far supports, equal boundary
and adjacent floats, invalid inputs, permutation, repeated traversal,
depth refusal and available synthetic C1/C6/C7 links. Require no false
skip or coarse leaf against exhaustive closed boxes. Separate proof of
resolution from extraction and final acceptance. No tuning after tests.
