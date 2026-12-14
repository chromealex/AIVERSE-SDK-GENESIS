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

Validated synthetic integration with C23 b8dfa9c5:

    stats = {}
    raw = budget.observe(cfg, cap, sample, decide, tree.build,
                         extract.extract, stats, lattice=r4.lattice)

Here sample(world_xyz) returns (distance, owner). C23 remains the sole
cache. Without lattice supply field(i,j,k) returning a scalar for the
standalone cache. Only C1 unbalanced DFS with eight ordered reads per
visit. Pass fresh stats and a single-use worker. C19 receives the
tightened cap before emitting indices. On triangle budget refusal C19
checks immediately before each append. For unrelated extraction failures
no partial index buffer is returned, so no triangle charge is inferred.
Never treat completed=false as an accepted surface.

Payload bytes model: float64 scalar per cached distance, 4 uint32 per
leaf, xyz float64 per returned vertex, 3 uint32 per triangle. No Python
object overhead, internal work buffers, node index or dictionary keys
included. Traced Python peak and process RSS (including imports) are
separate observations, never sum them. measure(call, stats) also wraps
a complete C23 export without changing its return value. Use separate
stats for measurement and C23 internal stage state. Non-deterministic
clock and memory fields stay out of assets, identity and decisions.
