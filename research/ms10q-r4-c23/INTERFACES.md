R4 CPU authoring. Binding signatures and thresholds in PROTOCOL.md (462913bb).
Import from morphospace.r4. No automatic registration, no R2 fallback.
Use config(primitives) and value = lattice(cfg, sample, stats) for independent
synthetic tests. build(plan, slots=slots, stats=stats) yields the existing
mesh.finish schema. data, sidecar = export_active(vector, seed, plan,
slots=slots, stats=stats) uses the same sidecar as Q1. Supply a fresh
stats dict, populated up to the last entered stage, including on ValueError.
The tree receives a counted decision callback. No balancing pass.
Stage names preflight, covers, field, tree, extract, attribution, weld,
surface, uv, rig, materials, glb, exported. No real trials before FREEZE.md.
GPU-TWIN: exempt — offline authoring only, no engine runtime algorithm.
