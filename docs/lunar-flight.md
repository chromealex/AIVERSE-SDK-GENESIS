# Lunar descent in the native renderer

The V3 camera follows a single point at Copernicus from a viewing distance of
4,200 km to 2 cm. Distances are measured to the camera target, not altitudes
above a reference sphere. The orbital globe, crater, landing terrain and
regolith share a tangent frame (+X east, +Y outward, +Z south). The smallest
relief, boulders and grains are synthetic. At this scale the NASA maps constrain
the surrounding landscape only. This is a visualization, not a reconstruction
of a spacecraft trajectory or of an individual rock on the Moon.

## Build and fly

From the SDK root, use the full engine pinned by the SDK and an external
build volume. The standalone C++20 project also retains the [V1 stills](lunar-native.md).
The interactive window needs a graphics session. The recorded examples used
Metal and the native AIVERSE runtime.

```sh
cmake -S tools/reproduce/lunar -B "$BUILD_ROOT/lunar" \
  -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT/lunar" --target genesis_lunar_flight --parallel 6
bin="$BUILD_ROOT/lunar/genesis_lunar_flight"
export GENESIS_LUNAR_CACHE="$BUILD_ROOT/lunar-stream"
"$bin" --test
"$bin" docs/lunar
```

With the supplied V4 and V5 elevations, the [default demo](lunar-budget/README.md)
uses adaptive grids and the visible pair of detail maps. It streams prepared
[STRATA pages](lunar-strata.md) automatically. Without them the HUD shows
STRATA OFF and the source meshes draw directly. Set `GENESIS_LUNAR_AUDIT=1` for the older
STRATA path. Its first run cooks geometry and may take several minutes.
Keep the cache outside the checkout and use a fresh directory after changing
the geometry. The adaptive path also uses that directory for compressed mip
chains. It can run without a cache.

InputFlow resolves every interactive
action in the `LunarFlight` context. The window adapter forwards input and
clears held actions on focus loss. The camera test covers remapping, drag
cancellation, approach speed and clipping planes.

| Default input | Action |
| --- | --- |
| Mouse wheel or = / − | Move in or out, suspend cruise |
| Left drag or arrow keys | Orbit the target |
| WASD | Move parallel to the local ground |
| H | Toggle a low horizon view starting 16 m from the target |
| Space | Start or pause approach |
| 1 through 9, then 0 | Travel to the ten capture distances in order |
| M | Toggle regolith MACRO detail |
| Home | Return to the orbital view |
| Escape | Exit |

Navigation lives on the camera entity. Surface and patch entities submit
geometry in that order. Distances use double precision in metres. Renderer
units per metre are `min(1, 200 / distance)`. Vertical field of view narrows
from 0.70 to 0.54 radians on the final approach. A fixed directional light
from the west and a small fill illuminate the scene. The presentation light
intensity rises smoothly from 1.03 to 1.73 between 600 and 16 m. A moving
shadow projection keeps millimetre shadows in range. PRISMA uses its native High/HDR
raster sampling and box resolve on downward shots. With the sky visible it uses temporal resolve with camera jitter. The lighting is illustrative and has no assigned date.

## Reproduce the images and movie

Set the following environment **for offline capture**. Background mode on
macOS prevents desktop window limits from silently shrinking the framebuffer.
To reproduce the archived V3 STRATA path, run `export GENESIS_LUNAR_AUDIT=1` first. Allow about 3.1 GB for the 828 uncompressed RGBA frames.
The encoder and audit tools need Python 3, NumPy, Pillow, FFmpeg with libx264 and ffprobe.

```sh
export AIVERSE_BACKGROUND=1 AIVERSE_BENCH_UNCAPPED=1
"$bin" docs/lunar --capture "$BUILD_ROOT/stops" --size 1600 900
"$bin" docs/lunar --tour "$BUILD_ROOT/tour" --frames 828 --size 1280 720
python3 tools/reproduce/lunar/movie.py --allow-native --frames "$BUILD_ROOT/tour" \
  --output "$BUILD_ROOT/flight.mp4"
```

`--capture` produces frames 00–09 at 4,200,000, 250,000, 50,000, 5,000,
200, 40, 4, 0.65, 0.085 and 0.020 m. Frame 10 repeats the last view with
MACRO switched off. Each stop allows ten frames for residency changes.
For an isolated frame use `--still 0.020 frame.png`. Append `--off` for the
same control or `--no-shadows` to isolate the shadow pass.

Each output directory receives its own `flight.csv` for a tour or stop series.
Angles are radians. Near and far clips are metres. The MACRO toggle reports
intent. The tier and granular counters report encoded model draws. A single
granular MACRO3 draw does not imply full pixel coverage. Other materials can
still record refusals. The terrain columns report the current view and
streaming traffic. At Copernicus, downward views use only the local patch at 4 m and below.

