# C23 R4.2 · stage 1 · binding before implementation

Base 76d310e6da2db7ac3387cb7a40bd3809a6cf519e. Original freezes
25818cda and 35cca8e9. Only three overlays in external BUILD_ROOT,
same morphospace/r4 paths. Metres and binary64 with outward enclosures.
No real measurements until separate C23 FREEZE.md.

## Binding API for C6/12/7
- C6 field.py from c4d85e08 unchanged prepare and distance. Add
  bounds(primitive,lo,hi) -> (lower,upper) enclosing closed box,
  witness(primitive,p) -> dict(kind,value,lower,upper,margin) with
  inside only for open support, negative distance and upper < 0.
  interior(primitive,p) -> bool. Never assume unit Lipschitz.
- C12 contacts.py from 34d7d4ff prepare(primitives,distance=None)
  -> classify(owners). R4.1 dict kind, point, indices, values (last
  three None unless overlap). Add proof dict with string reason,
  integer nodes, integer depth (maximum reached, root 0), string
  sha256 (lowercase hexadecimal digest of deterministic search
  transcript, including terminal decisions). C12 publishes exact
  transcript encoding in advance. No dependency beyond C6 and stdlib.
- C7 union.py from faf202f1. Same diagnose(plan,primitives) all parent
  results in plan order with owners and proof retained. checked(plan,
  primitives,*,report=None) validates certificate and C6 witnesses
  and refuses all except overlap. Keep root graph and hard minimum.
  Use original positional APIs, no new caller input.

## Exact statuses, order and limits
overlap requires one common strict negative C6 interior witness for
every named primitive, exact index and value replay. gap requires ALL
primitive combinations excluded by strict disjoint closed support or
a complete cover with some lower > 0 in each box. tangent requires
exact common boundary and proof of no strict interior for ALL combinations.
Optional exact analytic identity only, never infer from a sampled zero.
Otherwise unknown including budget, ambiguity, collapsed midpoint and
uncertified equality. gap, tangent and unknown all block generation.
No epsilon, artificial links, sample substitution or moved surfaces.

First R4.1 original scan and 4096 extra probes per query unchanged,
requiring C6 certification on every success. If unresolved, enumerate
closed intersection boxes in original primitive tuple order. Process FIFO
breadth first across all tuples. At most 16384 popped boxes TOTAL per
owner query, maximum depth 48, root 0. First test strict interval
exclusion, then common strict midpoint witness, then split on longest
world extent (ties x before y before z). Exact dyadic midpoint rounded
once to binary64 nearest ties-even. Two closed children low before high.
No split if midpoint is not interior. Unresolved cells prevent exclusion
but keep looking for a positive witness within remaining budget.
Stop on first certified overlap. No retry. No change to R4.1 geometry,
Q1 limits, R2, E2, S1.1 or original trial.cases order.

## Acceptance
Before freeze analytic and synthetic positives, separation, tangency
or conservative unknown, equality, exhausted budget, malformed proof,
short support, both synthetic GLBs and replay. Freeze exact SHA and
hashes before measuring the six R4.1 jobs twice, PYTHONHASHSEED 1,2.
Compare every 109 parent edge against frozen R4.1 in process isolation
(100 overlap, nine unknown), separately account for the nine, report
all losses. Require identical classifications and certificate replay.
Progress requires fewer unknown with no lost positives or invalid proofs.
Strict acceptance requires six exports and every Q1 gate plus S1.1 and
repeat equality. Record each stop. C17 owns native package and matrix.
GPU-TWIN: exempt — offline asset certification only.
