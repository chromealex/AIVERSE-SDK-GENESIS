# C11 → C1/C19/C23
morphospace/r4/budget.py. Pure stdlib, no new config keys required.
C23 config depth 18, samples_per_radius 4, max_nodes 1000000,
max_leaves 250000, max_samples 1500000, max_triangles 900000.
Q1 per-object caps apply independently, sum endpoints on transitions.
Use min(global, object cap). Class labels only at external gate.

    b = budget.Counter(config, object_cap)
    b.charge("nodes")      # C1 before visiting, even for skip
    b.charge("leaves")     # C1 before append
    b.charge("samples")    # C23 on cache miss
    b.charge("triangles", 2)  # C19 before emitting a quad
    b.acquire(48)
    b.release(48)
    stats.update(b.report())

Share one counter per input via caller closures, never module globals.
ValueError on first refusal and subsequent writes. No hidden quality change.
budget.measure(call, stats) returns call() and records elapsed_ns,
python_peak_bytes, rss_peak_bytes even on refusal. One fresh single-threaded
process per input. Run separately from official uninstrumented Q1 timings.
