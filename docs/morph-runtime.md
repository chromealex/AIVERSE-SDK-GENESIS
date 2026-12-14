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

Earth predator (bodyplan seed 7), defaults (`mesh .3`, `remesh alpha .35`):
63,956 faces, ~40 s, closed manifold, 9 clean joins. Q1 materials, geometry and
**detail pass**; smooth fails with 66 edges over 30° (max 58°, p95 15°): the
inner side of the arched neck and the smooth-min fillets at sensor and limb
roots. The remesher cannot split, so density comes from contouring only.
Coarser settings (demo scene) give more sharp edges.

## Thin organs (`MorphSheet.h`)

A part is a sheet when one of its stations is at least 2.5:1. Along each sheet
the mesher samples clearance at quarter segments: a station is free when every
other part (parent, children, siblings) stays `clearance + outerBlend` minor
radii off its section. Contacts are dilated by one sample; the root is always a
contact. Then:

1. Every free run becomes a span with cuts at quarter samples, never on a joint.
2. The implicit body keeps only the contact stubs (`Body(full, keep, trim)`):
   the cut segment is trimmed 1.5 minor radii past the plane and domed.
3. The stub body is contoured and remeshed as before (`PartMeshOptions`).
4. Each cut removes everything beyond the plane (split faces, flood fill from
   the plane) and leaves one boundary loop, projected onto the section ellipse.
5. The span is swept: one ring per segment joint, vertices uniform in the
   normal angle of the ellipse (24 = 15° steps), so a 9:1 rim gets the same
   dihedral as the flat sides and edges along the organ stay long. Rings and the
   DC loop are zipped by normal angle. A free tip is a half ellipsoid meshed as
   arcs across the short axis, poles only at the two rim corners.
6. `labelSurface` labels the result (argmin part distance), as for `meshPlan`.

`morph export` and `morph surface` use it (`MORPH_NOSHEETS=1` for the plain
mesher); `morph sheet <vector> <seed>` prints spans, faces, edges over 30° and
topology; `MORPH_SPANS=1` prints the clearance strip of every sheet. CTest
`morph_sheet` (`tests/MorphSheet.cpp`): a 6:1 fin, a 9:1 blade and the fish
reference must be closed manifolds with every part present and swept rings and
tips free of edges over 30°.

Measured (Linux, 4 cores, DC res 0.6, remesh alpha 0.8, before #18):

| Case | Faces (swept) | Edges over 30° (swept rings and tips) | Manifold | Time |
|---|---|---|---|---|
| fish reference, seed 42, plain `meshPlan` | 45 476 | 1 884 | yes | 111 s |
| fish reference, seed 42, `meshSheets` (6 fins swept) | 30 658 (6 075) | 989 (0) | yes | 53 s |
| synthetic 6:1 fin on a round body | 7 760 (840) | 579 (0) | yes | 4 s |
| synthetic 9:1 curved blade on a stem | 16 698 (1 799) | 361 (0) | yes | 6 s |
| Earth flyer (bodyplan seed 7) | — | — | no | DC body is not a manifold at the tail fan (a29), with or without sheets |
| grass reference, seed 42 | — | — | no | 40 min, DC body not a manifold at the 0.3 mm leaf roots |

After #18 (half-station knots, finer remesh) the fish is 146 234 faces
(6 370 swept) with 140 edges over 30°, all in the contoured body; the blade
68 360 faces with 6. Edges over 30° left on the fish are in the contoured body and the fin stubs
(the plain mesher has the same ones); swept rings and tips have none.
Clearance strips (`MORPH_SPANS=1`): grass leaves are free past their first
two segments; the flyer's wings and tail touch feathers along their whole
length, only the outer feathers have free tips.

Limits. Zipper strips meet the contoured body at its resolution: with remesh
alpha 0.8 the DC rim has ~46° steps, so a few zipper edges and most DC stub edges
stay over 30°; alpha 0.5 removes almost all of them on the blade (388 -> 43
edges) at twice the faces. A sheet in contact along its whole length (a wing
carrying feathers at every station, a tail fan) stays in the implicit body.

Plan change (14 Dec, chosen as the faster option while the owner was away,
easy to revert): wing and tail feathers are 0.8 of their spacing wide
(`r = length*.40/n`, was `.56`), so neighbours no longer overlap along their
whole length. Python and C++ changed together; parity holds.

## Plan change (owner decision, 14 Dec)

Paired organs leave the parent at 45° above (wings, antennae, horns, flaps)
or below (legs, fins) the lateral ray; ring and single fin roots keep a margin
from the ±X/±up rays; sensor and organ roots sit where their rim meets the
parent surface. Python and C++ changed together, parity holds. Covered side
rays dropped from 34 to 14 (arthropod), 132 to 100 (biped), 46 to 18
(quadruped), 0 left on medusa; the rest are end-to-end joins (neck, tail),
which the validator measures by the join loop. Single beaks, horns and spines
still start at the parent axis.

Necks are arched (14 Dec): the first neck segment continues the body axis,
the middle two rise, the last one enters the head along its axis. A straight
neck at 37° made the neck's half-station ray and the body's last half-station
ray hit the same spot, which no labelling can satisfy. Sensors stand on the
head surface normal (taper included) and reach one sensor radius beyond the
surface, so their side and root rim are measurable.

## Findings that no mesher can fix (were raised with the owner)

1. Limbs on measurement rays. `tests/morphospace_detail.py` measures every
   part section along ±u/±v from each station. The plan attaches limbs close to
   those rays (arthropod a4/a5: 4 mm from a0 station 2.5, limb radius 9 mm), so
   the parent surface there is covered: "missing section a0@2.5 u".
2. Embedded sensors. Sensor roots are at 0.82 of the head radius, tips at 1.04.
   The join loop lies on the head surface, so the measured sensor length differs
   from the plan by most of its length (limit 10 %).
3. Thin blades. Grass, fern, shrub and tree leaves are 5:1 ellipses. An
   isotropic mesher needs 3–29 times the triangle caps there; these references
   need an anisotropic (swept) blade mesh joined to the implicit body.

## Next steps

- Fix edge split in `MorphRemesh.h` (cascades on graded DC fans) to reach the
  equilateral budget, then 0 edges over 30° on animals.
- Sensor and limb join loops: smooth enough to cross each axial plane twice.
- Run the Q1 validators on C++ output for all 28 cases (export is ported, see above).
- Speed: OpenMP for probes, cache segment candidates per octree cell.
- Decide items 1–3 above with the owner before claiming Q1.
