# C11 → C12/C23
morphospace/r4/search_cost.py. Optional pure observer, no edit of R4.
One Query per owner query, not per intersecting primitive tuple.

    q = Query()
    q.point("legacy")
    q.point("analytic")   # or q.point("dyadic", depth)
    q.field()             # before each actual distance evaluation
    row = q.finish("unknown")

Before each extra candidate check q.remaining. At zero stop with unknown
unless already proved. point raises ValueError on overrun, do not catch
to retry. Legacy counts never consume the extra budget. Record no labels,
coordinates or timings in authoritative output.
Refinement(config).wrap(decide) counts decisions on C1 unbalanced tree.
Use profile(fn, stats) on a fresh process for observed ns/bytes.
Never pass resource observations to classification or refinement decisions.
