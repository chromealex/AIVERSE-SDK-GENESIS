# Apollo 11 landing site

[Open the WebGL 2 demo](https://chromealex.github.io/AIVERSE-SDK-GENESIS/).
Use WASD to move, left drag to look around, the wheel to zoom and H to toggle the horizon.
The web build opens directly at the descent stage. It covers the local site.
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
  direction and view. There is still a visible rectangular insignia panel.
* PRISMA uses a vacuum sky, faint stars and temporal AA in the horizon view. The preset retains a small reflected ground
  contribution. In the 60 × 25 pixel shadow sample starting at (586,368), median 8-bit luma fell from 24 to 2.
  In foreground rectangles (10,364,182,156) and (788,396,158,113), the 80th percentile of absolute horizontal
  neighbour differences rose from 2 to 4 and 2 to 5 codes respectively (Pillow L, rectangles in x,y,width,height).
  These numbers also respond to shadows and noise. They do not measure photographic fidelity.

| Sunlit side | Walking distance |
| --- | --- |
| [![16 m](sun.png)](sun.png) | [![8 m](foil.png)](foil.png) |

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

With the pinned engine, an active Emscripten SDK, CMake, FFmpeg and Python with NumPy and Pillow, run
`bash tools/reproduce/lunar/web_build.sh`. Serve `$BUILD_ROOT/lunar-web-site` over HTTP. The launcher
uses hashed packs, browser gzip decoding and a single-threaded AIVERSE WebGL build.
It needs no cross-origin isolation. Use a fresh staging directory when publishing.

Chrome at 1280 × 720 reached the lunar-ready mark on GitHub Pages in 3.18 s on the first visit and 0.84 s on the
repeat visit in one trial. The local pair took 1.07 and 0.88 s. The startup files total 4,297,925 bytes before HTTP
compression. A repeated public navigation transferred zero resource bytes excluding HTML.
These times include compilation and rendering and vary with the hardware and network.
All four WASD keys moved the camera. The wheel changed the distance from 10 to 6.499 m.
The console reported a physical sky, temporal jitter and resolve on both visits.

## Native memory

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
| Orbit to 2 cm, Copernicus | 1205 | 1445 |
| Orbit to 9 m, Apollo 11, 80 m glide | 1615 | 1470 |
| Orbit | 845 | 842 |
| Summit at 64 m | 964 | 960 |
| Apollo 11 at 16 m, downward view | 1010 | 1014 |
| Apollo 11 at 16 m, horizon | 959 | 959 |
| Copernicus at 2 cm | 858 | 855 |
| Apollo 11 at 16 m, downward PNG | 1308 | 1305 |

**The 1 GB target remains open.** Measurements vary with frame scheduling and residency.
The cache reduces loading time but a faster descent can overlap more resources.
The largest cold frame took 2.28 s. Next, isolate the overlap of retiring GPU allocations,
the moving terrain and newly uploaded charts during transitions. Preserve the two moving
routes in the gate. The original [STRATA still measurements](../lunar-craft/README.md)
used a different terrain path, so compare those only to the same downward PNG case.

Validation includes the native camera test, material and geometry checks, chart cache corruption tests,
two 11-stop captures (Copernicus and Apollo 11 with `--east -5`), a site excursion and return,
and a paired temporal AA control at the revised camera angle.
