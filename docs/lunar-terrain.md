# Visual V2 · the Copernicus approach

[Gallery and video](lunar-v2/README.md) · [Build, controls and capture](lunar-flight.md) · [Regolith and grain tests](lunar-regolith.md)

## Coordinate and material agreement

The [V1 globe](lunar/moon.glb) and [Copernicus patch](lunar/copernicus.glb) both contain positions in metres. The different scene scales in the V1 renderer were draw transforms. Here the import maps the globe, its normals and tangents into one east/up/south frame at 9.62° N, 20.08° W. The centre of the elevation sample defines vertical zero above the 1,737,400 m reference radius. The grid calculation subtracts this radius in double precision before the final float conversion. The camera scales all geometry together, reaching one renderer unit per metre at 200 m. The orbit and patch entities live in a single camera scene.

The globe uses the measured [LOLA heights and LROC colour](lunar-maps.md) already embedded in V1. For the region, [SLDEM2015](lunar-geometry.md) supplies a second distribution of samples centred on the landing point. For normalized coordinates from −1 to +1 along each axis, the angular offset in degrees is `3 x (0.015 + 0.985 |x|^1.4)`. [landing.py](../tools/reproduce/lunar/landing.py) bilinearly samples the verified crop at these coordinates and packs 513 × 513 little-endian signed integers in half metres. The [landing grid](lunar/landing.i16) is sufficient to fly with the two V1 assets. Finer sampling cannot recover independent observations below the approximately 59 m source spacing. The following optional check uses the downloaded V1 crop.

```sh
mkdir -p "$BUILD_ROOT/grid"
python3 tools/reproduce/lunar/landing.py --data "$DATA" --out "$BUILD_ROOT/grid"
cmp docs/lunar/landing.i16 "$BUILD_ROOT/grid/landing.i16"
```

[Terrain.h](../tools/reproduce/lunar/Terrain.h) reprojects the regional texture coordinates and eases the detailed normal map out near its border. The inner 14 km chart interpolates the measured elevation, surface colours and slopes. The centred chart uses more vertices near the target and blends in GEN noise and a rocky substrate. Its edge overlaps the regional surface. Hidden margins are deliberately displaced beneath the finer surfaces. Height in an overlap, the local tangent bed and all sub-resolution texture are presentation choices. The modified meshes should not be used for topographic measurements.

An outer belt of 1,696 modelled rocks rests on the interpolated triangles. The 32 m close-up patch adds 670 individually placed rocks. TerraWeave supplies the native rock shape and scatter tools. PRISMA processes the resulting image. The target is a fixed point on the mountain, with illustrative sunlight. There is no attempt to identify a specific lunar sample. The camera can expose soft map detail on kilometre scales and slight colour changes where the metre-scale bed takes over. Individual grains can shimmer during motion.

## Geometry residency

| Distance to target | Geometry selected by this sample |
| --- | --- |
| Above 420 km | Globe and crater via STRATA |
| Above 22 km through 420 km | Full globe mesh beneath the streamed crater, protecting the contact rim from coarse cluster silhouettes |
| Above 2.2 km through 22 km | Streamed crater |
| Below 1,000 km through the approach to 4 m | Overlapping landing chart with belt |
| At 200 m and closer | Rock and regolith patch, drawn alone at 4 m and closer |

The bands overlap. The camera frustum drives the engine's portable STRATA cut, using a 0.9 pixel threshold and 0.12 hysteresis. The application collects residency demands before submitting model draws. Each source requests an index arena bounded by 10 MiB and its actual index size, with a 1 MiB incremental transfer budget. On-disk pages are enabled with `GENESIS_LUNAR_CACHE`. The loader discards the archived CPU indices after the stream opens. The V1 source meshes, textures, landing and near geometry remain resident. Thus only selected index pages stream. The cache is derived data, disposable between releases. Do not start simultaneous cold cooks in a shared directory. Set `AIVERSE_STRATA=off` for the diagnostic direct-mesh path.

The frame traces report terrain draws, selected cluster count, available clusters, resident nodes, requested index demands and triangles of the terrain sources including the landing belt. The near patch reports through separate MACRO counters. The STRATA flag is true if at least one source submits a streamed model. Early residency can vary with disk scheduling. Byte counters sum cumulative traffic over the currently selected streamed sources, so leaving a band can lower a counter. These numbers do not estimate frame rate or total GPU memory. Cold preparation can take several minutes. First draws may stall on pipeline compilation.

GPU-TWIN: exempt — importing presentation assets, assembling static mesh charts and scheduling renderer submissions are one-time authoring and control work in an SDK sample. The existing engine owns GPU rasterization, lighting and MACRO shading. This sample adds no engine solver or authoritative simulation.

## Reproduction checks

Run the following from the SDK root with NumPy and Pillow. Use the same command with the fresh capture folder in place of the archive. Optional `--archive DIR` re-encodes the PNGs losslessly, verifies all decoded channels and copies the camera trace.

```sh
python3 tools/reproduce/lunar/check_flight.py --frames docs/lunar-v2 --disk
```

The check validates the landing grid digest, ten distances, the extra no-detail control, near and far planes, dimensions, visible variation, residency activity and identical control pose. Seven negative controls reject missing nodes or residency, an incorrect scale, missing granular detail, unexpected detail in the control, a shifted pose and a duplicated control image. The published 2 cm pair has mean absolute RGB difference 25.533 on a 0–255 scale.

The [tour trace](lunar-v2/tour.csv) contains 828 camera frames. Of these, 332 submitted STRATA geometry and 288 registered a granular MACRO3 draw, including all 240 frames from 4 m to 2 cm. Materials without a MACRO profile, such as the rocks, can correctly produce `appearanceDisabled` counts. Distant grains can record `screenDetail`. The archived trace keeps those counts. The [36-second video](lunar-v2/flight.mp4) adds a final 36-frame hold. At 160 × 90, adjacent decoded frames changed mean luminance by a median 0.238 and maximum 2.12 levels, and the maximum held-frame mean absolute error was 0.199. Frame averages do not detect every local seam. The checks included visual review at intermediate distances.
