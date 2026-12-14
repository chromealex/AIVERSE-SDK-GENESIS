# Morphospace 1.0 · Q1 · preregistration, 2026-12-14

Only stage 1. Baseline `bf80cebe475c0802dabcc2b986ed12b32cb6dea4` from the
isolated package. Freeze these rules before changing geometry or materials.
They are engineering targets, not evidence of performance. Any later revision
requires a dated rationale and separate results against the original thresholds.

## Amendment E1 · 2026-12-14 · approved before implementation

Only the intermediate path may change. The owner approved discrete appearance
and disappearance of parts. Continuous traits of persistent parts remain
continuous. A positive lower bound on thickness excludes shrinking every
active part continuously to zero. This amendment supersedes the requirement
to hold intermediate plans fixed only for the separately versioned V2 path.
Keep the original path, failures and reference inputs unchanged for replay.

- Pin baseline 8666103b, all 14 original vectors and endpoints, seeds 42 and
  43 and the 91 unordered pairs. Before V2 trials commit the canonical event
  algorithm and its tie rule, stable semantic slot/role/parent mapping and
  the new event schedule. No fitted event times, reference-name dispatch,
  post-failure retries or selection by mesh success.
- A part is absent or present with finite measurable dimensions. Absent parts
  have no geometry, skin, cuts or zero radii. Apply dependency changes
  atomically, maintain valid parents and reject ambiguous matches. Changing
  sampling density alone is not a birth. No whole-form swaps. Keep opposite
  traversal equivalent including exact ties. Preserve endpoint plans exactly.
- Evaluate the union of the original 5,455 pair/parameter samples per seed
  and all new event times and their in-domain neighbours at ±1e-6.
  Check both directions. Report original and added samples separately.
  Recompute D over the full active plan at every sample. Every present station
  including persistent parts must meet max(20 micrometres, 0.00002 D). Reject
  below the limit, allow equality. Never inflate, hide or prune to pass.
- Report continuity of persistent traits and jumps in extent and part counts.
  Test undeclared removal, missing children, wrong parents, unstable ties,
  hidden geometry, substituted measurements, clamping, skipped failures and
  values immediately on either side of each threshold.
  Report preflight, export, geometry, material and replay results separately.
  All existing Q1 gates still apply, including independent human review only
  after technical acceptance. No owner previews. No stage 2+ work.

## Shape and sampling

Use the original 14 vectors, seed 42, then 43 as a separate replay/control.
Keep the original plan, part IDs, hierarchy, points, radii and seed for
comparisons. Record any plan revision separately. No class-specific meshing.
Run the existing 91-pair protocol, endpoints, interior samples and both sides of
declared topology events. Record exact coverage and each failure. A rejected
required sample cannot be counted as a pass. Never discard an inconvenient part.

D in metres is the maximum of the three full axis-aligned spans of all plan
centreline points and the largest full station diameter. Thickness at a station
is twice its smaller semiaxis. Require every station to be at least
**max(0.00002 m, 0.00002 D)** thick (20 micrometres and 1/50,000 of D).
The stricter bound wins. Exactly equal is allowed. Below it reject generation
before meshing with part, station, measured thickness and limit. No inflation,
clamping, dropped geometry or fallback. Test both sides and equality.

## Acceptance on decoded final GLB in bind pose

- Every plan part needs its own nonempty, connected, edge-adjacent patch
  of positively sized triangles on the exterior. Patches meet at joins.
  Assign each face one stable source ID. Verify ownership against the original
  plan and geometric sections independently of labels. Do not count labels,
  loose interiors or invisible duplicate geometry. Keep a hash-bound face map
  and attachment landmarks for audit. Missing, split or swallowed parts fail.
- Reconstruct each axis from measured section centres at all stations and
  intervening midpoints in parallel-transport frames. Measure both radii from
  opposing surface hits on the two local axes. At an attachment use the measured
  join boundary and record the interface separately. Test exposed sections on
  both sides wherever present. Do not use the requested radius as a measurement.
  No measurable section, ambiguous ownership or missing endpoint is a failure.
  Compare measured arc length against the plan polyline (maximum relative error
  **10% per part**) and both measured semiaxes against their interpolated
  targets (**15% maximum per axis per section**). Report worst values and IDs.
- On every smooth edge the angle between oriented unit face normals is at most
  **30 degrees** (zero for coplanar faces). Report maximum, p95 and count above.
  Only explicit sharp features mapped from the input plan before meshing are
  exempt from this angle limit. No inferred exemptions at joints, UV or material
  seams. Default sharp set empty. Audit the edge map and counts.
- Detect axial staircases independently. Collapse adjacent coplanar triangles
  into patches (normal difference ≤ 0.1 degree). Fail any connected alternating
  A–B–A–B path of four distinct smooth patches whose normals lie within 2 degrees
  of two different coordinate axes (ignore sign). Check all axis pairs.
