# GENESIS gravity prototype · 2026-12-13

Implementation `296b46f1765fa98363137efafad574a236edd676`, branch
`codex/genesis-plugin`, consumer of AIVERSE `c5e0fffd57dd87bfadba64f05ce50342fc02ab11`.
Source boundaries and usage are in [model.md](model.md).

- `src/Genesis.h`, `src/Genesis.cpp`, `src/Profile.cpp`, `src/Plugin.cpp`, `plugin.json` implement
  ECS population state, phenotype mapping, simulation and generation calls.
- `CMakeLists.txt`, `examples/Generate.cpp`, `tests/Check.cpp`, `tests/Package.cpp`
  exercise the native bridge and package generation. `examples/fetch.py`,
  `examples/sources.json`, `examples/bake.py` and `tests/gallery.py` handle the reviewed asset pipeline.
- Documentation includes `ROADMAP.md`, `docs/delivery.json`, nine root READMEs,
  `brand/*.svg`, `docs/gallery.md`, `docs/gallery/*.json` and `docs/gallery/*.png`.

## Local evidence

On macOS, the native consumer check validated 330 skills and the toolchain.
The commands in [model.md](model.md) built both modes in Release. The package
harness used the engine aiversebuild plugin code with and without selection
for six platform names. Both native CTest cases passed using the copied macOS
plugin. Real builds on iOS, Android, Web, Windows and Linux remain untested.

The first primitive-only prototypes failed visual review. They were removed.
An early test assumed every measurement on another planet must fall outside
Earth ranges. The 2 g deer contradicted it. Directional comparison and Earth
measurements are separate checks now. The first Renderbench probe failed
on sample count and then a missing lighting vector. The final example supplies
both. An intermediate build failed during a build-tree change. The final package
and both native executables rebuilt successfully.

Each source downloaded twice and compared byte for byte. Offline GLB bakes at
0, 32 and 192 generations increased in height for all three lines in both
numeric modes. Deterministic Earth GLBs matched a repeated bake byte for byte.
Nine 2048 × 2048 Metal captures made with the available AIVERSE Renderbench
binary, whose precise build revision was not confirmed. All nine pairs passed
`python3 tests/gallery.py "$BUILD_ROOT/grid"` including digests, normals, bounds,
and size comparisons. The Earth stag back measurement was 1.007 m.
The animal and human models remain visibly rendered. Photographic realism is
not independently validated. No animation, Studio integration, catalog release,
geological reconstruction or independent biological prediction has been tested.

Next, compare generated silhouettes to independent multi-view reference photographs
and test anatomical landmarks on additional models before extending the traits.

## GENESIS collection and ecology

Stage `7c88c5ac7895a3bad19c1b4f4d916ca8529901ca`, brand `b384cd646d0a4c4a5028b48b73548fdb0b62d88b`, sample frames `cea3d35`. Catalog revisions `bb7596e` and `25b0240` in AIVERSE-PACKAGES update the nine summaries and preview. No engine changes.

* `src/Genesis.h`, `src/Genesis.cpp`, `src/Profile.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp` add the optional budget and regional anatomy. `tests/Check.cpp` exercises both packaged numeric modes. Release build and CTest passed 2/2. All seven new numeric inputs changed selection independently for the predator test.
* `examples/{bake,collection,fetch,restore}.py` and `examples/sources.json` cover 30 pinned source meshes. `tests/check_collection.py` passed on 30 real frames, 30 geometry digests and 90 gravity bakes. All 30 GLBs matched byte for byte on local replay. `tests/gallery.py` passed on the nine independent anatomy captures. `tests/reference.py` found stature within the reference interval, while outer head spans exceeded it. See `docs/model.md`.
* Metal Renderbench captured each GLB at 2048 × 2048. Its exact build revision remains unknown. Review rejected a row of shrubs, dark foliage and a poorly framed plant. Two alternative large tree downloads timed out. The final set uses smaller assets with complete checksums. Four low plants were recaptured from a higher angle.
* `docs/collection.md`, `docs/collection/results.json`, `docs/ecology.md` and `docs/orbit/` cover the release examples. Changing only orbitMilliAU from 1000 to 1400 reduced energyMilli from 143 to 74 in two tiger renders. `docs/related.md` lists comparisons and proposed next experiments.
* Catalog check passed for 43 packages. The catalog self-test passed. The separate package viewer Pages build failed during WebAssembly configuration on the description commit. The website consumes the published raw catalog, independent of that viewer.

Next measure anatomical landmarks and compare against withheld observations. Full photorealism, living food webs and reconstruction of species origins remain unverified.

## Procedural growth

Tree generation stage `cacadb43260a3fe2ae0eb53bd0fb21332efcfe77`, sample archives `f49a843`.
The plugin method and controls live in `src/Genesis.h`, `src/Profile.cpp`, `src/Plugin.cpp` and `examples/Generate.cpp`. Geometry, export and capture use `examples/grow.py` and `examples/bake.py`. See `docs/growth.md` and `docs/growth/` for measurements and downloads.

* Both packaged numeric modes passed CTest 2/2. Initial compilation rejected narrowing conversion of a rounded fixed-point value. An explicit cast corrected it.
* `tests/growth.py` verified triangle indices, nondegenerate faces, normals, fixed camera, bounds, seed changes and same-mode byte replay. The first run exposed a tilted ground ring. The final regenerated series passed at 0.8, 1 and 1.4 AU with 23, 20 and 16 branches respectively. Across modes the bounds tolerance was 2 mm. Images came from the available Metal Renderbench binary.
* `tests/gallery.py` rechecked nine regional captures. `tests/check_collection.py` passed on 30 distinct source meshes, 30 verified frames and 90 gravity bakes.
* Catalog workflow changes in AIVERSE-PACKAGES `5d35263` and `774138a` corrected the Emscripten version and missing WebGPU configure source. Run 49084650208 built and deployed. Chrome loaded the rock model on cold and repeat visits, 12 selectable entries and no page errors.
* Growth is an illustrative mapping from inherited traits to a predefined tree architecture. The next comparison isolates atmospheric composition while holding orbit fixed.

## Atmospheric composition and crown selection

Stage `dc7697e3d49b32c4c6a2d967a8efcb14255739e9`, sample archives `9b1ca94`. Native mixture checks and the inherited crown shares live in `src/Genesis.h`, `src/Genesis.cpp`, `src/Plugin.cpp` and `src/Profile.cpp`. `examples/collection.py` applies the specimen diet. `examples/grow.py` uses the selected form to change branch angles and spread. See `docs/atmosphere.md` and `docs/atmosphere/` for the setup and measured series.

* CTest 2/2 passed for both numeric modes. `tests/Check.cpp` exercises pressure, inert dilution, gas totals, both forms, inheritance through a change in conditions, and resource propagation to animals and people.
* `tests/atmosphere.py` passed on the three fixed-camera Metal captures and replays. The spreading form began at 500 per mille. After 192 steps it reached 30, 500 or 970 per mille under 180, 420 or 1000 ppm CO₂ respectively. These are illustrative outcomes of preset competing forms.
* `tests/growth.py` passed on the preceding three orbits. `tests/check_collection.py` replayed 90 meshes and checked 30 real frames. All ZIP contents were verified against the captured outputs.
* Next compare alternative crown strategies against observed canopy dimensions and add independent water supply and temperature feedback before interpreting real habitats.
