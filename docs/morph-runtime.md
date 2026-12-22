# Morphospace runtime in C++ · status 14 Dec 2026

Goal: build meshes and skeletons of Morphospace creatures in the C++ runtime,
without Python, and pass the unchanged Q1 validators (`tests/morphospace_*.py`).
Owner decision (14 Dec): a new smooth implicit mesher instead of a 1:1 port of
the exact crossing-graph mesher in `morphospace/mesh.py` / `junctions.py`.

## What is in `src/Morph*.h`

| File | Content | State |
|---|---|---|
| `MorphTraits.h` | `morphospace/1` vector validation and defaults | done |
| `MorphPlan.h` | animals and plants plan, canonical JSON, digest | done, byte-identical to Python |
| `MorphSections.h` | station tangents, rotation-minimising frames, `sample` | done |
| `MorphSdf.h` | smooth body: sweep groups (end-to-end parts chained into one spline), monotone radii, mitred elliptic cones, domed free ends, smooth union across groups | done |
| `MorphMesher.h` | adaptive octree, 2:1 balance, dual contouring on minimal edges, defect-driven refinement | done, closed manifold |
| `MorphRemesh.h` | collapse, flips, tangential relaxation with projection | partial: edge split is unstable |
| `MorphTopology.h` | manifold, orientation and fan checks | done |
| `MorphSheet.h` | thin organs (wings, fins, leaves): swept spans in normal-angle rings, junction stubs contoured with the body, plane cut + zipper, `meshSheets` -> `PartMesh` | done, see "Thin organs" |
| `MorphLabel.h` | mesher output contract `PartMesh`: part label per face, one patch per part, join loops | done, see below |
| `MorphSurface.h` | export surface (labelled triangles), float32 weld, angle normals, `pyHypot` | done |
| `MorphRig.h` | skeleton from the plan, skin by face part labels (`rig.py`) | done, GLB byte-identical |
| `MorphUv.h` | signed box charts, seam copies, tangents (`uv.py`) | done, byte-identical |
| `MorphTextures.h`, `MorphMaterials.h` | SHAKE256 tile maps, PNG, PBR per resolved cover (`textures.py`, `materials.py`) | done, byte-identical |
| `MorphGlb.h` | GLB writer (`glb.py`) plus optional animation clips | done, byte-identical without clips |
| `MorphGait.h` | walking legs of the skeleton -> `gait::solve` -> Walk, WalkRootMotion, Idle clips | done |

CLI: `morph plan|digest|raw <vector.json> <seed>` (`examples/Morph.cpp`).
Parity: `tests/morph_parity.py <morph>` compares the plan for 14 references at
4 seeds and random vectors (CTest `morph_parity`). Build flag
`-ffp-contract=off` is required for bitwise parity (FMA on arm64).

For a macOS build with a single explicit arm64 or x86_64 target, CTest
launches the parity interpreter with that architecture. Install Python with
the matching slice. This keeps Rosetta from changing the math library used by
the reference when running an arm64 build. The byte comparison is unchanged.

Run the three focused bake checks with a Release build of the morph target.

```sh
ctest --test-dir "$BUILD_ROOT" -L q1 --output-on-failure
```

These checks inspect exported grass and serpent GLBs for seeds 42 and 43.
The serpent check runs the full Q1 validator. The grass check covers triangle count and intersections. They do not establish that every plant root is
connected or that other reference species meet their budgets.

## Export: skeleton, skin, UV, materials, GLB

Input is any labelled triangle mesh: positions, faces, a plan part per face
(`makeSurface`). Then `unwrap` (UV), `bindSkin`, `buildMaterials`, `writeGlb`.
`morph export <vector.json> <seed> <mesh.json|-> <out.glb> [--gait] [--gravity G]`
reads `{"positions","faces","owners","colors"?}` or, with `-`, runs the C++ mesher
and labels each face by the nearest part (stopgap until the mesher labels parts
and join loops itself). `MORPH_DUMP=path` saves that mesh.

Parity (`tests/morph_export.py`, CTest `morph_export`): the 14 references, seeds 42
and 7, meshed by the per-part sweeps of `mesh.py`, give GLBs byte-identical to
`uv.build` -> `rig.build` -> `materials.build` -> `glb.export` (fern: 50 MB). The
C++ mesher surface of medusa is identical too (`--mesher`). Python `math.hypot` is
ported (`pyHypot`), the sRGB table of `textures.py` is embedded.

Gait: frames differ (Morphospace +Z forward, +X left; gait +X forward, +Z right),
`gait = (z, y, -x)` is a rotation, so keys convert exactly. Walking legs are
downward limbs whose tip is within 35 % of hip height of the lowest tip; a single
end digit (foot) extends the chain; chains over 7 joints keep 7 evenly spaced
joints and the rest stay at rest. Clips are LINEAR samplers on joint nodes.
Walkers (quadruped, hexapod, arthropod with 10 legs, biped) pass `gltf_check.py`,
a forward-kinematics floor check, and the Khronos glTF Validator with 0 errors and
0 warnings (`GLTF_VALIDATOR_DIR`). Earth `bodyplan` grazer, predator and crawler
via the C++ mesher: export 80–180 ms after meshing, validator clean, no stance slip
in `examples/gait_preview.py`. The GLB keeps the Morphospace frame (faces +Z);
the deer of the scene faces +X.

Not done: Q1 `bind()` record (`joins`, needs join loops from the mesher); parts
the mesher hides (sensors inside the head) get no faces and no material, Q1 would
reject that; numeric modes 0/1 do not apply (export is plain double/float32, the
plan parity build flag `-ffp-contract=off` applies to it too).

## C++ reference diagnostics (16 Dec 2026)

Use the native `morph` executable with the default `bake` profile. The check
uses `morph plan` and `morph export` for each of the 14 reference vectors at
seed 42 and again at 43. It reuses the triangle caps in
`research/ms10q-package/gates.py` and the final GLB decoder in
`tests/morphospace_geometry.py`. The two seeds exercise the same C++ build.
Packaged numeric modes 0 and 1 are a separate check.

```sh
cmake -S . -B "$BUILD_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target morph
python3 -B tests/morph_q1_matrix_checks.py
python3 -B tests/morph_q1_matrix.py "$BUILD_ROOT/morph" --report "$BUILD_ROOT/q1.jsonl"
```

Choose a new report name for each run. Temporary mesh and GLB files go beside
the report. Each row gives the reference, seed, triangle cap and status.
For decoded exports the report records the GLB hash, face count across all
primitives, missing part IDs in the mesh dump and any mesher warnings.
The check compares the number of face labels with the number of exported
triangles. Labels alone cannot prove exterior visibility, patch connectivity
or correct attachment geometry.

The default run is sequential with two mesher threads and no timeout.
`--jobs N` permits parallel diagnostics. `--timeout N` limits each native
process to N seconds. Timeouts count as incomplete, with no change to the
[Q1 criteria](morphospace-q1.md). `--smooth` adds the existing edge, normal
and staircase checks on decoded triangles. The command exits zero only when
all 28 cases complete without issues in the selected checks.

A `checked` row covers only these diagnostics. Q1 still requires independent
section and ownership measurements, topology and material audits, packaged
replays and the rest of the registered protocol. The historical 2/28 in
the packaged reports does not measure this C++ export path.

### Measured coverage on macOS arm64 (16 Dec 2026)

SDK base `f16af587`, Release, native `bake` profile, two mesher threads per
export. An initial run with `--jobs 5 --timeout 75` attempted all 28 cases.
Fourteen exported, including four over budget. The other fourteen timed out.
A follow-up without the per-process timeout checked smoothness on the 14
finished cases and recovered six more exports. All 14 repeated GLB hashes
matched. For a fresh measurement use the command above with `--smooth`.

Of **20 decoded exports**, all had labels for every planned part. Sixteen
met the triangle budget. Both seeds of fish and serpent exceeded it. All 20
had smooth edges above 30°. The last two columns count these edges on the
decoded surface. The columns group results by seed.

