# C18 · R4 · stage 1 · synthetic checks

Base 8558f9816f8e20aeef382d0cc75a3305467a0c5e.
Registration 54ef9877ed410296e1ff64585fdf263d43ecd6e7.
Module 1a30c1c5e6715ed628a2d2ef6daa843130738243.
Tests df6ca48004bf3f8997e35d2097cbbbd78fffde4b.

C23 can take morphospace/r4/attribution.py alone. Call assign(plan, raw,
sample) before mesh.finish. See INTERFACES.md. C23 validates the slot map.
Face IDs remain exact plan IDs. The centroid witness is per original
triangle before packing and does not establish uniform ownership throughout
the triangle. A swallowed part, split patch, fork or foreign contact fails
closed. No relabelling. The caller retains responsibility for field order,
packed orientation, geometry validity and downstream checks.

Run from SDK root using Python 3.10.22, with Git objects listed below
available locally for the second command. No generated assets or caches.

    python3 -B research/ms10q-r4-c18/test.py
    python3 -B research/ms10q-r4-c18/test.py --peers

7/7 local and 9/9 including integration. Initial peer import failed with
IndentationError in C7 5a5c3a29. Used C7's correction e0773391.
The synthetic two-part C23 build reached surface with 2040 welded vertices,
4076 triangles, one join. All 4076 owners matched exhaustive C6 distances
at raw centroids. C8 introduced 476 UV copies with all corner addresses,
join and face IDs preserved. Invalid duplicate slots were rejected.
Native consumer_check passed on c5e0fffd57dd87bfadba64f05ce50342fc02ab11.

Pinned peer inputs loaded by git show in memory

- C1 tree 1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0
- C2 refine 560a38d228cf65481e418e44923d958e4eee1633
- C6 field c4d85e082c7330b2c6a12dafb2de27aa9dd0a215
- C7 union e07733912c66c909793f4c527ddfd26bccb855a4
- C19 extract 4afe84fc36a34ee0c7b4b9b8e7b490768a1e16b5
- C23 build b8dfa9c59e340b9f83cf07418d48de37f3808f03
- C8 uv 029f91d2acc03f94ab2bb0b4d72d0ecf9c28eb19

No C23 FREEZE.md at this revision. No real candidate runs, export,
S1.1, cross-mode, cross-architecture or full Q1 acceptance claimed.
Next C23 integrates the module and freezes the roster before evaluation.
Only C17 runs the full package. R2 and E2 remain unchanged.
