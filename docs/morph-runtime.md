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
| `MorphSdf.h` | smooth body: spline axis, monotone radii, elliptic cones with domed ends, smooth union | done |
| `MorphMesher.h` | adaptive octree, 2:1 balance, dual contouring on minimal edges, defect-driven refinement | done, closed manifold |
| `MorphRemesh.h` | collapse, flips, tangential relaxation with projection | partial: edge split is unstable |
| `MorphTopology.h` | manifold, orientation and fan checks | done |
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
| flyer | — | — | — | over 10 min: thin wing membranes need the anisotropic blade mesh |

## Plan change (owner decision, 14 Dec)

Paired organs leave the parent at 45° above (wings, antennae, horns, flaps)
or below (legs, fins) the lateral ray; ring and single fin roots keep a margin
from the ±X/±up rays; sensor and organ roots sit where their rim meets the
parent surface. Python and C++ changed together, parity holds. Covered side
rays dropped from 34 to 14 (arthropod), 132 to 100 (biped), 46 to 18
(quadruped), 0 left on medusa; the rest are end-to-end joins (neck, tail),
which the validator measures by the join loop. Single beaks, horns and spines
still start at the parent axis.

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
- Part labels on faces, one connected patch per part, join loops per child.
- Run the Q1 validators on C++ output for all 28 cases (export is ported, see above).
- Speed: OpenMP for probes, cache segment candidates per octree cell.
- Decide items 1–3 above with the owner before claiming Q1.
