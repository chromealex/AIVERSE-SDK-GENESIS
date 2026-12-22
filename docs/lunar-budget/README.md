# Apollo 11 landing site

[Open the WebGL 2 demo](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/).
Use WASD to move, left drag to look around, the wheel to zoom and H to toggle the horizon.
The [web flight](../lunar-web/README.md) starts in orbit. The images and timing data below document the previous site-only build.
The [native build](../lunar-flight.md) includes the orbital descent, other sites and Copernicus.

![Apollo 11 in Chrome](web.png)

## Ground and lighting on Metal

Both views use a 960 × 540 framebuffer and a 16 m target distance. The first is a development capture
before the ground and sky revision. The camera angles are matched approximately. All images are actual
renders without post-capture retouching.

| Earlier | Revised |
| --- | --- |
| [![Early site](before.png)](before.png) | [![Revised site](after.png)](after.png) |

We used [Apollo 11 frame AS11-40-5961](https://commons.wikimedia.org/wiki/File:Apollo_11_AS11-40-5961HR.jpg)
to compare the scale of stones, foreground contrast and falloff towards the horizon.
[AS11-40-5927](https://eol.jsc.nasa.gov/SearchPhotos/photo.pl?mission=AS11&roll=40&frame=5927)
and [AS11-40-5864](https://eol.jsc.nasa.gov/DatabaseImages/ISD/lowres/AS11/AS11-40-5864.JPG)
provide additional views of the surface. The simulation shows the remaining descent stage.
Small rocks, impact bowls, folds, prints and the Sun angle are illustrative.
The photographs show finer irregular structures. Distant crests are still soft in grazing views
and some web silhouettes are angular.

* The pad and its surrounding rings share a compressed 1024² albedo chart with 3.2 mm texels and a 4096² normal chart.
  World-space colour variation and shallow impact rims continue beyond the pad. Pressed areas retain a 0.1 mm sample tolerance.
  The scene adds 14,618 stable fragments with 111,779 triangles. Larger fragments have irregular shoulders.
* Eight insulation panels have 16,384 relief triangles and a fitted tangent frame. The lighting changes with the fold
  direction and view. Only the insignia covers the blanket. The surrounding folds are continuous.
* PRISMA uses a vacuum sky, faint stars and temporal AA in the horizon view. The preset retains a small reflected ground
  contribution. In the 60 × 25 pixel shadow sample starting at (586,368), median 8-bit luma fell from 24 to 2.
  In foreground rectangles (10,364,182,156) and (788,396,158,113), the 80th percentile of absolute horizontal
  neighbour differences rose from 2 to 4 and 2 to 5 codes respectively (Pillow L, rectangles in x,y,width,height).
  These numbers also respond to shadows and noise. They do not measure photographic fidelity.

| Sunlit side | Walking distance |
| --- | --- |
| [![16 m](sun.png)](sun.png) | [![8 m](foil.png)](foil.png) |

## Surface finishes and MACRO

| Web detail | Native top deck |
| --- | --- |
| [![Chrome at 6.5 m](side.png)](side.png) | [![Metal at 8 m](deck.png)](deck.png) |

All ten imported materials now bind colour, normal and metallic-roughness textures.
The web GLB shares 15 images. Each of the eight foil panels gets an oriented 0.576 m
chart, a tension warp and a matching tangent frame. The native hardware check verifies
16 primitives, texture slots and the orientation and density of every blanket cell.
Parts in deep shade remain dark. Brushed finishes and folds are illustrative.

The 16 m horizon view now submits six MACRO 1 draws and zero analytic grain draws.
At 960 × 540 the Copernicus descent uses MACRO 1 at 4 m and 0.65 m, then MACRO 3 at
0.085 m and 0.02 m. [Camera and material selection](../lunar-flight.md) explains
why the landing site stops at MACRO 1. A 120-frame Metal profile at the 16 m horizon view ran at 181.2 fps after warmup.
An earlier masked decal caused per-frame shader compilation during temporal resolve
and reduced throughput to 12.2 fps in the same test. Both builds now trim the
opaque decal geometry to its ink bounds.

## Reproduce

After the [native build](../lunar-flight.md), use a graphics session and an external build folder.
The optional azimuth and tilt offsets are in radians. Append `--single-sample` for the no-AA control.

```sh
export AIVERSE_BACKGROUND=1 AIVERSE_BENCH_UNCAPPED=1
bin="$BUILD_ROOT/lunar/genesis_lunar_flight"
"$bin" docs/lunar --site A11_LM --horizon --still 16 "$BUILD_ROOT/after.png" --size 960 540 --azimuth -.17 --tilt .045
"$bin" docs/lunar --site A11_LM --horizon --still 16 "$BUILD_ROOT/sun.png" --size 960 540 --azimuth -2 --tilt .045
"$bin" docs/lunar --site A11_LM --horizon --still 8 "$BUILD_ROOT/foil.png" --size 960 540 --azimuth -2
```

For the unified player follow the [automatic graphics build](../lunar-web/README.md#virtual-sun-shadows). For WebGL 2 budget comparisons only, with the pinned engine, an active Emscripten SDK, CMake, FFmpeg and Python with NumPy and Pillow, run
`bash tools/reproduce/lunar/web_build.sh`. Serve `$BUILD_ROOT/lunar-web-site` over HTTP. The launcher
uses hashed packs, browser gzip decoding and a single-threaded AIVERSE WebGL build.
It needs no cross-origin isolation. Use a fresh staging directory when publishing.

Chrome at 1280 × 720 reached the lunar-ready mark on GitHub Pages in 3.34 s on the first visit and 0.96 s on the
repeat visit in one trial. The local pair took 1.03 and 0.92 s. The startup files total 5,023,210 bytes before HTTP
compression. A repeated public navigation transferred zero resource bytes excluding HTML.
These times include compilation and rendering and vary with the hardware and network.
All four WASD keys moved the camera. The wheel changed the distance from 10 to 6.498 m.
The console reported a physical sky, temporal jitter and resolve on both visits.

## Native memory before [bounded STRATA](../lunar-strata.md)

Run the following separately from the SDK root. Each tool exits with 1 when a peak exceeds
1,000,000,000 bytes. Use fresh scratch folders.

```sh
python3 tools/reproduce/lunar/measure_flight.py --run "$bin" --out "$BUILD_ROOT/live-check"
python3 tools/reproduce/lunar/measure_demo.py --run "$bin" --out "$BUILD_ROOT/export-check"
```

The [flight measurements](live.csv) include process startup and ten warmup frames.
The two moving routes run for 300 measured frames. The stationary cases run for 60.
The [PNG captures](export.csv) also incur GPU readback and encoding costs.
Both use macOS peak process footprint on M3 Ultra, Metal, 960 × 540. RSS is listed separately.
Each cold run starts with an empty application cache. The warm run starts a new process with that cache.
OS and driver caches remain intact. Browser memory was not measured.

| Peak footprint in decimal MB | Empty cache | Repeat |
| --- | ---: | ---: |
| Orbit to 2 cm, Copernicus | 1279 | 1514 |
| Orbit to 9 m, Apollo 11, 80 m glide | 1108 | 1140 |
| Orbit | 840 | 841 |
| Summit at 64 m | 965 | 961 |
| Apollo 11 at 16 m, downward view | 1016 | 1017 |
| Apollo 11 at 16 m, horizon | 967 | 966 |
| Copernicus at 2 cm | 859 | 858 |
| Apollo 11 at 16 m, downward PNG | 1308 | 1312 |

**The 1 GB target remains open.** Measurements vary with frame scheduling and residency.
The cache reduces loading time but a faster descent can overlap more resources.
The largest cold frame took 2.30 s. Next, isolate the overlap of retiring GPU allocations,
the moving terrain and newly uploaded charts during transitions. Preserve the two moving
routes in the gate. The original [STRATA still measurements](../lunar-craft/README.md)
used a different terrain path, so compare those only to the same downward PNG case.

Validation includes the native camera test, material and geometry checks, chart cache corruption tests,
two 11-stop captures (Copernicus and Apollo 11 with `--east -5`), a site excursion and return,
and a paired temporal AA control at the revised camera angle.