- Require finite per-vertex normals of unit length within 1e-4, agreement within
  5 degrees with the angle-weighted incident face normal in each smooth fan,
  and agreement within 0.1 degree across coincident smooth seam copies.
  Preserve strict nondegenerate, watertight, oriented, intersection-free
  geometry across primitives, normalized skin and correct inverse binds.
  Validate physical seam adjacency after exact position welding, check seam
  weights independently. A duplicated sheet is not a seam.
- In `tests/morphospace_geometry.py` require deliberate stair-step and
  missing-part fixtures to fail for their respective reasons, even if ordinary
  topology passes. Include positive controls, oversize and subthreshold inputs,
  inverted faces, intersecting triangles, wrong weights and false part maps.

## Triangle caps per object

Count all indexed triangles across primitives before culling. Caps are
acceptance limits only. Do not branch geometry on the reference name.
For transitions use the sum of endpoint caps, including both populations of parts.

| Class | Maximum triangles |
|---|---:|
| Tree | 450000 |
| Grass | 120000 |
| Shrub | 300000 |
| Fern | 900000 |
| Cactus-like | 150000 |
| Fish | 80000 |
| Quadruped | 100000 |
| Bird | 160000 |
| Arthropod | 120000 |
| Biped | 140000 |
| Serpent | 80000 |
| Medusa | 160000 |
| Cephalopod | 160000 |
| Terrestrial hexapod | 120000 |

## Materials, determinism and runtime

Derive glTF metallic-roughness PBR from cover traits and organ role. Exercise
bark, leaf, scales, fur, feathers, skin, chitin and mucous surfaces, preserving
opaque clothing. Use explicit baseColor, metallic and roughness factors in
[0,1], embedded procedural texture data only, no external image sources.
Use sRGB for base colour, linear data for roughness, metallic and any normal
maps. Add tangent-space normal maps where valid tangents and UVs are available.
Report any omission and reason. Verify assignment under label changes, coverage,
UV seams, image decoding and rejection of external resources. Repeated export in
independent processes and both packaged numeric modes must match byte for byte
for GLB and embedded images. Record hashes. Require both packaged CTest runs.

Measure wall time from validated vector and seed through native snapshot and
complete in-memory GLB including texture generation. Exclude imports, disk output,
capture and post-export checks. Run sequentially, one warm-up then five measured
exports per class per mode and revision. Report median and maximum milliseconds,
hardware class, toolchain, seed and output size. No new stage-1 time cutoff.

## Owner review barrier

The old release is for restricted before measurements only. No visual material,
links to previews, answer lists or keys may reach the owner before the test.
C17 and C13 must confirm geometry, material, replay and package gates on the
same candidate hashes. C16 then captures final Renderer3D/PRISMA views with
recorded active effects. Verify provenance and freeze the two independent
permutations before assessment. One owner session only, all 14 required from
both readers. Never repeat an exposed form for the same blind reviewer.
A substantial geometry change after exposure requires a new human reviewer.
No keys until both ballots are fixed. A failed gate keeps the session closed.
Keep labeled comparisons private until both ballots close.

## R4 · separate adaptive implicit surface experiment · 2026-12-14

The preregistered algorithm, owner APIs, compute order, limits and
negative controls are in research/ms10q-r4-c23/PROTOCOL.md. Before real
evaluation pin the modules separately in that directory's FREEZE.md.
Use a metre-valued elliptic sweep field with hard union, a bounded
dyadic octree with local resolution at most a quarter of the smallest
overlapping semiaxis and adaptive dual surface nets. Treat a signed
proxy as approximate until tested. No uniform finest grid, open
transition seams, automatic inflation, replacement meshes or retries.
An unresolvable feature is a failure. No gate change. Preserve R2,
all E2 plans and S1.1. GPU-TWIN: exempt — offline asset preparation,
no simulation state. C17 owns native and full package validation.

## R4.1 · stage 1 · bounded contact search

Before implementation see research/ms10q-r41-c23/PROTOCOL.md for the
binding API, search order, schedule and acceptance. Preserve R4 control
35cca8e9. Only unresolved positive-volume boxes permit additional probes,
at most 4096 per owner query and eight dyadic subdivisions. Require a
strict common interior witness, no bridge, no tolerance change. Unknown
still rejects. Exact isolated overlay frozen separately before real trials.

## R4.2 · stage 1 · certified contact decisions

Binding API and acceptance in research/ms10q-r42-c23/PROTOCOL.md.
Only certified strict overlap admits generation. Gap needs a complete
strict exclusion, tangency an exact boundary proof without common
interior. Equality alone remains unknown. After R4.1 search use FIFO
longest-axis bisection, ties x then y then z, lower child first, at most
16384 processed boxes per query and depth 48. No geometric changes.
Freeze separately before real measurement.