Read the three HUD fields independently. LOD shows the global surface
and regional map levels (0–13). SITE identifies submitted landing terrain
and LOCAL identifies the close Copernicus patch. In new traces, siteDrawn
marks the landing terrain and mapLevel is −1 without a regional map.
lodMin and lodMax can still include the globe behind a site. Archived V3
traces included 14 for the local patch. STRATA reports selected cluster
depths. MACRO reports material tiers used together in a frame. The control frame disables detail on site materials too.

A large terrain primitive can straddle the camera plane. Its conservative projection
then admits detail even if no individual grain is visible. Landing views have a 2 m
minimum target distance and cap the actual materials at MACRO 1. For Copernicus,
the SDK passes twice the focal-plane output pixels per metre to the engine's
projectedDetailMask, allowing for nearer foreground. Its layout 10 threshold is
0.45 pixels for a maximum 45 µm soil grain. The material cap allows analytic
grains only above that threshold. Actual encoding still depends on Renderer3D.
The lunar materials have no separate height map for the MACRO 2 pass.
STRATA cut selection remains independent of these material decisions.

For a landing sequence add `--site A11_LM --east -5` to the capture command and
`--site --allow-native` to check_flight.py. The offset keeps the
camera clear of the module at the final stop. The last close stops use a 2 m minimum
distance. See [ground and return checks](lunar-sites.md).

`--tour` uses cosine acceleration and deceleration over the first and last
6% of the logarithmic approach. It advances exactly once per completed
readback, without stopping at bookmarks. Runtime frame rate therefore does
not set playback speed. The MP4 uses all 828 camera frames at 24 fps and a
36-frame hold on the final view for a total of 36 seconds. There is no
audio or interpolation. The LOD, STRATA and MACRO caption is rendered by the
native application. The script checks the camera trace, stream
format, blank frames and stability of the hold. It lists the largest adjacent
changes in mean brightness and mean absolute luminance difference at 160×90
for manual review. Repeat with `--check-only` to audit an existing encode.
These metrics can miss fine shimmer in the procedural grains. Neither
subpixel features nor graphics backend rounding are expected to reproduce
bit for bit across GPUs.

## Sampling and performance

The [landing demo](lunar-budget/README.md) enables the PRISMA physical sky
in horizon mode or when a corner ray can clear the lunar limb. The vacuum
preset has zero atmospheric scattering, cloud cover and extinction.
With the sky enabled the application requests temporal AA at native resolution.
The default temporal resolve uses 0.5 pixel jitter and 0.86 history weight.
The single-sample control disables this path. Use `--allow-native` when
checking mixed capture sequences.

For ground-only views the application requests two raster samples per axis,
or four per axis for offline shots within 7 m. The adaptive path requests
a budget of at least 8 Mi samples or four sites per output pixel, subject
to the engine limit. Inspect `samplesPerAxis`, `resolved` and `budgetLimited`
in the trace. The [old captures](lunar-return/README.md) predate this change.

Run these in the same graphics session. `--bench` exercises the close-up
interactive path without image readback. The camera visits poses 737–827 of
the 828-frame descent after 12 warmup frames. The program prints elapsed
wall time between frame callbacks, including presentation and any throttling.
This measures throughput on the local setup. It is not a GPU timestamp.
`--single-sample` is the diagnostic control. At oblique angles the analytical
grain shader attenuates grains whose projected size is small. A single
sample per pixel can therefore lose texture near the far edge and show
shimmer as the view approaches. The high quality mode retains the output
resolution and evaluates the same physical grain field at finer footprints.

```sh
"$bin" docs/lunar --bench --size 1600 900
"$bin" docs/lunar --bench --size 1600 900 --single-sample
```

## Audit the descent

Use the complete native tour and MP4 produced above. The extra capture below
only visits the last 96 poses. It preserves the same frame numbers and camera
parameters. For a historical comparison, the first argument of
`stability.py` can also be the V2 tour from SDK revision `6caf2e94`.

```sh
"$bin" docs/lunar --tour "$BUILD_ROOT/single" --start 732 --frames 828 \
  --size 1280 720 --single-sample
python3 tools/reproduce/lunar/stability.py "$BUILD_ROOT/single" "$BUILD_ROOT/tour" \
  --csv "$BUILD_ROOT/stability.csv" --field "$BUILD_ROOT/tour/00827.png"
python3 tools/reproduce/lunar/sharpness.py --frames "$BUILD_ROOT/tour" \
  --video "$BUILD_ROOT/flight.mp4" --csv "$BUILD_ROOT/sharpness.csv"
```

