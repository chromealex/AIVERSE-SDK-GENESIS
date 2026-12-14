# C12 → C7, C23, C25
morphospace/r4/contacts.py prepare(primitives,distance=None) returns
classify((parent,child)). Same kind, indices, point, values in metres.
Only overlap permits consideration. Example for disjoint closed boxes
dict(kind="gap", indices=None, point=None, values=None).
No epsilon. Require one open-box point strictly negative for every owner.
Preserve R4 probe order and first verified result.

Additional probes only for unresolved positive-volume boxes. At most 4096
total per query, round robin in R4 tuple order per stage. For pairs with
C6 segment data, first visit axis fractions 1/2, 1/4, 3/4, then 2^-k
and 1−2^-k for k=3..16, alternating first and second segment per
fraction. For each axis point try itself then midpoint with its closest
point on the opposing segment. Then breadth-first dyadic cell centres,
root depth zero through depth eight, child bits x=1,y=2,z=4.
Skip exterior axis seeds. Count even duplicate interior attempts.
No inference from missed probes, field magnitude or overlapping bounds.
C6 9737b23b, C7 faf202f1, independent C25 76755bd6.
