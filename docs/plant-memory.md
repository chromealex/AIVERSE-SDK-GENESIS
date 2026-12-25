# Native plant meshing memory

Roadmap 3 and 5. The comparison isolates the mesher change from the
animal-only seam correction, using the same arm64 Release build, engine
pin, two worker threads, seed 42, original references and unmodified
`game` or `bake` profiles. The baseline uses the code at `e2957d6d`.
The elapsed times are single runs on a shared machine and can vary with
load. Peak RSS is the operating system's maximum resident set for one
export process, rounded to MiB.

| Reference | Profile | RSS before → after (MiB) | Elapsed (s) | Result |
|---|---|---:|---:|---|
| cactus | bake | 2399 → 775 | 94.94 → 95.20 | Identical GLB, 88,818 triangles |
| shrub | game | 1066 → 684 | 74.21 → 61.09 | Identical GLB, 28,442 triangles |
| grass | game | 2697 → 1236 | 49.88 → 37.68 | Same topology rejection at 2,163,266 contour faces |
| quadruped | bake | 449 → 178 | 9.19 → 10.69 | Identical GLB before animal-specific smoothing, 52,756 triangles |

All contour rounds matched in face and defect counts. Both grass runs
reported 782 nonmanifold edges, 782 flipped edges, 13 duplicate faces and
785 pinched fans with the same attribution to parts. Neither produced a
GLB. [The follow-up](#leafy-plant-exports) measures the eight missing exports.
In particular, the lower-memory `game` runs cannot stand in for the
corresponding `bake` measurements.

## Original contouring measurements

### What changed in memory

- `MorphMesher.h` evaluates one octree level at a time, retaining a
  four-byte decision per cell until it reconstructs the original
  depth-first order. Forced refinement and balancing query new levels
  directly. Each leaf holds its eight corner signs in a byte. A local
  cache of 8,192 entries per worker reuses samples within a block of
  16,384 cells. Eviction recomputes the signed distance. A sample at zero
  still becomes `1e-300` for both signs and interpolation.
- Only leaves contributing vertices need all eight distances. A surviving
  leaf can reuse its previous vertex position. A full rebuild discards
  these indices. The octree goes out of scope before the sheet topology
  check. Triangle, directed-edge and fan checks use separate passes so
  only one table is live at a time.
- `MorphSdf.h` bounds the region where a swept elliptical segment could
  intersect any of a section's 16 clearance samples. This includes
  domed and oblique flat ends. Unbounded cases and surviving candidates
  use the original distance formula. Neither the samples nor the
  clearance threshold changed.

### Reproduce the original contouring comparison

Build the `morph` executable at each revision with the same options. Keep
the executables and scratch directory on the build volume. The opt-in
comparison for macOS and Linux fails on changed bytes, changed contour
counts, a failed export or a peak RSS that does not decrease.

```sh
python3 -B tests/morph_plant_memory.py "$BEFORE" "$AFTER" --scratch "$BUILD_ROOT" --profile bake
python3 -B tests/morph_plant_memory.py "$BEFORE" "$AFTER" --scratch "$BUILD_ROOT" --plant shrub --rebuild
MORPH_SPANS=1 MORPH_PROFILE=bake "$AFTER" sheet morphospace/references/fern.json 42
```

The regular `morph_sheet` test compares bounded and exhaustive clearance
queries at the exact threshold and one representable step above it.
It also checks repeated, reversed and degenerate faces and their
attribution. It passed with incremental refinement and with
`MORPH_DC_REBUILD=1`. Rebuilding the game cactus exported the same
GLB with peak RSS falling from 213.3 to 102.1 MiB. On the game shrub
with full rebuilds, all 16 rounds and GLB bytes matched. RSS fell from
1105.5 to 822.3 MiB and elapsed time rose from 90.08 to 114.70 s.

A separate supervised bake shrub reached 28,361,169 nodes and 8,990,674
contour triangles before the safety stop at 160.7 s. The last RSS sample
was 3762.5 MiB. This is a partial measurement. The process did not finish
topology checks and produced no GLB.

The diagnostic `MORPH_SPANS=1` stops after choosing the swept sections.
In the bake profile, the full clearance logs matched for grass (36
sections of output, 8.21 → 0.30 s) and shrub (80, 67.28 → 1.04 s).
All 770 clearance rows for the 777-part fern matched byte for byte.
Elapsed time was 968.36 → 9.83 s and user CPU time was 729.18 → 4.67 s.
This comparison covers planning only. The later sweep measurements below include the full fern bake.

## Leafy plant exports

On 20 Dec 2026 a macOS arm64 Release build based on `69f7b00a` with the
leafy plant changes completed the eight previously missing exports. The
original dual contouring path could produce pinched fans and repeated
edges when narrow blades and stem stubs were combined. Further volume
refinement had already produced over two million contour faces in game
grass without closing the mesh. The new path uses the parent relation to
attach each blade at a disjoint opening in its parent. It builds sections
on the axes directly, so leaf thickness no longer sets an octree depth.

The table uses the original references, default bake settings, two
mesher threads and sequential execution. Peak RSS is the OS maximum
among the native plan and export subprocesses. Time includes plan
generation, export, the mesh dump, GLB decoding and Python smoothness
checks. Each cell represents one run on a shared machine.

| Reference | Peak RSS 42 (MiB) | Peak RSS 43 (MiB) | Time 42 (s) | Time 43 (s) |
|---|---:|---:|---:|---:|
| grass | 41.9 | 39.7 | 0.55 | 0.54 |
| shrub | 91.1 | 89.6 | 1.39 | 1.42 |
| tree | 141.3 | 155.3 | 2.39 | 2.46 |
| fern | 422.3 | 420.3 | 6.36 | 6.14 |

A separate game export of grass at seed 42 completed in 0.03 s with
19.5 MiB peak RSS, 14,112 triangles, 100 hard corners and no dropped
faces. The geometry changed, so the byte-for-byte comparison above
applies only to revisions using the original contouring path.

```sh
cmake -S . -B "$BUILD_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target morph morph_sheet
ctest --test-dir "$BUILD_ROOT" -R '^morph_sheet$' --output-on-failure
python3 -B tests/morph_plant_exports.py "$BUILD_ROOT/morph" --scratch "$BUILD_ROOT" --limit-mib 2048 --timeout 180
```

The opt-in macOS/Linux driver prints one JSON record per case. It removes
temporary files between cases and polls total process group RSS every
150 ms. Its safety stop can overshoot between samples. A driver or native
timeout is an incomplete measurement. The driver exits nonzero for any
diagnostic issue. All eight exports had [smoothness failures](morph-runtime.md#eight-leafy-plant-exports-macos-arm64-20-dec-2026)
despite complete labels and compliant triangle counts. The lightweight
`morph_sheet` regression checks float32 positions, manifold topology,
positive face areas, both sides of each attachment and preservation
of the grass sections in both profiles at seeds 42 and 43.

## S27 grass smoothness

The previous tuft joined a four-corner stem socket directly to a flat
leaf. On seed 42, 108 of the 109 edges above 30° ran along those sockets.
For leaves on unbranched stems, a quarter-circle lip now turns the stem
wall into a narrow tube. A cubic Hermite centreline bends towards the
blade as its section widens. Short or backward-facing sockets still use
the direct join. The stem rings, leaf stations and 24 samples around a
bake section remain unchanged. The new triangles belong to the blade.

Release measurements on macOS (x86_64 executable on arm64), with the
original `grass.json`, bake profile and two mesher threads:

| Seed | Triangles before → after | Edges >30° before → after | Maximum angle | Bad fan / seam normals before → after | Peak native RSS (MiB) |
|---|---:|---:|---:|---:|---:|
| 42 | 35,928 → 73,944 | 109 → 0 | 27.1255° | 155 / 371 → 0 / 0 | 78.2 |
| 43 | 35,928 → 73,944 | 108 → 0 | 26.3338° | 146 / 348 → 0 / 0 | 80.1 |

All 45 parts were represented within the 120,000 triangle budget.
The original smoothness check on both decoded GLBs found no marked
sharp edges, bad normal lengths or staircases. Maximum fan normal error
was below 0.000003° and seam error was zero. One and two mesher threads
produced identical GLB bytes for each seed. The CTest cases
`morph_sheet` and `morph_q1_matrix_checks` passed. For a focused repeat
after the build above, run

```sh
python3 -B tests/morph_plant_exports.py "$BUILD_ROOT/morph" --scratch "$BUILD_ROOT" --grass-only
```

**Full Q1 geometry remains open.** The topology step still rejects
intersections between separate parts. To compare against `c00c9be5`,
we enumerated all candidate pairs on the decoded GLBs with the original
`integer_grid`, `overlapping` and `forbidden` predicates from
`tests/morphospace_geometry.py`. Counts were unchanged on the same
x86_64 target: 31,347 intersecting triangle pairs across 38 part pairs
for seed 42, and 31,052 across 36 for seed 43. The nine independent
stems p0–p8 share their origin, accounting for all 36 stem pairs.
Seed 42 also has crossing blades p16/p34 and p11/p30. Neither run
introduced a new pair of intersecting parts or a self-intersection
within a part. A common stem base and clearance between blades still
need separate work. The focused command above checks smoothness and
the export budget. The stricter command below stops at the first
intersection.

```sh
TMPDIR="$BUILD_ROOT" python3 -B tests/morph_q1_smooth.py "$BUILD_ROOT/morph" --reference grass
```

## Grass root clearance

For ROADMAP 3 and 5, the native and Python plans move each independent
tiller outwards along its original azimuth. The radius is one stem
diameter per axis, capped at 20% of nominal stem length. This heuristic
applies to pure multi-axis plants with leaves, no ribs, no branch orders
and undivided blades. It keeps seed-dependent directions, leaf sockets
and part IDs. Rebuild cached meshes for those plans. Nearly parallel
shoots or thick stems can still overlap outside the reference cases.

On the nine-axis grass reference, all 36 pairs of root centres previously
coincided. Subtracting both cap radii from each pairwise distance gave a
minimum of −6 mm on both seeds. The 54 mm footprint radius now gives
4.61 mm on seed 42 and 10.28 mm on seed 43. The C++ sheet test checks
this separation in game and bake. For exact triangle counts in the
exported bake, run

```sh
TMPDIR="$BUILD_ROOT" python3 -B tests/morph_grass_geometry.py "$BUILD_ROOT/morph"
```

This regression uses the original Q1 intersection predicates on the
decoded GLB. It now rejects all triangle intersections, including blade crossings. The strict Q1 check above also requires one
connected part graph.

Release x86_64 on macOS, compared with the S27 measurements above.
Seed 42 went from 31,347 to 204 intersecting triangle pairs. The
remaining blade pairs are p11/p30 (114) and p15/p34 (90), the latter
replacing p16/p34. Seed 43 went from 31,052 to zero. Each GLB retained
73,944 triangles, all 45 parts, zero edges over 30° and no smoothness
errors. At this stage Q1 stopped at an intersection on 42 and reported
`detached part` on 43 because the nine stems have separate caps.


## Two-ranked grass blades

For ROADMAP 3 and 5, each tiller in the tuft class above alternates
blades between two opposite directions in its radial plane. The original
seeded angular jitter is added after choosing the side. Other simple
leaves retain the golden-angle spiral. Blade lengths, sockets, seed
addresses and stem placement are unchanged. Rebuild cached tuft meshes.

On macOS x86_64 Release, the decoded bake regression above found zero
intersecting triangle pairs on both seeds, down from 204 on 42 and
unchanged on 43. Both exports kept 73,944 triangles, all 45 parts, zero
edges over 30° and no smoothness errors. The full Q1 detail validator
reports `detached part` on both because the nine capped stems still need
a connected base. The arrangement cannot guarantee clearance for every
combination of traits.

Canonical C++ and Python grass plans matched byte for byte for seeds
0–63 on each architecture separately (x86_64 CLI and arm64 standalone
plan harness). Comparing the x86_64 CLI with arm64 Python produced
last-digit coordinate differences even in the stem paths.
