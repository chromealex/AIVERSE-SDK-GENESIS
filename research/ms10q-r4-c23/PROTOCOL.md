# R4 · C23 · pre-registration and binding API, before implementation

Base 8558f9816f8e20aeef382d0cc75a3305467a0c5e. Separate opt-in CPU
offline authoring from one validated immutable Plan, metres and binary64
until final float32 weld. No R2, E2, S1.1 or native changes. Keep both
seeds, all 14 endpoints, 91 pairs, 12046 E2 samples both directions and
all original thresholds. C17 owns package and matrix. No real candidate
trials until C23 FREEZE.md pins all sources. No H1. Absolute import
prefix morphospace.r4, one file per owner. Public records are plain
dicts. Points are xyz tuples. Raise ValueError on refusal. No fallback.

## Calls in order (all positional unless noted)

- C23 r4/__init__.py provides build(plan, *, slots=None, stats=None)
  and export_active(vector,seed,plan,*,slots=None,stats=None) like q1.
  Q1 preflight first. Optional stats is an output dict. C23 owns config
  below, preflight, lattice sampler, mesh.finish, assembly and GLB binding.
- C6 field.py prepare(plan) -> list of primitive dicts in plan then segment
  order. Each has owner (part id string), lo, hi (conservative xyz AABB in
  metres including end caps), radius (minimum local semiaxis, metres).
  Other fields private. distance(primitive,p) -> signed float metres,
  negative inside. Use transported tapered elliptic sweep segments,
  continuous implicit distance proxy, report approximation and bounds.
- C7 union.py prepare(primitives) -> callable sample(p) returning
  (distance,owner), owner is a part id. Reuse field.distance. Hard minimum
  over primitives, deterministic ties by original order. Conservative
  spatial acceleration allowed. No dilation, soft inflation or holes.
- C2 refine.py prepare(primitives,config) -> callable
  decide(center,size,values) returning "skip", "split" or "leaf".
  size is cube SIDE in metres. values = tuple of eight signed distances
  in bit order x=1,y=2,z=4. Local AABB support, never prune by corner
  signs alone. Resolve narrowest local radius using config below.
- C1 tree.py build(config,value,decide) -> list of leaf tuples (i,j,k,h)
  in deterministic depth-first child bit order. Integer cube origin and
  SIDE in lattice steps. Root (0,0,0,2**depth). value(i,j,k) is C23
  memoized scalar, lattice integer args. Pass world centre, world side
  and corner values to C2. Omit only "skip". No balancing required.
  Enforce nodes/leaves budgets. Reject split at h=1.
- C19 extract.py extract(leaves,config,value) -> dict positions (list
  of xyz world positions), indices (flat oriented triangle indices).
  Adaptive dual surface nets: one vertex at mean linear edge zero
  crossings per mixed leaf. Negative inside, exact zero outside. Walk
  minimal sign-changing primal edges; cyclic incident leaves, collapse
  adjacent repeated coarse indices, orient out, split quads on shorter
  diagonal, deterministic tie. No holes at transitions, reject ambiguous
  topology, absent incident cells and collapsed triangles. No caps.
- C18 attribution.py assign(plan,surface,sample) -> C7-style dict
  positions, indices, face_parts (one part id per face), colors (RGBA
  by vertex), attachments (list of child,parent,boundary dicts, open
  list implicit closure directed along child), sharp_edges=[].
  Use physical contribution at actual triangle centre and shared edges.
  Reject swallowed, disconnected, foreign or invented connections.
- C23 mesh.finish(plan,surface) checks directed weld and normals.
  C8 uv.py build(plan,surface) -> surface as existing morphospace.uv.
  C22 rig.py build(plan,surface) -> existing rig result on UV surface.
  C5 materials.py build(plan,surface,fields,seed) -> existing materials
  result. fields from covers.resolve(vector,plan). Reuse original owners.
  C23 calls glb.export and q1.bind. No new texture or vector authority.

## Fixed config keys and budgets

origin (root lower xyz), step (metres per finest step), depth=18,
samples_per_radius=4, max_nodes=1000000, max_leaves=250000,
max_samples=1500000, max_triangles=900000. C23 centres cube on union
AABB, side twice its largest span. World xyz = origin + step*(i,j,k).
Require support cells with side <= minimum local radius / 4 (eight
per full thickness). Isotropic uniform finest grid rejected for memory.
Marching cubes without transition stitching rejected for cracks. No
simplification, conditional re-run or coarsening on budget. Record
refusals and apply tighter per-object Q1 caps independently. Exact
owner constraints may reject valid implicit unions, explicitly report.

## Acceptance

Before freeze synthetic analytic distance, empty/malformed input,
exact floor and neighbours, local thin part, signs, orientation,
determinism, budget abort, ownership and GLB controls. Then after
freeze local first two canonical archived endpoint vectors on both
seeds and first archived emitted E2 midpoint per seed in schedule order.
No substitution. Compare preflight, extraction, attributed weld, export,
decoded geometry, materials, S1.1 and strict joint separately. Require
all parts, zero seam loss, no inversion or hidden surfaces and existing
Q1 gate including independent replay. Keep plan digests. Native modes
and architectures unknown until C17. No output-driven algorithm changes.