| Reference | Cap | Triangles 42 | Triangles 43 | Edges >30° 42 | Edges >30° 43 |
|---|---:|---:|---:|---:|---:|
| arthropod | 120,000 | 95,696 | 95,614 | 11,732 | 11,665 |
| biped | 140,000 | 94,726 | 94,972 | 269 | 260 |
| bird | 160,000 | 90,204 | 90,080 | 4,460 | 4,466 |
| cactus | 150,000 | 88,818 | 88,750 | 206 | 225 |
| cephalopod | 160,000 | 95,938 | 95,960 | 249 | 204 |
| fish | 80,000 | 86,634 | 86,564 | 385 | 436 |
| hexapod | 120,000 | 87,710 | 87,670 | 103 | 135 |
| medusa | 160,000 | 97,406 | 97,510 | 607 | 485 |
| quadruped | 100,000 | 52,756 | 52,750 | 30 | 54 |
| serpent | 80,000 | 93,222 | 92,932 | 6 | 2 |

Bird at seed 42 also failed fan and seam normal checks. Cactus reported
93 and 109 mesher warnings at seeds 42 and 43 respectively.
Label coverage alone would have missed both defects.

The **eight unfinished cases in that run** were fern, grass, shrub and tree at both seeds. The
first three were profiled further at seed 42. On the 777-part fern,
`SheetMesher::planSpans` was checking clearance against other segments
after six minutes. Each cross-section can sample 16 points, each scanning
the segment list in `Body::otherDistance`. Grass and shrub reached
`Mesher::contour` and `prefetchCorners` with resident memory above 12 and
8 GiB respectively. The follow-up stopped the costly plant jobs before
completion. The profiling samples showed active computation. These are
observations from concurrent jobs. Q1 timing requires a separate sequential
run. See the [subsequent memory measurements](plant-memory.md) for controlled replays.

### Eight leafy plant exports (macOS arm64, 20 Dec 2026)

The native Release build exported and decoded all eight remaining
reference/seed combinations with the same `bake` profile, two mesher threads
and existing `morph_q1_matrix.inspect_export` diagnostics. Each row gives the
face count common to both seeds and the number of decoded edges over 30°.

| Reference | Parts | Cap | Triangles | Edges >30° 42 | Edges >30° 43 |
|---|---:|---:|---:|---:|---:|
| grass | 45 | 120,000 | 35,928 | 109 | 108 |
| shrub | 115 | 300,000 | 85,420 | 1,985 | 1,962 |
| tree | 206 | 450,000 | 144,602 | 3,022 | 3,133 |
| fern | 777 | 900,000 | 377,524 | 13,455 | 13,399 |

