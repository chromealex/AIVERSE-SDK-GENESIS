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
