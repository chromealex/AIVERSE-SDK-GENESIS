# C20 → C1, C2, C6, C7, C19, C23

research/ms10q-r4-c20/cases.py fixtures() yields (case, plan, probes,
components). Each probe is (origin, axis index, expected ordered hits).
Each hit is (world coordinate, nominal radius). Part records follow Q1.
check.py check(surface, probes, components) raises ValueError on refusal.
All cells in tree.build are tested against independent support bounds.
No vector or label dispatch, no dependency on hidden materials or renders.
Only numerical regressions. Use PYTHONPATH with the staged R4 package.