Each GLB stayed below its reference cap, retained every part label and
matched its mesh dump in triangle count. All eight scored `issues` under
the original smoothness checks (`face_angle`, `fan_normal`, `seam_normal`).
The [resource measurements and commands](plant-memory.md#leafy-plant-exports)
cover only these eight runs. Across the two dated measurements all 28
combinations have now produced a decoded GLB. The earlier 20 need a fresh
run for a single-build comparison. Full Q1 acceptance remains open.

`meshSheets` now sweeps plans composed of stems, branches and thin leaves
or leaflets. It samples the plan's transported sections and uses the existing
normal-angle rings and half-ellipsoid tips. A child replaces one panel on
the parent wall. Its collar shares that panel's four boundary vertices.
The panel selection reserves all four vertices against neighbouring
attachments. Insufficient disjoint panels cause a diagnostic failure.
Independent roots retain independent caps. `repairForExport` preserves
these sections and splits backward-facing corner normals. The resulting
normal discontinuities remain visible to the validator.

This checks closed, consistently oriented triangle adjacency. Independent
stems can intersect at the base, and leaves crossing away from their joins
can intersect. Section errors, ownership on the exterior, intersections,
material and rig audits still require independent measurement. The cactus,
mixed organs and animals retain their original contouring path.

### Bounded joint and crease correction (macOS arm64, 16 Dec 2026)

The matrix above records the baseline before this correction. Already
smooth animals retain the original geometry. A joint correction alone
can remove the last excessive angle before projection. On a labelled
animal mesh, `MorphLabel.h` balances relative section errors at continuous
sweep joins and projects signed dihedral constraints in stable face order.
Each vertex stays within a quarter of its shortest original incident edge.
A triangle losing half its area, excessive rotation or failure to converge
within 40 passes discards the candidate. Connectivity, part labels, join
loops and the 30° validation limit stay unchanged. Plants skip the pass.
GPU-TWIN: exempt — bounded offline cleanup of an individual export.

Run after building the release `morph` target with the build volume mounted.

```sh
TMPDIR="$BUILD_ROOT" python3 -B tests/morph_q1_smooth.py "$BUILD_ROOT/morph"
```

| Quadruped seed | Triangles / budget | Edges >30° before → after | Peak after |
|---|---:|---:|---:|
| 42 | 52,756 / 100,000 | 30 → 0 | 29.491° |
| 43 | 52,750 / 100,000 | 54 → 0 | 29.861° |

Both native GLBs passed the existing `geometry.validate_q1` checks with
the native face owners and attachment loops, no registered sharp edges,
and identical bytes from separate one-thread and two-thread exports.
The test constructs the audit in Python. Native audit serialization, timing
and the rest of the 28-case Q1 matrix remain open.

Additional diagnostics at seed 42 found that biped and serpent reached zero edges
over 30°. Serpent remains over budget. Hexapod and fish retained the original
GLB hashes with 103 and 385 excessive angles respectively.

## Measured (Linux, 4 cores, arthropod seed 42)

| Pipeline | Triangles (cap 120 000) | Edges over 30° | Max | Time |
|---|---|---|---|---|
| Python Q1 mesher (b309ee8) | 51 832 | 2 256 | 136° | 3 s |
| DC, piecewise-linear sweep | 75 016 | 3 462 | 176° | 12 s |
| DC + spline sweep, res 1.0 | 90 116 | 1 313 | 68° | 72 s |
| DC res 0.6 + collapse/flip/relax | 79 114 | 721 | 67° | 94 s |

Q1 smoothness needs 0 edges over 30°. Not reached yet.

Earth body plans from `bodyplan` (seed 7, DC res 0.6 + collapse/flip/relax):

| Niche | Triangles | Edges over 30° | Manifold | Time |
|---|---|---|---|---|
| grazer | 49 420 | 159 | yes | 19 s |
| predator | 37 336 | 148 | yes | 15 s |
| crawler | 121 114 | 269 | yes | 45 s |
| swimmer | 270 218 | 358 | yes | 134 s |
| flyer | — | — | — | over 10 min with overlapping feathers; see "Thin organs" |

## Organs and clips beyond legs (14 Dec)

New appendage kinds, Python and C++ byte-identical (`morph_parity`, also on
`morphospace/forms/*.json` and random plants with organs):

| Kind | Geometry | Role |
|---|---|---|
| `membrane` | paired sheet out of each flank, straight axis, root chord along the body from position −/+ spacing, `length` wide, dihedral `pitch`, `depth` thick | `membrane` |
| `plate` | `count` bands across the back, `width` long, `depth` thick, wrapping `yaw` either side of the top | `plate` (material chitin) |
| `trap` | plants: two lobes hinged on the midrib past the tip of each of the first `count` leaves, opened `pitch`, cupped `bend`, `digits` teeth per rim, opening upwards | `trap`, `tooth` |
| `pitcher` | plants: a vase rising from the leaf tip with a lid | `pitcher`, `lid` |

Animals ignore `trap`/`pitcher`, plants ignore animal kinds. Example vectors:
`morphospace/forms/` (glider, armadillo, starfish, flytrap, pitcher).

`src/MorphMotion.h` adds clips for organs that do not walk, chosen by part roles:
`Swim` (tentacle and fin waves; finned legless bodies undulate), `Slither`
(limbless: 1.5 lateral waves), `Flap` (wings), `Glide` (membranes, tail),
`Snap` (trap lobes shut and reopen), `Sway` (plants in the wind).
`morph export ... --motion` writes them (with `--gait` walking legs keep the
gait clips); `morph motion <vector> <seed>` checks them on the skeleton alone.
CTest `morph_motion` (also runs the glTF Validator with `GLTF_VALIDATOR_DIR`).

Manoeuvres (`MotionOptions::manoeuvres`, `morph export --manoeuvres`,
`morph motion <vector> <seed> --manoeuvres`), each after the clip of its mode:

| mode | clips | what moves |
|------|-------|------------|
| Flap | `Soar` | wings held 0.08 rad above level, tips tremble, tail steers |
| | `Hover` | body pitched 0.55 rad nose-up, 5x faster figure-of-eight strokes (lift and sweep in the wing root) |
| | `Dive` | body 0.45 rad nose-down, wings swept back 0.85 rad along the body, tips flutter |
| | `BankLeft`, `BankRight` | body rolls 0.35 rad into the turn, inner wing beats at 55 %, tail twists |
| Swim (finned, legless) | `SwimFast` | 1.6x amplitude, 1.8x beat |
| | `SwimLeft`, `SwimRight` | the body curves 0.6 rad into a C towards the side (tail 0.36 rad), smaller beats |
| Swim (tentacles) | `Jet` | every tentacle closes towards the body axis in a quarter loop and reopens slowly |
| Glide | `GlideLeft`, `GlideRight` | body rolls 0.25 rad into the turn, tail steers |

Left is the creature's +X side. Rolls and pitches are keys on the skeleton root, so the
host keeps the creature's heading and moves it along the turn.

Emotions (`src/MorphEmotion.h`, `morph export --emotions`): `Fear`, `Threat`, `Curious`,
96 keys over 2 s, held poses that breathe, on whatever organs the plan has:

| | Fear | Threat | Curious |
|---|------|--------|---------|
| eyes (`sensor`, scale keys) | widened 1.3 | narrowed (1.1, 0.7, 1.1) | 1.15, gaze sweeps 0.25 rad |
| head | 0.15 rad down, 8 Hz tremble | 0.1 rad up (face forward) | tilts 0.3 rad side to side |
| neck | bent 0.35 rad down | 0.2 rad forward-down | raised 0.25 rad |
| tail | tucked 0.6 rad | raised 0.4 rad, 6 Hz quiver | raised 0.25 rad, waving |
| antennae | laid back 0.4 rad | lowered 0.2 rad | waving in turn |
| wings | folded back 0.6 rad | spread 0.35 rad, quivering | half open |
| fins | clamped 0.25 rad | erect 0.3 rad | fluttering |
| tentacles | curled in 0.45 rad | spread 0.25 rad | travelling ripple |
| plates | shut 0.1 rad | raised 0.15 rad | rest |
| body on legs (`gait::Pose`) | 14 % of hip height lower, nose-down 0.04, tremble | 6 % higher, lean 0.03, sway | nose-up 0.04 |

Walkers get the body posture from the gait solver (`Options::poses`, feet planted, rise
and pitch limited by the legs' spare reach, docs/gait.md) and the face and organ channels
laid over it (`mergeClips`). The GLB writer gained `scale` channels (`AnimClip::scales`),
written only when a clip has them, so earlier GLBs are byte-identical.

Meshing the new forms (Linux, 4 cores): the 2 g serpent from `bodyplan` meshes with
the default settings in 72 s (94 000 faces). Thin organs still fail the contoured
body: armadillo plates, pitcher, flytrap (non-manifold DC body at `MORPH_RES` 0.8,
8–15 min), coarse runs fold in UV (`back-facing corner normal`). The per-part
sweeps of `mesh.py` work for starfish, glider, armadillo, flytrap and pitcher,
which is what `morph_motion` exports.

## Mesher contract (for the export and thin-organ work)

Input: `Plan` (`MorphPlan.h`) -> `Body body(plan, SdfOptions)` (`MorphSdf.h`).
`body.probe(q)` returns `{d, owner, feature, local}`: blended signed distance,
the part whose own sweep is nearest (label), the smallest nearby radius of
curvature (refinement) and the local one (remesh targets). `body.group[part]`
is the sweep group: a child whose root is its parent's first or last station
continues the parent's spline, mitred at the joint, with the mean section there.
Lateral children (limbs, sensors, fins) are separate groups, smooth-unioned
with `outerBlend` times the smaller radius.

Output: `PartMesh meshPlan(plan, PartMeshOptions)` / `meshBody(plan, body, opt)`
(`MorphLabel.h`):

| Field | Meaning |
|---|---|
| `positions` | welded vertices, unique (double; export rounds to float32) |
| `faces` | `std::array<int,3>`, counter-clockwise seen from outside, closed 2-manifold |
| `faceParts` | `Plan::parts` index per face; every part with faces is one edge-connected patch |
| `joins` | `{child, parent, loop}` per child part, loop = ordered vertex ring between the patches |
| `issues` | contract violations (part without faces, join not one loop, forbidden border) |

Labels: argmin of the per-part distance per face centroid, then stray
components and faces on borders that are not child/parent go to their
neighbours (parent preferred). On end-to-end joins the label border is the
mitre plane, which is what the Q1 detail audit reads as both sections.

To export: `makeSurface(plan, pm.positions, pm.faces, pm.faceParts)`
(`MorphSurface.h`); `pm.joins` map to Q1 `bind()` joins by part id.
`morph export <vector> <seed> - out.glb` meshes with this contract.
`morph surface <vector> <seed>` prints `{positions, indices, faceParts (ids),
joins [{child, parent, loop}]}` (morphospace mesh.finish names) and a summary
on stderr. `tests/morph_q1.py <morph> <vector|reference> <seed>` runs the
unchanged Q1 validators on it with the Python uv/rig/materials/glb stages.

Thin organs (wings, leaves): replace a part's group in `Body` or append its
own triangles before `labelSurface`; the contract only needs closed,
consistently oriented output and a vertex loop per join.

Join borders are cut, not picked from faces: near each child root the mesh is
split along the zero set of `partDistance(child) - partDistance(parent)`
(`detail::cutField`), so every join loop is a smooth curve crossing each axial
plane twice (the mitre plane on end-to-end joins). Sweeps pass through knots at
every station and half-station with the plan's polyline radii (mean section at
end-to-end joints), which is what the detail audit measures.

Smoothness work (14 Dec, second pass):
- Groups are joined by a circular fillet (`roundUnion`, radius `roundScale·k`,
  default .8; `MORPH_ROUND=0` restores the polynomial smooth min, whose fillet
  bends within ~k/3 where surfaces meet steeply).
- Half-knots sit on the station spline; knots are relaxed where the turning
  radius is below 2 section radii (a tighter axis folds the tube's inner side).
- After meshing: inward-facing triangles are edge-flipped (`untangle`) and
  folded corners relaxed and projected (`repairFolds`).

Labels and folds (14 Dec, third pass):
- Bodies with swept sheets end in `finishSurface`: join cuts, `untangle` (flip
  inward or corner-folded triangles), `repairFolds`, labels. A body without
  sheets only gets `repairFolds` + labels: the cuts and flips add creases
  (serpent 0 -> 2, quadruped 37 -> 51, medusa 444 -> 783 edges > 30°).
- Siblings that touch give the border strip to their parent; join regions of
  short children (necks) no longer reach the grandchild.
- Plan (Python and C++, parity holds): roots stay clear of the parent's
  end-to-end children (necks, tails); fins on a parent thinner than the fin
  root narrow to a stalk on the surface; ring neighbours narrow at the root so
  they do not touch.
- Plan (Python and C++): several digits root apart on the end dome along their
  fan (0.8 end radius out, radius at most 0.45 of the root chord), and a ring of
  tentacles leaves along the surface normal and heads outwards from its roots
  (the world yaw on a tilted body swirled each tentacle into its neighbour).
- Plan (Python and C++): the neck leaves along the body axis (an upright or
  hanging body kinked into a level neck root, and the neck labels covered the
  body's last half station); tentacles leave halfway between the surface normal
  and their course; ray clearance stops halfway between two rays (pi/4); digits
  root in one quadrant of the end station between its section rays, in fan
  order (`sections.frames`, so MorphSections uses the CPython hypot).

| Case | Faces | Result |
|---|---|---|
| Earth predator (bodyplan seed 7) | 58,982 | materials, geometry, detail pass; 24 edges > 30° (fore-limb roots, neck–head joint) |
| serpent 42 | 131,358 | smooth passes (0 edges > 30°); detail: missing section a3@2.5 u |
| quadruped 42 / 7 | 52,842 / 52,888 | materials, geometry, detail pass; 58 / 38 edges > 30° (head, sensor roots) |
| hexapod 42 / 7 | 87,636 / 87,724 | materials, geometry, detail pass; 98 / 92 edges > 30° |
| fish 42 | 184,810 | labels clean (caudal lobes on a stalk); detail: missing section a0@0 u; 176 edges > 30° |
| biped 42 / 7 | 172,904 / 172,680 | 32 / 23 edges > 30°; detail: limbs pass, sensor length a4 0.123 / 0.120, a3 0.119 / 0.111 (limit 0.10) |
| cephalopod 42 | 126,846 | materials, geometry, **detail pass**; 256 edges > 30° |
| medusa 42 | 120,668 | 622 edges > 30°; detail: length a0 error 0.63: the free-end dome of the flat bell (radius 0.63) reaches 0.22 past the end station. A rounded flat disk end cuts it to 0.12 but needs anisotropic rim cells (isotropic: 3x faces) |
| arthropod 42 | 244,584 | meshes in 1.5 min (speed pass); over the 120,000 cap, Q1 not run |
| bird 42 | 649,108 | meshes in 7 min with `MORPH_FLAT=1` (speed pass); 26 label issues |
| plants | — | thin organs thread |

## Mesher speed and end-station organs (14 Dec, speed pass)

Profile (arthropod 42, 4 cores): the octree DC ran in one thread and every
refinement round (up to 5) rebuilt the tree, the corner distances and the
vertices from scratch; the forced-refinement test scanned every forced box for
every node (quadratic: the bird never left round 1).

Exact speedups (output byte-identical to the previous mesher on quadruped,
arthropod, fish, medusa):
- `parallelFor` (`MorphCommon.h`, `std::thread`, `MORPH_THREADS=n`, 1 = serial):
  node probes level by level, corner distances, leaf vertices, quads, balance
  search, pinched-fan check, remesh targets and relaxation (Jacobi), labels.
  Every result goes to its own slot, so the output does not depend on threads.
- Node probes, corner distances and leaf vertices are cached across rounds
  (they depend only on the cell). Forced boxes are indexed by node key.
- `Body::distance` (no labels, features or curvature `pow`), per-part segment
  lists for `partDistance`, sort-based twins and directed-edge checks.
- Collapse: midpoint projections of short edges computed in parallel and reused
  while both ends are unmoved (a projection depends only on the two ends).
- `MORPH_TIME=1` prints stage timings.

Geometry fixes (change only the cases that were broken):
- `Body::continues`: a child rooted at its parent's end station continues the
  parent's sweep only for neck, head and tail, or for a bend up to 45° with each
  section radius within a factor 2. Feathers at the bird's wing and tail tips
  (bend 30–62°, section jump), pitchers on leaf tips and trap teeth used to be
  chained: the mitred sweep folded and DC defects grew with refinement (1 776 on
  the bird). They are now lateral children with their own domed sweep.
- Flat sections (major ≥ 2 minor) end in a full dome: the short dome on the
  24 cm wide tail fan left a 0.9 mm knife rim that crossing feathers' fillets
  could not follow (DC defects at the tail end).
- A sheet cut that leaks or leaves no single boundary loop is undone; the part
  is contoured with the body (`SheetLeak`, `meshSheets` retries once per set).
- Opt-in `MORPH_FLAT=1`: refinement on flat sections follows the rim curvature
  only near the rim and the half thickness elsewhere, graded with distance
  (bird DC 4.0 M -> 2.3 M faces; tests pass with it, not yet the default).

Measured (`morph surface`, Linux, 4 cores):

| Case | Before | Now | Faces | Notes |
|---|---|---|---|---|
| quadruped 42, `MORPH_RES=0.8` | 9.5 s | 2.1 s | 32 864 | byte-identical |
| arthropod 42 | over 20 min | 1 min 30 s | 244 584 | same bytes at every speed step (the old build was stopped after 7 min); over the 120 000 cap |
| bird 42, `MORPH_FLAT=1` | over 20 min, non-manifold | 7 min | 649 108 | closed manifold; 26 label issues (join loops at feather roots); 2 sheets re-contoured |
| armadillo 42 | 8–15 min, non-manifold | 2 min 16 s | — | still non-manifold under the plates (a0) |
| pitcher 42 | — | DC 5.5 min | 9.2 M (DC) | manifold DC; leaf blades 0.1 mm thick need the anisotropic sheet mesh |

Remaining for speed: the DC resolution is set by the thinnest feature
(`.3·minor²/major`), so wings, leaves and plates contour at sub-millimetre cells
and the remesher then removes 70–90 % of the faces. Next: contour flat organs
as sheets (plants, feathered wings), and remesh targets that meet the
120 000-triangle cap.

## Flat organs, plates and the triangle budget (14 Dec, second speed pass)

Wings, the tail fan and armadillo plates touch feathers or the body along their
whole length, so they stay contoured (no sheet span); the cost was their rim:
an ellipse a:b bends at b²/a there (a pitcher lid: 0.2 mm), which set the DC cell.
- Flat-section refinement is now on by default (`MORPH_FLAT=0` turns it off):
  cells follow the half thickness, and near the rim never go below
  `rimScale` (.5, `MORPH_RIM`) times the minor radius. The rim rounds by at most
  that much; one sheet per cell is kept.
- Parts with role `plate` blend with their width instead of their thickness
  (`Segment::blend`): the round fillet closes the wedge where a band lifts off a
  body that is not round.
- DC refines up to 8 rounds; when defects sit at the finest cells (a field
  singularity) they are cut out with a ring around them and the holes fan-filled
  on the surface (`Mesher::patch`).
- Remesh budget (`RemeshOptions::budget`, 95 000): when curvature targets would
  give more faces, every target grows by the same factor; swept spans are
  subtracted. Bodies already under the budget are unchanged.
- `untangle` judges face orientation in parallel.

Unchanged byte for byte: quadruped, hexapod, medusa, serpent (`MORPH_RES=0.8`,
hexapod also at the defaults). CTest 99/99.

| Case (`morph surface`, 4 cores) | Before this pass | Now |
|---|---|---|
| arthropod 42 | 1 min 30 s, 244 584 faces | 1 min 30 s, 119 748 faces, 0 issues |
| pitcher 42 | DC 9.2 M faces, not finished | 56 s, 116 334 faces, 0 issues |
| armadillo 42 | non-manifold | 3 min 19 s, 111 642 faces, 0 issues |
| bird 42 | 7 min, 649 108 faces | 4 min 23 s, 151 692 faces, 46 label issues |
| flytrap 42 | non-manifold | 12 min, 1.17 M faces, 3 179 label issues |

Still over the targets: the bird (over the 120 000 cap; join loops at feather
roots), the flytrap (1.4 mm teeth on the lobe rims set the DC scale), and every
time above seconds: the serial collapse pass of the remesher and the shared
finish (`repairFolds`) dominate after DC.

## Seconds per creature: wave collapse, measured budget, plan fixes (14 Dec, third speed pass)

- Edge collapse runs in waves (`Remesher::collapseShort`): each wave takes short
  edges in scan order whose closed vertex 1-rings are disjoint, checks and
  projects them in parallel and applies them in order, so the result does not
  depend on the thread count. Not byte-identical to the serial scan
  (`MORPH_SERIAL_COLLAPSE=1`); Q1 rows of quadruped, hexapod, cephalopod and
  serpent 42 are unchanged or better (serpent: smooth now passes).
- Triangle budget (`RemeshOptions::budget`, 105 000, `MORPH_BUDGET`): counted
  after the gradation pass (it had shrunk the targets again, so bodies landed at
  102 000 to 152 000). The estimate starts at 0.8 of the expected faces; after the
  second iteration, a count over the budget sets the measured ratio, and the next
  targets grow (collapses only: faces never come back).
- Sheets rooted at a parent's end station without continuing its sweep (bird
  wing-tip feathers) are contoured with the body from the start: their cut always
  leaked, and the retry contoured the whole bird twice (byte-identical, 165 s to 81 s).
- DC stops a round that changed nothing (same faces, same defects).
- Plan (Python and C++, parity test): a wing feather whose root lies inside the
  wing's parent tube is skipped (its labels interleaved body, wing and feather);
  tail feathers fan out from the tail's end section (rooted along the flat tail
  they lay inside it and over each other's roots); trap teeth are at most 0.4 of
  their spacing; a snap trap is placed only where its lobes and teeth (1.38 trap
  lengths to each side) clear every trap already placed (crossing teeth of
  neighbouring leaves made sub-millimetre fillets: 3.5 M DC faces).
- `MORPH_REMESH_LOG=1` prints remesh targets and face counts per stage.

| Case (`morph surface`, 4 cores) | Before this pass | Now |
|---|---|---|
| bird 42 | 4 min 23 s, 151 692 faces, 46 label issues | 55 s, 89 564 faces, 0 issues |
| flytrap 42 | 12 min, 1.17 M faces, 3 179 label issues | 1 min 38 s, 69 102 faces, closed, 24 issues (lobe join loops) |
| armadillo 42 | 3 min 19 s, 111 642 faces | 2 min 6 s, 87 914 faces, 0 issues |
| arthropod 42 | 1 min 30 s, 119 748 faces | 46 s, 95 740 faces, 0 issues |
| pitcher 42 | 56 s, 116 334 faces | 42 s, 72 346 faces, 0 issues |
| quadruped / hexapod 42 | 11 s / 16 s | 6 s / 11 s |
| fish / starfish / glider 42 | | 27 s / 8 s / 17 s |

Still not seconds for the large bodies: the octree DC (bird 1.5 M, flytrap 2.4 M
faces before the remesh) and labelling with fold repair dominate. Thin wide plates
(trap lobes, plates, wings) need anisotropic cells or swept sheets where they
touch other parts; today any contact keeps them in DC.

## In-game profile (15 Dec)

`PartMeshOptions::game()` (`MORPH_PROFILE=game` in the `morph` CLI; `bake` is the
default) meshes a creature at run time: contouring cells 2.3x coarser
(resolution .7 instead of .3), a 30 000-triangle budget, sheets cut before
the remesh (`cutBeforeRemesh`) and one sheet cut leak retried part by part
(`sheetRetries` 1; after that every thin organ is contoured with the body). It is not tuned for the Q1 validators. Their detail
row flips both ways between resolutions (quadruped, hexapod, cephalopod 42 at
.3/.5/.7), and smoothness degrades with coarser cells.

Same pass, both profiles:
- DC refinement rounds keep the balanced tree and refine only where new forced
  boxes reach (`MORPH_DC_REBUILD=1` rebuilds from the root, the older order).
  The tree is the same; the node order differs. Armadillo rounds: 5 s to 2 s.
- Balancing after the first pass scans only the leaves that found a too-large
  neighbour and the new children. Same splits.
- `untangle` evaluates the candidate flips' orientations in parallel and keeps
  face orientations across rounds (same flips). Sheet owner probes run in parallel.
- `meshSheets`: after `sheetRetries` leaks (1 by default), all sheets are contoured
  with the body (each retry contours the whole body again).

| Case (`morph surface`, 4 cores, 42) | bake | game |
|---|---|---|
| quadruped | 6.7 s, 52 756 faces | 1.7 s, 27 500 |
| hexapod | 11 s, 87 710 | 2.1 s, 28 000 |
| cephalopod | 21 s, 95 990 | 3.9 s, 28 066 |
| fish | 23 s, 86 634 | 5.3 s, 27 820 |
| arthropod | 52 s, 95 696 | 10.5 s, 28 004 |
| bird | 55 s, 89 704, 0 issues | 10.6 s, 28 448, 0 issues |
| armadillo | 85 s, 87 774, 0 issues | 22 s, 27 358, 10 label issues (plate joins) |
| pitcher | 34 s, 72 644 | 25 s, 24 054 |
| flytrap | 91 s, 68 858, 17 issues | 59 s, 22 076, 11 issues |

### Cut before the remesh (15 Dec, game profile)

Plants were slow because their sheet cuts leaked on the budget-coarsened remesh
(on the contoured mesh they do not), and the fallback contoured every leaf.
With `cutBeforeRemesh` the sheet cuts run on the contoured mesh; each cut loop
is closed by a temporary fan cap, the remesher keeps the loops and caps where
they are (`Remesher::frozen`: no collapse, flip or relaxation touches them;
`Remesher::remap` maps the loops to the output), and the caps are dropped
before the swept sheets are zipped on. A body whose sheets all fell back to the
contour (no swept spans) takes the plain finish (`repairFolds` + labels).

`cut()` now works only on the faces within three cut radii of the plane (the
rest are copied), with sorted edge tables instead of hash maps; the bake
profile's output is byte-identical (fish, pitcher).

### Export of game meshes

The 30 000-triangle budget stretches edges across toes and feathers thinner than
an edge (bird toes 1.5 mm): the coarse surface becomes a knife ridge whose
smooth corner normals face away from some faces, and the UV stage rejected it
("back-facing corner normal"; armadillo: a plate pressed onto its own back left
a vertex with no normal at all). Capping the budget growth at the local radius
keeps them but gives 100 000 faces; a dihedral guard on collapses did not
help. `morph export` now runs `repairForExport` (`src/MorphRepair.h`, the scene
bake's relaxation moved into the library) and then `harden`: corners that stay
folded get their own vertex with the normal of the faces they serve (a hard
edge). Bake meshes need no repair and export byte-identically.

| Case (game, `morph export ... -`, 4 cores, 42) | before | now |
|---|---|---|
| pitcher | 25 s, GLB failed | 9 s, 29 794 faces, 0 issues, 9 hard corners |
| armadillo | 22 s, GLB failed | 15 s, 26 356 faces, 14 label issues, 73 hard corners |
| flytrap | 59 s, GLB failed | 50 s, 38 274 faces, 14 issues, 1 607 hard corners |
| bird | 10.6 s, GLB failed | 11 s, 28 618 faces, 637 hard corners |
| fish | 5.3 s | 4 s, 30 150 faces |

All five GLBs pass the glTF Validator with 0 errors and 0 warnings.

Flytrap was slow for another reason: its 0.65 mm trap teeth and the fillets at
their roots needed 1.3 M contouring cells at the game resolution (49 s even with
no sheets at all), and its lobe cuts leak at the hinges.

### Minimum feature size (15 Dec, game profile)

Two floors, both fractions of the body's largest extent and both off in the bake
profile (its output is byte-identical):
- `PartMeshOptions::minRadius` (.0025, `MORPH_MIN_RADIUS`): `coarsenPlan` scales
  round sections (major < 2 minor) thinner than it up to it before the body is
  built. Teeth, claws and toe tips get thicker; flat blades and leaves keep their
  thickness. The plan given to the export (rig, labels) is unchanged.
- `MeshOptions::minFeature` (.01, `MORPH_MIN_FEATURE`): cells stop following
  features (fillets, thin sections) finer than it. The tree depth still follows
  the real parts, so defect boxes refine below it.
- `sheetRetries` 0: on flytrap a retry ends in the same all-contoured body.
- Export drops the few faces a coarse cell pinches to zero area (at most 0.1 %).

Cells floored alone leave sub-cell teeth that DC breaks (defects, more cut
leaks); thickening alone did not help (the fillets set the cells). Label issues
on coarse meshes vary with the floors in no order (bird 0-7, biped 0-10 between
.002 and .004); .0025 was the lowest total.

| Case (game, `morph export ... -`, 4 cores, 42) | before | floors |
|---|---|---|
| flytrap | 50 s, 38 274 faces, 14 issues | 11 s, 26 840, 8 issues |
| armadillo | 15 s, 26 356, 14 issues | 9 s, 26 468, 13 issues |
| pitcher | 9 s, 29 794 | 8 s, 26 016 |
| bird | 10 s, 28 618, 0 issues | 4 s, 29 324, 6 issues |
| arthropod | 12 s, 28 004 | 6 s, 28 562 |
| biped | 4 s, 27 638 | 2 s, 19 156 |
| fish | 4 s, 30 150 | 2 s, 21 882 |
| quadruped, hexapod, serpent, medusa, glider, starfish, cephalopod | 1-3 s | 0-3 s |

All 14 GLBs pass the glTF Validator with 0 errors.

## Plan change (owner decision, 14 Dec)

Paired organs leave the parent at 45° above (wings, antennae, horns, flaps)
or below (legs, fins) the lateral ray; ring and single fin roots keep a margin
from the ±X/±up rays; sensor and organ roots sit where their rim meets the
parent surface. Python and C++ changed together, parity holds. Covered side
rays dropped from 34 to 14 (arthropod), 132 to 100 (biped), 46 to 18
(quadruped), 0 left on medusa; the rest are end-to-end joins (neck, tail),
which the validator measures by the join loop. Single beaks, horns and spines
still start at the parent axis.

Hip segments (14 Dec, second pass): a paired limb's first segment leaves along
the outward normal of the parent section ellipse at its root, the rest of the
limb keeps its pitch and bend. A leg dropping straight down from a root 45°
below the side buried the inner ray of its first half-station in the body
("missing section a6@0.5 u" on quadruped, hexapod and the Earth predator).
Limb rays within 0.45 of a limb radius of another part: quadruped 8 → 0,
hexapod 10 → 2 (front pair, 0.33), arthropod 4 → 0. The gait treats such a
hip segment (out of the leg's bend plane by more than 30°) as a rigid coxa and
starts the IK chain at the next joint (`bindGait`). Python and C++ together,
plan parity 666/666.

Upright bodies (body axis within 45° of vertical, the biped; owner decision
14 Dec, "legs from the pelvis, arms to the sides"): legs rooted in the lower
half stand at least 1.5 leg radii above the free lower end (nearer, the join
loop wrapped round the end dome: "ambiguous join a5@0"), their root narrows to
half the room between the side and front rays at 45°, and the hip segment runs
halfway between the level section normal and the leg's course (the full 90°
turn squashed station 1: radius error 0.53). Arms rooted in the upper half are
held 0.3 rad further off the torso, clear of the legs. Other bodies keep their
plans byte for byte. Biped seeds 42 and 7: every limb section passes.

`morph surface`/`export` (thin-organ path, `meshSheets`) now relaxes folded
corners like `meshBody` when the body has no thin organs. `repairFolds` judges
corners at float32 (export) precision with angle-weighted normals, as the UV
stage does, and also relaxes near-collinear slivers; a single sliver flipped by
rounding was rejected by UV ("back-facing corner normal"). The join cut and
`untangle` stay off on that path: both add edges over 30° (serpent 0 → 2).

Necks are arched (14 Dec): the first neck segment continues the body axis,
the middle two rise, the last one enters the head along its axis. A straight
neck at 37° made the neck's half-station ray and the body's last half-station
ray hit the same spot, which no labelling can satisfy. Sensors stand on the
head surface normal (taper included) and reach one sensor radius beyond the
surface, so their side and root rim are measurable.

## Blended bodies for games (`MorphBlend.h`)

![Earth grazer, predator, Kepler-452b grazer and arthropod: lofted (top) and blended (bottom)](images/blend-bodies.jpg)

The lofted mesher below is milliseconds, but every part is its own tube, so legs, necks and horns
stick into the body and their seams show as creases and intersecting shells. The SDF mesher fuses the
parts with fillets, but adaptive dual contouring and the remesher cost 2-11 s per body even in the game
profile. `meshBlend(plan)` is the game middle ground, 0.05-1 s per body:

- it contours the same SDF body (`MorphSdf.h`: sweeps, mitred chains, round fillets) on a **uniform grid**
  of 84 cells along the body's largest extent (finer for long thin bodies: at least 5 cells across the
  root's radius), evaluating only blocks of 4³ cells whose centre is near the surface (about 1 query in 10);
- **surface nets with one vertex per patch**: a cell crossed by two sheets gets two vertices, told apart on
  each cube face as marching cubes does (four crossings: the face centre decides, the same in both cells),
  so the skin is closed and every edge joins exactly two faces; vertices are pulled onto the zero set by
  Newton steps and relaxed tangentially 4 rounds (no flips across creases);
- sections thinner than one cell are thickened to it; parts that never reach 1.2 cells (whiskers, thin
  digits) and feathers or fin rays on a flat parent are **lofted** with `LoftOptions::only` and stay thin
  shells (vanes as in the loft);
- faces take the label of the nearest part, so skin, UVs, materials and every clip work as before.

`Bake.h` `Options::blend` (`genesis_bake --blend`), and `kit::bakeAnimal` uses it by default with the
loft as fallback. Not a Q1 surface (no remesher, no detail cuts). Test `morph_blend`: every reference
animal, two seeds, closed manifold skin, bakes without cutting folds, same bytes twice.

## Crowns: trees that read from afar (`MorphCrown.h`)

![Earth forest at game distance: true-size leaves only (top), with leaf clumps (bottom)](images/crown-forest.jpg)

Plant plans keep leaves true to size: the Earth canopy tree is 24 m tall with a few hundred 10-20 cm
leaves, bare twigs from 30 m. `addCrown(plan, mesh, seed)` groups the leaves of a branched plant (3+
branches) on a grid of a fifth of the crown and gives each group of 2+ leaves a lumpy closed clump
(icosphere with random bumps, flatter underneath, leaning away from the crown centre), owned by one of
its leaves: leaf material, sways with that leaf. The real leaves stay and stick out. Only crowns whose
leaves cover less than half their footprint get clumps; grass, fronds, rosettes, palms and cacti do not.
![Earth forest: smooth clumps (top), leafy tinted clumps (bottom)](images/crown-leaves.jpg)

Each clump is a core sphere with big and fine bumps and about 80 small leaf lenses (flat
octahedra a little outside the clump, tilted outward), tinted per vertex: per-clump hue and brightness,
darker inside and underneath, lighter at the tips (`CrownInfo::tint`, multiplied into the vertex
colours). `Bake.h` `Options::crown` with `tubes` (`genesis_bake --plant`); `kit::bakePlant` always. For
photoreal forests the engine's Terra (TerraWeave Arbor presets, `examples/scene/Terra.h`) stays the path;
this is the SDK's own mesh for games that draw the GLB.

### Game anatomy (`MorphAnatomy.h`)

![Earth grazer and predator: the plan as it is (top), with game anatomy (bottom)](images/game-anatomy.jpg)

A plan says how many legs, how long, how thick and under what cover. It does not say how the animal
stands or where its flesh sits, and drawn literally it is a sausage on bent tubes with a ball for a
head. `fleshOut(plan)` works on a copy for game bakes only (the plan, its JSON, the Python builder and
Q1 are unchanged). Part order, station counts of legs and the lengths of legs, neck, head and tail stay.

`pose()` (`src/MorphSculpt.h`) settles what the plan leaves open:

- **Furred or skinned bodies with a level trunk and four legs or more** stand with the legs under the
  trunk, all soles on one level: hind legs fold knee forward and hock back, fore legs stand straight.
  The back line is level, the chest deep, the loin tucked. The neck rises (more when it is long) and
  the head hangs from it. A long neck or horns mean hooves, otherwise paws. The head gets two ears
  (role `flap`, appended after the plan's parts).
- **Sprawled bodies** (the plan's legs reach out to the side about as far as down: lizards, newts) hold
  thigh and upper arm out, shank and forearm down, and set a flat foot with splayed toes (three or five, by size).
  The thigh drops as far as the belly needs to clear the ground.
- **Two-legged bodies** balance a level trunk over their one pair of folded legs, heaviest at the hips
  and running out into the tail.
- **Scaled bodies on straight legs** (heavy or warm-blooded) stand like the furred ones, with a
  reptile's skull, a tail as thick as the rump and no ears.
- Claws the plan hangs on a leg follow its new foot.
- **Skull**: brain case, eye line, muzzle and nose instead of a ball; flatter and wider for scaled ones.
- **Eyes** sit level on both sides of the skull, further forward in hunters; horns stand behind them.
- **Swimmers and flyers** are one spindle from snout to tail root; median fins stand on the midline;
  flight feathers are as wide as their spacing asks.

`muscles(plan)` returns the flesh, round cones the mesher fuses with the body (`BlendOptions::flesh`):
shoulder blade, triceps, forearm, croup, thigh, hamstrings, calf, heel bone, wrist, fetlock, hooves or
toes over a flat sole, breast, jaw, cheeks, brows and nose. A sculpted body is meshed on 120 cells
instead of 84 (20-45k faces, about 1 s). This posture is a reading of the plan for the eye, not a
prediction of the planet model.

When the relaxed mesh still has folded faces, the bake tries three coarser grids (`bake::ladder`).

Gliders keep their plain legs with the older swelling (a thigh of about 0.42 of the body's radius,
fading out by 45 % of the leg). Exoskeletons, shells, smooth soft bodies and plants keep their
plan, and so do the legs of winged bodies.

`Options::anatomy`; `kit::bakeAnimal`, `genesis_bake --blend` and `genesis_export --blend` turn it on
with the blend.

### Levels of detail (`MorphLod.h`)

![Earth canopy tree: full, 30 % and 10 % of the faces](images/crown-lods.jpg)

`simplify(surface, ratio, dropSmaller)` collapses edges by quadric error (Garland and Heckbert) on the
welded mesh, refusing flips and pinches (link condition), with open borders held by heavy edge planes
and at least 4 faces per part (eyes, claws). A coarser level is only a **new index list over the same
vertex table**, so skin weights, UVs, colours and blendshapes are shared and the GLB grows by the
indices. Loose pieces smaller than `dropSmaller` x the mesh diagonal are left out first, and if single
leaves still hold the budget (a closed leaf cannot collapse below a tetrahedron) the smallest go next.

`Options::lods` writes two levels as `mesh.extras.aiverseLods` (the engine's glTF importer picks them
by screen size): 30 % of the faces below 220 px, 10 % below 70 px. On by default in `kit::bakeAnimal`,
`kit::bakePlant`, `genesis_bake --blend` and `--plant` (fur bakes keep their shell LODs). Earth grazer
13 640 / 4 092 / 1 364 faces, Earth canopy tree 61 456 / 18 436 / 6 144, in under 0.3 s.

## Lofted bodies: birds and the player (`MorphLoft.h`, `MorphHumanoid.h`)

![lofted player (Walk) and Earth bird (Flap)](images/loft-bird-player.jpg)

The SDF mesher cannot yet finish a bird in a game's time budget (dozens of thin feathers), and
per-part tubes (`MorphTubes.h`) give a comb of round feather spikes. `meshLoft(plan)` is a third,
plan-generic mesher for game bakes, milliseconds per body, every face labelled with its part (not a
Q1 surface: parts may overlap):

- **chains**: a child that starts at its parent's last station, bends at most 50° and keeps its
  section within 2x (body → neck → head → beak) is lofted in the same tube, no dome between them;
  stations closer than 0.35 section radii are merged so a short arched neck on an upright body does
  not fold (a part's own last station always stays, so every part keeps faces);
- **vanes**: a `feather` (or `ray`) on a flat parent (radii ≥ 2.5 : 1: wing, tail fan, fin) is a thin
  lanceolate blade in the parent's plane, 1.5x the plan's feather radius wide so neighbours overlap
  like shingles, stacked a little apart along the plane normal so they never z-fight;
- **flat parts** get 16 vertices around (smooth leading edge), round parts 14.

`src/Bake.h` `Options::loft` uses it (one rung, no resolution ladder); `genesis_bake
--loft` adds the motion clips with manoeuvres, so an Earth bird GLB carries Walk, Idle, Flap, Soar,
Hover, Dive, BankLeft, BankRight (~10k faces, ~30 ms). The scenes bake flyers this way
(`Breed::loft`, cache key + "loft").

`humanoidPlan(HumanoidLook)` builds the player figure as a plan from human proportions (the trait
vector's upright biped puts the shoulders on the back of a creature torso): pelvis and chest in one
chained tube, neck, head with a hair cap and eyes, legs ending in one foot "digit" each (so
`bindGait` finds two walking legs), arms that hang above the ground and stay out of the gait; hands with a flat palm, four fingers and
a thumb; a face with eyes, nose, lips, brows and ears (~12k faces, 129 bones).
`bake::bakeHumanoid` adds the gait ladder (Walk, Run, WalkToRun, RunToWalk), Idle, a held Crouch
pose and `armSwing` (each arm swings opposite to its leg, phase read from the hip keys). 1.75 m,
~50 ms. `genesis_export player out.glb [--height M] [--build B]` writes it
for other engines. Test: `morph_loft` (every reference animal lofts without folded faces, bird
feathers are flat vanes, clips present, bakes byte-reproducible).

![player face and hands; bird with legs tucked in Flap](images/loft-player-face-hands.jpg)
![](images/loft-bird-tucked.jpg)

In flight clips (Flap, Soar, Dive, Bank*, Glide*) `tuckLegs` (MorphMotion.h) folds every walking
leg back along the body with the toes trailing; Hover lets them hang halfway. Bake.h applies it to
every bake, so any flyer of any planet tucks its legs. Scene caches key lofted bodies with `kLoftVersion`
(Lineage.h): bump it when the loft mesher or flight clips change.

The player walks upright: `bakeHumanoid` sets `gait::Options::maxCrouch` to 0.03 (default 0.08), so the
stance knee stays at ~6° (was ~21°) and the cadence rises instead. `curlFingers` bends the fingers
toward the palm in every clip (relaxed in Walk/Idle, half fist in Crouch, fist in Run). Face clips
(`faceClips`, move only eyes, brows and lips, meant to be layered over the body clip): Blink (4 s
loop), Talk (1.6 s loop), Smile, Frown, Surprise. `scene::PlayerFigure` blinks always and holds
`expression(name)` on top.

![player faces: rest, blink, smile, frown, surprise, talk](images/loft-player-expressions.jpg)

Plumage: `paintCoat` (MorphCoat.h) colours feathers along their own length: one shade per feather
(seeded; stronger with the mottle pattern), flight feathers on wings and tails darken toward the tip,
stripes and bands become bars across the vane, spots a pale tip spot, display colour on display parts.
The scenes bake every breed with a coat (`scene::dress`, Lineage.h): `coat::derive` of the
breed's plan against a backdrop made from the world reply (soil from rain, plants as foliage,
snow below freezing), so an Earth forest gives green camouflaged birds and another planet its own.

![bird before and after plumage](images/loft-bird-plumage.jpg)

Limitations: overlapping parts (seams show as creases where a leg enters the body); the face clips
are rigid moves of separate parts (no skin deformation around the mouth); the fist in Run still
touches the thigh in places.

## Faces on one skin, fur and feathers (`MorphFace.h`, `MorphFur.h`)

![player expressions, furred quadruped (rest, Threat face, Fear face), bird with feather cards](images/faces-fur.jpg)

**Faces.** Blendshapes (glTF morph targets) move every face vertex by one smooth displacement field,
whatever part it belongs to, so the skin around the mouth stretches with the jaw and the cheeks
bunch up in a smile. Eyes stay rigid on their bones (Blink keeps scaling them).

- `refineFace` (before `makeSurface`): red-green splits around the mouth until faces are finer than
  the lip seam, then **cuts the mouth** along the seam inside its corners (the two copies of each cut
  vertex sit at one place, so a closed mouth is closed). Past the corners the skin stretches over a
  short ramp.
- `addMouthBag` (after fold repair, before unwrap): every lip edge of the cut gets a roof, a floor
  and a back wall running inward along the seam plane, flat inside the head when closed, dark
  (`paintMouth`). Triangles are flat shaded so no corner normal can face backward.
- `faceTargets`: humanoid `jawOpen, mouthSmile_L/R, mouthFrown_L/R, mouthPucker, browUp_L/R,
  browDown_L/R, eyeWide_L/R, eyeSquint_L/R, noseSneer_L/R`; any animal head (plan-generic: head part,
  its eyes, its axis) `jawOpen` (the lower jaw turns about a hinge behind the gape), `snarl`,
  `sniff`, `eyeWide`, `eyeNarrow`. A head with a beak child gets no mouth cut, only the eye shapes.
- Clips: `AnimClip::morphs` (target name → weight per key) become one `weights` channel. Humanoid
  Talk / Smile / Frown / Surprise are weights only (`faceExpressionClips`), Blink stays on bones, so
  `PlayerFigure` layers both. `emotionFaces` adds weights to Fear (wide eyes, panting), Threat (snarl,
  half-open jaw, narrowed eyes) and Curious (sniffing).
- GLB: targets are sparse accessors (only the face rows), `mesh.extras.targetNames`, default weights
  0. Player GLB 3.2 MB with hair (16.5 MB with dense targets).

**Fur and feathers** (`growCoat`, after skinning and the blendshapes): grown in the same vertex table,
with the body's joints, weights and blendshape offsets, so they walk and make faces with the skin.

- Fur: furred faces copied `FurOptions::shells` (10) times along the normal, each an alpha-MASK cut of
  a tapered strand texture (shell t shows strands taller than t). Tips lean along the coat flow
  (backward on trunk and head, down limbs and tail) and sag; roots darker. Length from the coat
  (`lengthM`), shorter on the face, belly and lower legs, at most a quarter of the local radius;
  strand spacing from `featureM`. Hair on a lofted part buried in another part's tube does not grow
  (the forehead under the hair cap); no hair in the mouth (`mouthMask`).
- Feathers: feather-covered trunk, neck, head and tail get contour-feather cards (curved, double
  sided, vane and rachis texture) rooted in the skin and lying back along the flow, area-sampled with
  spacing 0.42 of the feather length.
- LOD: `extras.aiverseLods` on the mesh: half the shells below 260 px, the bare painted body below
  90 px (Renderer3D reads it; other viewers draw the full mesh).
- Flags: `genesis_bake --faces --fur`, `genesis_export asset --faces --fur --coat c.json`,
  `genesis_export player --hair`. Without `--coat`, fur uses the plan's cover with hair 1.2 % of the
  body length. Scenes: creatures always bake `--faces` (bake version genesis-bake/10); fur in
  `genesis_wild` is opt-in with `GENESIS_SCENE_FUR=1` (the shells multiply faces about tenfold and
  their LODs replace the crowd's simplified skinned LODs). The player has hair (cache `player-4-*`).
- Test: CTest `morph_face`. glTF Validator: no errors or warnings.

Limitations: the open mouth has no teeth or tongue and shows the bag's flat-shaded walls; at a wide
gape a sliver past the cut corners can show through; fur is shells (no strand silhouette: edges look
fuzzy, not hairy), no fins for grazing views and no wind; feather cards do not respond to the
plumage pattern beyond vertex colour; USD export carries neither blendshapes nor fur.

## Findings that no mesher can fix (were raised with the owner)

1. Limbs on measurement rays. `tests/morphospace_detail.py` measures every
   part section along ±u/±v from each station. The plan attached limbs close to
   those rays (arthropod a4/a5: 4 mm from a0 station 2.5, limb radius 9 mm), so
   the parent surface there was covered: "missing section a0@2.5 u". Fixed for
   legs by the 45° roots and the hip segments above (biped: upright layout);
   still open on fins, tentacles and plates.
2. Embedded sensors. Sensor roots are at 0.82 of the head radius, tips at 1.04.
   The join loop lies on the head surface, so the measured sensor length differs
   from the plan by most of its length (limit 10 %).
3. Thin blades. Grass, fern, shrub and tree leaves are 5:1 ellipses. An
   isotropic mesher needs 3–29 times the triangle caps there; these references
   now use swept sections with explicit parent openings. Their junction
   shape and section accuracy still need validation.

## Next steps

- Fix edge split in `MorphRemesh.h` (cascades on graded DC fans) to reach the
  equilateral budget, then 0 edges over 30° on animals.
- Sensor and limb join loops: smooth enough to cross each axial plane twice.
- Run the Q1 validators on C++ output for all 28 cases (export is ported, see above).
- Decide items 1–3 above with the owner before claiming Q1.

### Axial animal budget

The default remesher targets 80,000 triangles for animal plans that start
with a body and contain only body, neck, head, tail and sensor parts.
This soft target uses the existing curvature scaling. Other budgets,
including the 30,000 game profile and the MORPH_BUDGET override, stay in
effect. A programmatic budget of 105,000 is the default value. To force
that target for axial plans, set MORPH_BUDGET=105000.

Run `python3 -B tests/morph_axial_budget.py "$BUILD_ROOT/morph"` with the
native Release target. Results on macOS arm64, bake profile with two
threads per export, compared with SDK base 6949b146:

| serpent seed | Original triangles | New triangles | Edges over 30° before / after |
|---|---:|---:|---:|
| 42 | 93,222 | 69,840 | 0 / 0 |
| 43 | 92,960 | 69,834 | 0 / 0 |

All four decoded exports had labels for all six parts, no mesher warnings
and no smoothness errors. The test checks these diagnostics and the
registered triangle cap. Independent section accuracy, ownership boundaries
and the rest of the full Q1 protocol remain unverified here.

### Axial sections and joins

At f2b4ef1e the two serpent GLBs were each a closed component with all
six part labels. The original detail check nevertheless stopped on both at
`missing section a3@2.5 u`. The tail spline had moved a midpoint outside
the thin section around its planned chord.

For axial animals the half-knot now stays within one quarter of the smaller
local radius of the chord midpoint. At pronounced bends between consecutive
parts, the shared ring projects to different widths on the incoming and
outgoing station planes. Where a normal between the two tangents can match
the ratio of first semiaxes, cut the surface on that plane before assigning
owners. Classifying whole triangles by centroid alone gave an ambiguous
join on seed 42. The cut preserves per-face attributes.

Run `python3 -B tests/morph_axial_geometry.py "$BUILD_ROOT/morph"`.
The test matches each oriented triangle from native `surface` exactly once
to a decoded native GLB triangle by float32 position. It remaps the actual
join loops through the UV copies, binds the audit to plan and GLB hashes,
and runs `geometry.validate_q1` with independently generated material
expectations. Unmatched triangles or changed positions fail the test.

| Seed | Triangles | Sections | Worst length error | Worst first / second radius errors | Max / p95 angle |
|---|---:|---:|---:|---:|---:|
| 42 | 69,880 | 126 | 4.80% | 13.00% / 14.86% | 29.78° / 23.59° |
| 43 | 70,014 | 126 | 4.84% | 13.86% / 13.49% | 29.71° / 23.64° |

The integrated Release build measured 69,892 triangles on seed 42 with a 23.57° p95. A repeat produced an identical GLB. The 12-triangle difference from the isolated measurement above remains unexplained.

Both have one closed component, five connected joins, zero intersections
and no smooth edges over 30°. The worst length is the head (a2) and both
worst radii are at the body-to-tail interface (a0 station 0). Seed 42 is
close to the 15% radius limit. These measurements cover the two native
bake exports only. The full reference matrix and transitions remain open.
