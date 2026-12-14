# C18 R4.1 stage 1 · before implementation
Base 804d1c00. C23 contract 6b7a801a. Restore only attribution.py
from 1a30c1c5 in 35cca8e9. Control reproducer 868835a5.
Keep assign(plan, surface, sample) -> R4 surface, sample from checked
C7 union, exact plan IDs, units m, original indices and UV-independent
child-directed attachment loops. No new dependencies outside stdlib.
Old path stays in its frozen overlay. No real evaluation before C23 freeze.

Hypothesis: mathematically constant radial surfaces can disagree under
floating station interpolation. Retain every strict noncoincident centroid
witness. Recognize a shared lateral patch only for two exactly coaxial
single circular cylinders of identical constant radius, with strict partial
axial overlap and exclusive extent on both sides. Test support using exact
binary input ratios, including flat caps. On the shared patch only, partition
by greater axial depth in each cylinder (bisector through overlap centre,
exact equality by plan order). This is a declared convention among genuine
contributors, not evidence for a unique physical seam. Require exclusive
face witnesses on both sides, a connected tie patch with both labels and
one simple common boundary inside it. Reject multiple competitors, other
unresolved ties, hidden sources, pinches, forks and disconnected fans.
Verify opposite paired half-edges, one cyclic link per vertex, owner
connectivity and attachment completeness. No relabelling on refusal.

Test original and revised synthetic coaxial control, repeat, ID independence,
identical, buried and noncoincident controls, manifold and split negatives,
and frozen synthetic checks. Report export separately from assignment.
No plan edits, retries, tolerance, budget, S1.1 or E2 changes. C23 owns
the six paired probes after freeze, C17 owns package and full matrix.
