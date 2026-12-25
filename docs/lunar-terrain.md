# Visual V3 · lunar detail across the frame

[Flight and controls](lunar-flight.md) · [Native frames](lunar-v3/README.md) · [Regolith](lunar-regolith.md)

This page describes the historical STRATA path, selected with
`GENESIS_LUNAR_AUDIT=1`. See [adaptive grids and residency](lunar-budget/README.md)
for the current default.

## Coordinate agreement

[Terrain.h](../tools/reproduce/lunar/Terrain.h) imports the V1 [globe](lunar/moon.glb) and [Copernicus patch](lunar/copernicus.glb) into one east, up, south frame. Both store positions in metres. Latitude 9.62° N and longitude 20.08° W set the origin. Its sampled height sets zero above the 1,737,400 m reference radius. The camera scales all geometry together, reaching one world unit per metre at 200 m. Every tile stays fixed relative to the terrain when the camera rotates or moves.

The soft ring in V2 joined materials of different brightness and sharpness around the landing point. In V3 the crater, summit mesh and outer regolith use a common chart and common exposure at the same time. The user can pan a test shot 8 km east. The measured normal field and synthetic texture move with the ridges. No radial screen mask or post-capture sharpening enters the comparison.

* The globe uses a 6144 × 4096 texture with 2048 × 2048 texels reserved for a 27° inset around the regional mesh. The remapped boundaries coincide with globe vertices. A second 4096² pair, `basin`, covers 393.216 km outside and within the crater. Its 96 m grid uses the same slope bands as the local 48 m map. A native transparent pass extends the regional finish across the outer rim and tapers out over the surrounding plains. Its samples end at the edge of the inset. The coverage depends only on geographic position.
* The crater reuses [landing.i16](lunar/landing.i16) and the [V2 sampling convention](../tools/reproduce/lunar/landing.py). A second 1025² [height chart](lunar/v3/summit.i16) samples the central 30 km. Away from the contact pad the grid spacing is 39 m. The [source](lunar-geometry.md) resolves about 59 m. Extra vertices interpolate existing measurements. The inner graded grid supports the contact with the 32 m rock bed. There are 2,064 modelled stones on the landing mesh and another 1,701 on the patch.
* Fourteen regional charts pair colour with east/north tangent normals. Chart `i` spans `196608 / 2^i` metres. Texel width is 4096 at levels 0–1, 3072 at 2–3 and 2048 thereafter. During import, normal textures 6 through 10 receive an extra 4096² synthetic facet band. The basin map receives an 8192² normal field. A bilinear enlargement preserves the underlying slope and another layer of the same GEN process contributes smaller features. This uses about 432 MiB of extra RGBA8 level-zero storage across those six textures, before mipmaps. The selector bounds the visible footprint using field of view, aspect, pitch, azimuth and displacement of the target over a tangent plane. A lower bound protects the edges. At grazing angles or on an extreme aspect ratio the rectangular estimate can be conservative or incomplete.
* [LOLA, SLDEM and LROC](lunar-maps.md) supply terrain and colour. Synthetic sub-grid slopes share spatial frequencies across successive charts. The authoring pass wraps both the roughness and rolled microcrater edges before taking derivatives. An additional seeded GEN facet band enters the normal textures before native mip generation. Slopes, colour compression, hidden skirts, local flattening, relief below the source resolution, individual stones and analytic grains serve the picture. The result cannot identify a measured stone or determine actual landing safety.
* Where detail levels overlap, a native transparent draw of the previous material fades over the new opaque material on the same vertices. The pass is limited to the ground. Each crossover spans the whole octave until the next map takes over, so every pixel changes continuously with distance at any zoom speed. The price is a softer image in the first half of each octave, where the coarser map still dominates. Opacity is capped at 0.985 to avoid the opaque draw path. Between 8 and 4 m the same mechanism fades the terrain finish, including any remaining coarser map, over the local MACRO profile. The coarser overlay is lifted by 20 µm so that the transparent sort draws it last. At 4 m the view fits within the near patch. Only grain and rock detail remains. These transitions reduce visible changes. Small features can still shift, or soften briefly during a blend.
* On the original 6.88 km shot, the rear slope rises by about 710 m in 1.2 km. Its projection occupies about 15 vertical pixels. The camera now rises smoothly by up to 0.38 rad, returning to its former path below 950 m. The additional angle is zero above 38.6 km and reaches its plateau between 11.6 and 4.2 km. Both ends of each logarithmic ramp have zero angular velocity. Use `--v2-pitch` for direct comparisons in that band. Strong foreshortening at glancing angles remains physical.

## Telemetry and residency

The native [HUD](../tools/reproduce/lunar/HUD.h) draws after PRISMA resolves. Each caption reports the minimum and maximum active values. There may be gaps between the endpoints. OFF corresponds to an empty range, encoded as −1 in the traces.

