# Lunar descent in the native renderer

The V2 camera follows a single point at Copernicus from a viewing distance of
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

The first run cooks STRATA geometry and may take several minutes. Use the same
cache for repeat runs of this version. InputFlow resolves every interactive
action in the `LunarFlight` context. The window adapter forwards input and
clears held actions on focus loss. The camera test covers remapping, drag
cancellation, approach speed and clipping planes.

| Default input | Action |
| --- | --- |
| Mouse wheel or = / − | Move in or out, suspend cruise |
| Left drag or arrow keys | Orbit the target |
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
shadow projection keeps millimetre shadows in range. PRISMA uses HDR,
sharpening and SMAA. The lighting is illustrative and has no assigned date.

## Reproduce the images and movie

Set the following environment **for offline capture**. Background mode on
macOS prevents desktop window limits from silently shrinking the framebuffer.
Leave STRATA enabled. Allow about 3.1 GB for the 828 uncompressed RGBA frames.
The encoder needs Python 3, NumPy, FFmpeg with libx264 and ffprobe.

```sh
export AIVERSE_BACKGROUND=1 AIVERSE_BENCH_UNCAPPED=1
"$bin" docs/lunar --capture "$BUILD_ROOT/stops" --size 1600 900
"$bin" docs/lunar --tour "$BUILD_ROOT/tour" --frames 828 --size 1280 720
python3 tools/reproduce/lunar/movie.py --frames "$BUILD_ROOT/tour" \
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
streaming traffic. Below the terrain cutoff the patch is drawn alone.

`--tour` uses cosine acceleration and deceleration over the first and last
6% of the logarithmic approach. It advances exactly once per completed
readback, without stopping at bookmarks. Runtime frame rate therefore does
not set playback speed. The MP4 uses all 828 camera frames at 24 fps and a
36-frame hold on the final view for a total of 36 seconds. There is no
audio, interpolation or overlay. The script checks the camera trace, stream
format, blank frames and stability of the hold. It lists the largest adjacent
changes in mean brightness and mean absolute luminance difference at 160×90
for manual review. Repeat with `--check-only` to audit an existing encode.
These metrics can miss fine shimmer in the procedural grains. Neither
subpixel features nor graphics backend rounding are expected to reproduce
bit for bit across GPUs.