* `stability.py` compares 90 successive pairs with distances from 10 cm to
  2 cm. It checks matching camera poses, identical frame dimensions and
  active granular MACRO3. From each midpoint camera it intersects rays
  with the tangent plane at the landing point, then projects those points
  into both neighbouring views and samples both by bilinear interpolation.
  The central fifth of each axis limits parallax. `MAE` is the mean absolute
  luma difference there, `Contrast` the local two-pixel difference averaged
  across both axes and both views, and `Ratio` their quotient. Lower residual
  at comparable contrast is consistent with reduced shimmer. Relief, moving
  shadow boundaries, visibility and interpolation still contribute.
  Each optional `--field` prints two-pixel contrast in a 3×3 grid over an
  entire PNG so the upper third can be compared with the centre.
* `sharpness.py` analyses every frame on a grid of 8×6 tiles. To keep the
  caption and dark sky out of the statistic it masks the upper-left 420×48
  pixels at 720p and luma outside [24,249]. Every other pixel in each axis
  contributes a probe when all four neighbours at +1 and +9 pixels are valid.
  A tile needs at least 20% valid probes. `fine` reports median tile contrast
  at a one-pixel offset, `ratio` its scale relative to nine-pixel contrast.
  P10 columns report lower deciles, `weakX` and `weakY` locate the minimum
  ratio in zero-based screen coordinates (left to right, top to bottom).
  `spatialDelta` is the maximum absolute difference in contrast ratio
  between adjacent valid tiles sharing an edge. A discontinuity can
  indicate a boundary between maps or a change in terrain.
  The optional MP4 columns repeat the measurements on decoded RGB frames.
  The terminal hold is excluded. Low scores can also indicate smooth
  surfaces or low illumination. Use the reported locations to inspect actual
  images and transitions. These statistics cannot certify optical focus.
  `hudMAE` and `hudTextMAE` measure the per-frame luminance error in the label
  strip, first across the dark backing and then on pixels with source luma
  at least 100. The caption measurements use the 720p layout.

## Measured V3 run

The interactive defaults remain 1600×900. On the reference M3 Ultra with
background rendering and uncapped presentation, the close-up benchmark gave
44.78 ms median, 53.80 ms p95 and 21.9 fps at 2× per axis. The single-sample
control reached 68.1 fps. For a faster preview with the same sampling,
`--size 1280 720` ran at 32.4 fps (30.98 ms median, 35.33 ms p95).
Measurements cover only the terminal approach and depend on GPU, system
load and presentation timing.

The native application captured the final 828 camera frames in one run.
In an earlier trial, switching to 4× at 4 m caused a visible transition.
Starting at 7 m places that change on a surface less sensitive to raster
sampling. At frames 587–588 (around 4 m), the central motion-compensated
error dropped from 6.49 to 2.94 on the 0–255 scale. At the new switch
(frames 564–565) it measured 1.70, compared with 1.65 and 1.52 for the
two neighbouring pairs in the trial.

We inspected the weakest tiles in the first captures. At frame 165 the
rim of the regional relief met a visibly softer globe. Adding an overlapping
terrain chart reduced the largest contrast-ratio jump between neighbours
from 0.266 to 0.078. The weakest tile rose from 0.180 to 0.285. With a
finer procedural normal field on terrain levels 6–10, lower-decile contrast
ratios increased from 0.205 to 0.275 at frame 403 and from 0.227 to
0.289 at frame 458. The extra detail is synthetic.

| Diagnostic | Single sample | V3 capture |
| --- | ---: | ---: |
| Median projected MAE (0–255) | 8.56 | 4.59 |
| Median local contrast (0–255) | 19.85 | 22.16 |
| Median pairwise error/contrast | 0.460 | 0.213 |

For the same 90 camera pairs in V2, median projected MAE was 7.18,
median local contrast 19.14 and median normalized error 0.465. At the
2 cm endpoint of the V3 movie, two-pixel luminance contrast across the
three tiles in the top row measured 33.15, 32.64 and 28.35.

The lowest median one-to-nine-pixel contrast ratio was 0.261 at frame 575
(5.41 m). The weakest lower decile occurred at frame 573 (0.220) and the
weakest individual tile at frame 76 (0.198). The largest change in median
ratio between frames was 0.030 at frame 734. The largest spatial change
between adjacent tiles was 0.559 at frame 740, where a dark rock on the
left borders fine grains. Strong local variation can reflect real edges.

The final MP4 preserved 95.1% of source one-pixel contrast at the lower
decile and 101.3% at the median. Compression can add edge noise and
ratios above one are possible. The maximum text-pixel MAE was 3.23/255.
The clip has no optical depth-of-field effect. The projected grain
footprint, low contrast of smooth slopes, finite map resolution and
compression can still vary the detail visible between locations.
