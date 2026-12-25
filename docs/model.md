# Generate a GLB and a PNG

GENESIS is a project plugin. Its C++ bridge computes a phenotype. The offline example
bakes a static GLB and has AIVERSE Renderbench render that exact file. The game
never downloads content, runs a shell or starts a renderer from a plugin call.

## Build and run

Use the engine revision in [AGENTS.md](../AGENTS.md), CMake 3.22+, C++20, Python
3.10+ with NumPy, FFmpeg and the native AIVERSE
[Renderbench](https://github.com/chromealex/AIVERSE/blob/c5e0fffd57dd87bfadba64f05ce50342fc02ab11/docs/render-benchmarks.md).
Set `AIVERSE_ROOT`, `BUILD_ROOT` and `AIVERSE_BENCH` (the executable).
Run at this repository's root with a fresh external build directory. The explicit
fetch step reads the pinned CC0 models over HTTPS. A change to any SHA-256 stops it.

```sh
cmake -S . -B "$BUILD_ROOT/native" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT/native" --parallel 3
ctest --test-dir "$BUILD_ROOT/native" --output-on-failure
for line in tree deer human; do
  python3 examples/fetch.py "$line" "$BUILD_ROOT/inputs/$line.glb"
  for g in 500 1000 2000; do
    python3 examples/bake.py "$BUILD_ROOT/native/specimens0" "$AIVERSE_BENCH" \
      "$BUILD_ROOT/inputs/$line.glb" "{\"lineage\":\"$line\",\"gravityMilliG\":$g}" \
      "$BUILD_ROOT/grid/$line-$g"
  done
done
python3 tests/gallery.py "$BUILD_ROOT/grid"
```

Each new directory contains `specimen.glb`, `specimen.png`, `scene.json` and
`result.json` with sizes in metres, parameters and hashes. Existing outputs
are protected. Use `specimens1` for float mode. The nine 2048 × 2048 reference
images were captured with Metal. The camera refits each specimen.

## Inputs

| Field | Default | Accepted values |
|---|---:|---|
| lineage | tree | tree, deer, human |
| generations | 192 | 0–512 |
| gravityMilliG | 1000 | 250–3000 in thousandths of Earth gravity |
| temperatureC | 15 | −10–40 °C |
| oxygenPermille | 210 | 120–300 parts per thousand |
| pressurePa | 101325 | 65000–150000 Pa |
| lightPermille | 1000 | 400–1600 relative to reference sunlight |

All quantities are integers. The reference uses rounded
[near-surface oxygen](https://science.nasa.gov/earth/facts/) and
[standard sea-level conditions](https://www.faa.gov/documentLibrary/media/Order/FAA-H-8083-28_Order_8083.28.pdf#page=72).
It does not model geological climate history.

## Ecosystem comparison

The [six-planet experiment](biosphere.md) combines a water reservoir, two energy
strategies, a population history and a procedural tree. Use the `biosphere` method
or [the offline exporter](../examples/biosphere.py) for schema 4. The control
examples below retain their original schemas.

To get every creature for one planet in a single call, use [world](world.md).
Schema 27 bundles the biosphere tree, the shared-ancestor grazer and derived
predators, each with an unchanged recipe, and adds designer controls: seed, style,
creature constraints and a time budget. [world.py](../examples/world.py) bakes the
set; [the Studio plugin](studio.md) lets the AIVERSE agent call it.

## Tree growth

Use [grow](growth.md) to build a new tree mesh from the selected population.
Schema 3 produces a branching recipe. The offline example reads six pinned texture
maps and constructs the entire mesh. The three archived specimens use identical
camera settings. Species identity and branching rules remain predefined.

## Regional generation and ecology

Use [the 30-specimen collection](collection.md) for individual GLBs or whole groups.
The additional bridge method `anatomy` returns schema 2 with five height stations.
Levels and local stretch, width and depth are in ten-thousandths. The baker integrates
a smooth field and transforms normals using the inverse transpose. The optional
[orbital and dietary model](ecology.md) adds two inherited distributions and a
reported energy budget. The legacy experiment below leaves this mode off.

## Selection and generation

Each ECS population stores three independent distributions, reach, support and regional allocation,
over seven inherited values from 0.4 to 1.6. Founders start at 0.4, 1.4 and 1.0 respectively.
For each trait value x, weight its frequency by x / (B + C x²). For reach, B
is relative light for plants or relative oxygen partial pressure for animals
and C is relative gravity. For support, B is gravity times (115 − temperatureC)
divided by 100 and C is 1. Allocation uses the reach resource as B and (115 − temperatureC) / 100 as C. Each tick transfers a small fraction of offspring to
neighbouring classes and normalizes. The transfer fraction per side is 0.030,
0.022 or 0.016 for tree, deer or human respectively. These rules and coefficients
are illustrative. The default has an optimum near 1 by construction.

Use `found` and `step` for a changing environment, or `simulate` for a fresh run.
The bridge methods `simulate` and `generate` return generation, lineage and trait
means in thousandths. `generate` adds four morph endpoint weights in thousandths
and scale and taper factors in ten-thousandths. The offline baker applies a
height-dependent radial change, bends the vertical scaling toward the lower body,
transforms normals by the inverse transpose and preserves UVs, textures and topology.
It accepts one static, unrigged Y-up mesh with dense float positions and normals,
embedded base colour, metallic-roughness and normal maps, no tangents or pre-existing
morphs. Use trusted, visually reviewed models. Texture slots alone cannot prove realism.

GPU-TWIN: exempt — one specimen query updates three seven-entry distributions. Offline
asset conversion runs once per export. No new engine simulation kernel or rendering
backend is installed.

## Interpretation and checks

This is a calibrated demonstration. The supplied tree, deer and adult are known
lineages. Neither the identity of the species nor the origin of humans is inferred.
Gravity modifies proportions. Anatomy, clothing, antlers and leaf details are inherited
from the source art. Outputs are static. Full biological validation, independent
prediction, live planet integration, Studio panels and animated rigs remain open.

The tree height check allows 6% from the pinned asset. Deer length and a cross-section
near the withers are compared with [Virginia DWR](https://dwr.virginia.gov/wildlife/information/white-tailed-deer/).
The human height check uses the [CDC US adult male mean](https://www.cdc.gov/nchs/fastats/body-measurements.htm)
with a project tolerance of 5 cm including shoes and hair. These are size checks
only. A different gravity may still produce an individual measurement inside an
Earth range. Check the direction of change and identical starting assets separately.

## Asset credits

[Tree Small 02](https://polyhaven.com/a/tree_small_02) from Poly Haven,
[White-Tailed Deer](https://grab3d.com/models/animals/deer/) and
[Man in T-Shirt and Jeans](https://grab3d.com/models/characters/man-in-t-shirt/)
from Grab3D are provided under [CC0](https://creativecommons.org/publicdomain/zero/1.0/).
The example embeds the tree textures, moves the branch UVs into channel zero,
uses a cutout for leaves and varies all three meshes. Source file digests are in
[sources.json](../examples/sources.json). These licences apply to the assets.
The SDK code is under Apache-2.0; [LICENSE](../LICENSE) says what covers the rest of the repository.

## Independent reference comparison

[ANSUR II male survey CSV](https://github.com/jocimarcan/antopometric-database/blob/master/ANSUR_II_MALE_Public.csv)
contains 4,082 records. The 5th, median and 95th percentiles for stature are
1648, 1755 and 1870 mm. The regional Earth adult measures 1760 mm with shoes
and hair. The upper 160 mm of the mesh spans 208 × 242 mm, outside the survey
ranges of 146–163 and 188–211 mm for head breadth and length. The mesh includes
hair and ears. These proxies cannot validate anatomical landmarks. This sample
does not represent the entire human population. Reproduce the comparison with
`python3 tests/reference.py "$ANSUR_CSV" "$BUILD_ROOT/earth/human/specimen.glb"`.
