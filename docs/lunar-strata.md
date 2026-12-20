# Native lunar STRATA

The native demo uses AIVERSE portable STRATA for prepared terrain. A normal
launch uses the existing indexed mesh wherever the cache has no verified
hierarchy and page archive. This keeps first use free of geometry cooking.
`AIVERSE_STRATA=off` forces the original indexed meshes even with a populated
cache. These controls belong to the native flight executable.

## Prepare a route

After the [native build](lunar-flight.md), use a graphics session and the same
external cache for preparation and subsequent launches. The two commands
below prepare Copernicus and Apollo 11 respectively. Change the site ID
to prepare another landing. Each run also writes 11 verification captures.

```sh
export GENESIS_LUNAR_CACHE="$BUILD_ROOT/lunar-stream"
GENESIS_LUNAR_COOK=1 "$bin" docs/lunar --capture "$BUILD_ROOT/summit" --size 960 540
GENESIS_LUNAR_COOK=1 "$bin" docs/lunar --capture "$BUILD_ROOT/apollo" --size 960 540 --site A11_LM --east -5
python3 tools/reproduce/lunar/check_flight.py --adaptive --allow-native --disk --frames "$BUILD_ROOT/summit"
python3 tools/reproduce/lunar/check_flight.py --adaptive --allow-native --disk --frames "$BUILD_ROOT/apollo" --site
"$bin" docs/lunar --site A11_LM
```

The engine validates the source against the cooked hierarchy, then validates
the page archive against that hierarchy. Repeat preparation after geometry
changes. With a missing or invalid archive, a normal run can fall back to
indexed geometry. The audit with `--disk` requires a streamed cut with positive
disk traffic at every site stop and above 4 m on the Copernicus route.

## Geometry and counters

| Source | Index arena ceiling |
| --- | ---: |
| Globe grid for the current anchor | 8 MiB |
| Copernicus crater | 5 MiB |
| Summit grid and rock belt | 20 MiB |
| Landing pad and embedded rocks | 3 MiB |
| Fine pad | 4 MiB |
| Four surrounding rings | 1 MiB each |

The effective ceiling is the smaller of the table entry and the complete
hierarchy's index size. The summit has many pinned roots from its rock belt.
Each source retains its ordinary GPU vertex buffer and original index buffer
for fallback. The table excludes texture, vertex, CPU and renderer allocations.
Loose chips can intersect at seams and remain indexed. Moving ground patches
also remain indexed to avoid cooking on every recenter. At 4 m and closer
the downward Copernicus sequence uses the local material and grain geometry.

The HUD shows depths from the submitted cluster selection. LOD reports
the active map range or site, and MACRO reports material detail. In
`flight.csv`, `nodes` counts selected clusters, `resident` counts resident
nodes and `pages` counts available hierarchy nodes across submitted cuts.
`diskBytes` and `uploadedBytes` are cumulative counters for those sources.
`globeDrawn` distinguishes a distant globe draw from local ring submissions.

## Metal verification

One M3 Ultra run at 960 × 540, 300 measured frames after ten warmup frames,
without PNG readback. The figures include peak process footprint from
`/usr/bin/time -l` in decimal MB. Other local verification ran concurrently
with the indexed measurements, so these are observations of memory use,
not controlled throughput comparisons.

| Route | Empty cache, indexed | Repeat, indexed | Prepared STRATA |
| --- | ---: | ---: | ---: |
| Copernicus, orbit to 2 cm | 1297 | 1261 | 1533 |
| Apollo 11, orbit to 9 m and 80 m glide | 1154 | 1113 | 1563 |

**Both routes exceed the 1 GB goal.** The prepared run reached 74.41 FPS
on Copernicus and 106.17 FPS on Apollo after warmup. The increase in process
footprint with STRATA needs further profiling. On the prepared 40 m Apollo
capture, the selection contained 3,574 of 33,090 nodes with 3,946 resident.
The HUD reported STRATA 0–7 and MACRO 1.

Reproduce the two indexed runs with the existing motion audit. It creates
temporary caches and exits 1 when a run exceeds the budget. The last two
commands use the existing prepared cache.

```sh
python3 tools/reproduce/lunar/measure_flight.py --run "$bin" --out "$BUILD_ROOT/motion" --motion-only
export AIVERSE_BACKGROUND=1 AIVERSE_BENCH_UNCAPPED=1
/usr/bin/time -l "$bin" docs/lunar --tour --profile-motion --frames 300 --size 960 540
/usr/bin/time -l "$bin" docs/lunar --tour --profile-motion --site A11_LM --glide 80 --frames 300 --size 960 540
```
