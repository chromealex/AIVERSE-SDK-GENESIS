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

Validated with C12 34d7d4ff, C2 afcb89c9 and C23 freeze 25818cda.
counted.observe(module, primitives, pair, distance) returns result and
report. It tags generators locally inside one single-threaded test,
counts actual first-owner calls (including repeated points) and checks
exactly two field calls per candidate. Only use with these pinned sources.
The unmodified C7 proof is compared independently on every direct edge.
No counters are authoritative geometry. The timer for paired search
includes preparing and observing both classifiers per pair. Field counts
refer only to the candidate. Uninstrumented comparison and generation
are outside this timer. Synthetic outcome is returned even on caught
limits, so profile.completed describes the measurement wrapper only.
