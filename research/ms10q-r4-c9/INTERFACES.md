# C9 → C7 and C23
morphospace/r4/blend.py. CPU offline, metres, xyz triples.
prepare(plan,primitives,sample,pair,witness,probes,distance) returns
a local callable object. sample is the unmodified C7 prepare result,
distance is C6 distance, pair is (parent_id,child_id), witness is a
common exposed zero, probes are interior, exterior, parent only, child
only. Query obj(p) for unchanged (value,owner), obj.proposal(p) for the
separate experimental value and original owner. obj.k is the scale.
obj.hits(inside,outside) checks paired bracket hits. angles(positions,
indices) measures actual oriented triangles, no shading inputs.
Reject missing evidence with ValueError. No global installation.