| Field | Source |
| --- | --- |
| LOD | Scene layer numbers. The global and widest regional chart share level 0. Regional levels 1–13 narrow the footprint. Layer 14 is the local rock bed. The envelope includes simultaneous draws and the overlapping map. |
| STRATA | Actual selected hierarchy depths, root 0. The sample enables frontier capture on each PortableSource and calls summarizeSelectionDepth after a successful prepareModel. Failed preparations use the direct mesh. Counts of resident pages and selected nodes have separate columns. |
| MACRO | Indices 1–3 with nonzero draw counts in Renderer3D. A tier signals a submitted material. It need not cover every pixel. The M toggle controls permission. The tier can remain OFF while permission is on. |
| oldWeight, fieldWeight | Opacity of the previous chart and contribution of the regional material during handoff to the local substrate. |
| samplesPerAxis, resolved, budgetLimited | PRISMA raster supersampling chosen at runtime. |

The globe streams down to 420 km. At lower distances it uses the full mesh until 22 km. The crater streams to 2.2 km. The summit mesh appears below 1,000 km. The near patch joins at 4 km. The three surfaces have overlapping skirts. The engine selects geometry at a 0.9 px projected threshold with 0.12 hysteresis. Each streamed source uses up to 10 MiB of index pages with a 1 MiB incremental transfer budget. Model textures and the summit geometry are resident. Allow a few minutes for a cold STRATA cook. Use a separate `GENESIS_LUNAR_CACHE` for each version, outside the checkout. Avoid two simultaneous writers. `AIVERSE_STRATA=off` forces the direct mesh for diagnosis.

GPU-TWIN: exempt — importing presentation assets, assembling static mesh charts, scheduling draws and reporting telemetry in an SDK example. The engine owns rasterization, lighting, supersampling and MACRO detail. No simulation or GPU algorithm has been added to the engine.

## Reproduction

The flight archives only final images, telemetry and input assets. V2 can be rebuilt separately. With the preceding and current sets of 828 lossless frames, the nine-zone check samples horizontal differences at one and nine pixel spacing. It excludes the HUD and pixels outside luminance codes 24–249. It leaves entries empty when fewer than 20% of a zone qualify. The independent two-axis tile check is in the [flight notes](lunar-flight.md).

```sh
python3 tools/reproduce/lunar/descent.py --compare "$V2_FRAMES" "$V3_FRAMES" "$BUILD_ROOT/zones.csv"
```

The checked-in [map hashes](lunar-v3/maps.csv) cover the runtime textures and height grid. A second generation needs the V1 full-resolution cache containing `albedo.jpg`, `normal.png`, `ldem_64_uint.tif` and `copernicus.f32`. Different JPEG encoders can vary. Ordinary flight needs only the repository assets.

```sh
python3 tools/reproduce/lunar/detail_maps.py --data "$DATA" --out "$BUILD_ROOT/charts"
python3 tools/reproduce/lunar/check_flight.py --frames docs/lunar-v3 --disk
python3 tools/reproduce/lunar/descent.py
export AIVERSE_BACKGROUND=1 AIVERSE_BENCH_UNCAPPED=1
"$bin" docs/lunar --still 38652.3318968 "$BUILD_ROOT/215.png" --size 1280 720
"$bin" docs/lunar --still 38652.3318968 "$BUILD_ROOT/east.png" --east 8000 --size 1280 720
"$bin" docs/lunar --still 6883.23675337 "$BUILD_ROOT/285.png" --v2-pitch --size 1280 720
```

[descent.py](../tools/reproduce/lunar/descent.py) checks matching trajectories, every caption range, supersampling, nine full-frame horizontal differences, small high-frequency windows on either side of the translated target and one negative control with duplicated frames. The luminance diagnostic excludes the title strip and includes shadows. Greater local contrast can also come from synthetic texture. Check the neighbouring slopes and [video](lunar-v3/flight.mp4) for stability. Reproduce the [historical V2 series](lunar-v2/README.md) with the source at `6caf2e94`.

## Streamed region and whole-Moon base

With an engine that has STRATA mesh pages, two grids replace the V1 meshes
and stream their clusters wherever the camera looks:

| Grid | Source | Size | Build |
| --- | --- | --- | --- |
| `docs/lunar/v4/region.i16` | SLDEM2015 crop, ±3° around Copernicus | 2049², about 89 m | `region.py` |
| `docs/lunar/v5/globe.i16` | LOLA LDEM_16 v3.1, whole Moon | 5760 × 2880, about 1.9 km | `globe.py` |

```sh
python3 tools/reproduce/lunar/globe.py --out docs/lunar/v5
```

The globe grid keeps the moon.glb frame and charts, adds a row at each pole
and a seam column, and shades from normals over ±3 cells so coarse clusters
do not streak. Its first run cooks about 1.7 GB of STRATA hierarchy and a
1.2 GB compact mesh-page archive into `GENESIS_LUNAR_CACHE`.
