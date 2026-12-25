# Spacecraft on the Moon

![Models in Blender](blender.jpg)

The web demo uses 17 models built in Blender: the Apollo rover, Lunokhod,
Yutu, Pragyan, nine landers and four Apollo experiments. The scripts in
[hardware](../../tools/reproduce/lunar/hardware) author them at the published
dimensions and store them as [GLB files](../lunar/craft/hardware) that open in
Blender. Part names carry the finish. The web build adds the shared material
maps and checks that every wheel and footpad touches the ground. Small parts,
blanket folds and cable runs are illustrative. The Apollo descent stage keeps
its NASA mesh. The native viewer still draws the earlier procedural models.

```sh
pip install bpy numpy
python3 tools/reproduce/lunar/hardware/build.py            # or: build.py lrv yutu
```

These are native AIVERSE captures with PRISMA on Metal. The terrain and
the smaller hardware details are illustrative. The Apollo descent stage
starts with the NASA mesh described in [landing sites](../lunar-sites.md).

| Apollo 11 before | After |
|---|---|
| ![Reference view](before.png) | ![Updated descent stage](after.png) |

[Apollo 11 at 12 m](A11_LM.png) · [Chang’e 3 at 12 m](ChangE3.png) · [Surveyor 7 at 11 m](Surveyor7.png)

These additional stills use 1280 × 720. The apertures and shadows remain
very dark on Chang’e 3. Reflected light from the lunar soil is still
approximate. The sharp shadow boundary at 4 m near Apollo 11 from the
[previous check](../handoff.md) remains open.

## What changed on the spacecraft

The top of the descent stage now has a closed central blast shield, four
separation fittings, layered insulation and retaining seams. The legs have
pad sockets, rim and collar details. The ladder and nozzle have additional
supports and edge geometry. See the [Apollo News Reference](https://www.nasa.gov/wp-content/uploads/static/history/alsj/LM04_Lunar_Module_ppLV1-17.pdf#page=9)
for the structural layout. The blanket pattern, wear and small hardware
are approximations. The [Apollo 11 retroreflector](https://ilrs.cddis.eosdis.nasa.gov/missions/satellite_missions/current_missions/ap11_reflector.html)
has 100 recessed apertures with individual sleeves. This represents the
Apollo 11 and 14 arrangement. Apollo 15 used a larger array.

The 47,344-triangle NASA bake gains 12,224 triangles at load time.
The common landing gear now has ribbed pads and collars on the struts.
Chang’e gains deck rails and camera details. Surveyor gains tank mounts
and additional structural members. Both remain procedural approximations.

Two generated 1254 × 1254 images supply the [fold pattern](../lunar/craft/foil/folds.png)
and [enamel surface](../lunar/craft/enamel.png). The material builder adds
seam edges and retaining tabs, recomputes tangent frames and packs
metalness and roughness once. The older double scaling saturated these
channels. The visible fold contrast includes a baked reflection cue.
Real-time reflections of neighbouring objects remain future work.

Gold and silver insulation share one 2048² set. The six other finishes
use 512² sets. Each set has colour, tangent normal and packed material
maps. Together those 21 RGBA8 maps occupy 66 MiB before mip levels if
resident uncompressed. This estimate excludes model-specific images,
the terrain and driver allocations. The generated inputs are decoded
during material creation and do not become extra GPU samplers.

## Reproduce the checks

These measurements describe the earlier build. Use the [native flight build](../lunar-flight.md)
and its cache settings. The [current demo](../lunar-budget/README.md) has a separate profile.

```sh
cmake --build "$BUILD_ROOT/lunar" --target genesis_lunar_hardware genesis_lunar_materials
"$BUILD_ROOT/lunar/genesis_lunar_hardware" docs/lunar/craft/lm.glb
"$BUILD_ROOT/lunar/genesis_lunar_materials" docs/lunar
export AIVERSE_BACKGROUND=1 AIVERSE_BENCH_UNCAPPED=1
"$bin" docs/lunar --site A11_LM --still 16 "$BUILD_ROOT/after.png" --size 960 540
"$bin" docs/lunar --site A11_LM --check-ground --still 16 "$BUILD_ROOT/return.png" --size 960 540
```

The material check requires both generated inputs and verifies the shared
insulation references, image dimensions and roughness ranges. The hardware
check inspects the actual model after geometry generation, including
triangle indices and tangent frames.

## Peak memory

Both rows of the [recorded measurements](memory.csv) use the same Metal
device, a populated STRATA cache, 18,291 pages and a 960 × 540 A11_LM
still at 16 m. Run 1 uses the build from 2b8f5f44. Run 2 includes the
updated geometry and materials. The columns use decimal GB below.

| macOS process measure | Before | After | Reduction |
|---|---:|---:|---:|
| Peak footprint | 5.127 GB | 3.825 GB | 25.4% |
| Maximum resident set | 6.267 GB | 4.448 GB | 29.0% |

These counters measure different aspects of the same process. Do not
add them or infer dedicated GPU allocations. Elapsed time from launch
through exit was 26.94 s and 14.24 s in these runs. A repeat on the new
build took 13.89 s with a 3.839 GB footprint. The comparison does not
measure frame rate, cold cooking or a long interactive session.

The main peak came from retaining the original globe mesh while reading
and decoding the STRATA hierarchy. The new reader allocates the file
buffer once. When a uniform grid has a disk page archive, the cooked-only
reader releases source vertices and indices after computing the cache key.
If the data cannot be used, initialization retries from the original mesh.
The order of key computation and the read callback must be rechecked
on engine upgrades. Texture loading also decodes one source at a time.

To repeat after populating the cache, run on macOS

```sh
GENESIS_LUNAR_AUDIT=1 python3 tools/reproduce/lunar/measure_memory.py --run "$bin"
```

The check rejects a cache rewrite, unexpected camera size, missing
STRATA pages and failed Metal pipelines. A separate recovery test
omitted the Copernicus hierarchy but kept its page archive. The renderer
rebuilt all 157,316 clusters. The final return check preserved 392 stones
and 3,873 marked cells. Between settled stills, 59 of 518,400 pixels
changed with a peak channel difference of 12/255. The mean absolute
channel difference was below 0.0002 on the 0–255 scale.
