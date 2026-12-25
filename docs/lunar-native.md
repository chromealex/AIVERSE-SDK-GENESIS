# Visual V1 · Lunar views through AIVERSE

[Native.cpp](../tools/reproduce/lunar/Native.cpp) loads the self-contained
[Moon](lunar/moon.glb) and [Copernicus](lunar/copernicus.glb) models into
AIVERSE. The interactive SDK stays unchanged. This standalone desktop
example has fixed cameras, no inputs, and exits after reading one PNG
from the engine. Each model and its view live in ECS. The native GLB
reader requires embedded data, and the example checks GPU handles for
both base color and the tangent normal map after upload. The
[texture conventions](lunar-maps.md) preserve north, east and relief.

## Reproduce

Use the engine revision from the SDK's AGENTS.md as AIVERSE_ROOT.
BUILD_ROOT is an external build directory. This example needs a desktop
graphics session and an RHI supporting capture. Run from the SDK root.

```sh
cmake -S tools/reproduce/lunar -B "$BUILD_ROOT/lunar" \
  -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT/lunar" --target genesis_lunar_native --parallel 6
mkdir -p "$BUILD_ROOT/frames"
exe="$BUILD_ROOT/lunar/genesis_lunar_native"
export AIVERSE_BACKGROUND=1
"$exe" moon docs/lunar/moon.glb "$BUILD_ROOT/frames/native-moon.png"
"$exe" far docs/lunar/moon.glb "$BUILD_ROOT/frames/native-far.png"
"$exe" copernicus docs/lunar/copernicus.glb "$BUILD_ROOT/frames/native-copernicus.png"
python3 tools/reproduce/lunar/check_native.py --frames "$BUILD_ROOT/frames"
```

The example links the engine runtime separately from the headless SDK
tests. The native check uses Pillow and NumPy. Both GLBs contain their
materials, so this run needs no network access or full-resolution TIFFs.
On multi-configuration generators select the Release configuration and
its executable. The window size is logical. Display scale and window
constraints can change the capture resolution.

## Observed frames

| Output | Mesh triangles | Metal framebuffer |
|---|---:|---:|
| [Near side](lunar/native-moon.png) | 408320 | 2048 × 2048 |
| [Far side](lunar/native-far.png) | 408320 | 2048 × 2048 |
| [Copernicus](lunar/native-copernicus.png) | 524288 | 2560 × 1600 |

Renderer3D submits one model under a directional light with high-quality
shadow maps and no fog. Orthographic cameras face the lunar disk from
+X and −X. The Copernicus camera looks down from about 40° above the
local horizon. A single uniform scale maps 100 km to each world unit
on the globe and 2 km per unit in the crater. Vertical relief receives
the same scaling as horizontal distances. Each view is a separate
lighting setup, with solar declination near +1°. Light intensity and
a small ambient fill are visual choices. There is no common ephemeris,
absolute radiance calibration or atmospheric simulation. The results
show the GLB meshes with finite shadow-map resolution and filtered
textures. The separate cartographic images use another lighting model.

PRISMA applies HDR processing, sharpening at 0.30 and SMAA. The fourth
frame goes through captureNextFrame and the engine's RGBA PNG writer.
Two independent launches per view on the same Metal setup yielded
identical PNG bytes. Recompressing the IDAT stream for distribution can
change file hashes without changing pixels. Other drivers can differ.

[check_native.py](../tools/reproduce/lunar/check_native.py) checks aspect,
opacity, clipping, the absence of uncovered crater corners, the inner
wall shadow and the lit side of each disk. It projects five sites onto
the orthographic views and compares median brightness with samples 14°
north and south. In addition to the three sites from the material check,
the far-side controls are [Mare Moscoviense](https://planetarynames.wr.usgs.gov/Feature/3682)
and [Tsiolkovskiy](https://planetarynames.wr.usgs.gov/Feature/6108).
Local checks rejected horizontal and vertical mirror images of both
disks and the horizontally mirrored crater. These broad visual regression
checks target these fixed cameras and lighting only.
