# Visual V1 · Earth's Moon

[See the Moon and download both GLBs](lunar/README.md) · [Run the AIVERSE example](lunar-native.md)

This starts a separate visual series in GENESIS. The primary views are
captures of the distributed models inside AIVERSE Renderer3D and PRISMA.
The three cartographic reference plates below use the original elevation
rasters. At the limb or inside a deep shadow, differences are expected
between a compact relightable mesh and a ray traced through the source
heights.

## What is measured

The [NASA CGI Moon Kit](https://svs.gsfc.nasa.gov/4720/) supplies a
27,360 × 13,680 LROC colour composite and a 23,040 × 11,520 LOLA elevation
grid. [SLDEM2015](https://pgda.gsfc.nasa.gov/products/54) adds LOLA and
SELENE/Kaguya terrain at 512 samples per degree around Copernicus.
The [maps](lunar-maps.md) and [geometry](lunar-geometry.md) notes give
the source URLs, filtering, checksums, credit and registration checks.

The models preserve metric height over a 1,737,400 m radius. The renderer
uses the radius and solar constants of the SDK's
[Sun–Earth–Moon preset](../tools/reproduce/systems/Dynamics.h). The
satellite frame has north along +Y and east longitude 90° along −Z.
Each longitude wraps at the date line, each latitude clamps at the pole,
and all maps use pixel centres. The local plate samples the finer height
grid at 28°–12° W and 2°–16° N, then continues on the global grid beyond
the tile. The local GLB covers a smaller six-degree square.

## How to read the reference plates

| Plate | Camera | Lighting | Width | Sampling |
|---|---|---|---:|---:|
| [Near](lunar/near.png) | Equator, 0° E | 45° E, 1° N | 4096 px | 2 × 2 |
| [Far](lunar/far.png) | Equator, 180° E | 123° E, 1° N | 4096 px | 2 × 2 |
| [Copernicus](lunar/copernicus.png) | 33° elevation, 16° east of south | 9° elevation in the west, subsolar latitude 1° N | 3072 px | 3 × 3 |

The hemispheres are north up. Their orthographic field spans 2.19 radii
and shifts toward the illuminated terrain to balance the negative space.
At Copernicus the field spans 157 km across the image plane. Centre the
local frame at [9.62° N, 20.08° W](https://planetarynames.wr.usgs.gov/Feature/1296).
Each view has its own chosen Sun direction. The plates do not depict a
particular observation time or libration.

[Plate.cpp](../tools/reproduce/lunar/Plate.cpp) traces parallel camera rays
inward from the bounding sphere. It interpolates height at the current
longitude and latitude, compares geocentric distance with the displaced
surface and refines the crossing. The local normal uses two tangent
derivatives of measured height. A second ray samples the terrain horizon
in the direction of the Sun. Integrating a circular solar disk above
that horizon softens the transition to geometric shadow. Finite step
sampling can miss a very narrow feature, particularly along grazing rays.

For incidence and emission cosines i and e on the lit face, the
[USGS Lunar Lambert disk function](https://isis.astrogeology.usgs.gov/8.3.0/Application/presentation/PrinterFriendly/photemplate/photemplate.html)
is evaluated as `0.35 i + 1.30 i / (i + e)`. The weight 0.65 is a display
choice. Solar visibility multiplies the direct component. A small diffuse
term fades to zero on the night side. Linear RGB is weighted by local
colour luminance for contrast. The three exposure factors are 0.845,
0.75 and 1.35 in the table order. Subsamples are averaged before a
smooth highlight roll-off above linear 0.56 and the sRGB transfer.
The largest observed 8-bit channel values were 241, 237 and 247.

The NASA colour mosaic has artistic adjustments and polar infill. Height
registration and sampling differ between the source grids. Striping and
local seams in the stereo product can become visible in raking light.
The imagery supports comparison of landforms and shadows. Colour values
cannot determine composition or absolute radiance. There is no added
crater population, procedural texture noise or vertical exaggeration.

## Reproduce the plates and models

Use the engine revision from [AGENTS.md](../AGENTS.md) for all builds.
The native example has [its own CMake entry point](lunar-native.md).
The SDK root builds the reference tools without a window or graphics
device. Prepare the external data directory on the build volume with
curl and Python 3, NumPy and Pillow with libtiff and JPEG 2000 support.
Allow about 10 GB of free space including scratch buffers, plus the
engine build. The atlas requires a little-endian host.

```sh
DATA="$BUILD_ROOT/lunar/data"
OUT="$BUILD_ROOT/lunar/plates"
mkdir -p "$DATA" "$OUT"
cmake -S . -B "$BUILD_ROOT" -DAIVERSE_ROOT="$AIVERSE_ROOT" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_ROOT" --target genesis_lunar0 genesis_lunar1
ctest --test-dir "$BUILD_ROOT" -R '^lunar_' --output-on-failure

python3 -B tools/reproduce/lunar/maps.py --test
python3 -B tools/reproduce/lunar/maps.py --data "$DATA"
python3 -B tools/reproduce/lunar/sldem.py --data "$DATA" --fetch
python3 -B tools/reproduce/lunar/geometry.py --data "$DATA" --out "$OUT"
python3 -B tools/reproduce/lunar/check_geometry.py --out "$OUT"
python3 -B tools/reproduce/lunar/render.py --data "$DATA" --out "$OUT" --binary "$BUILD_ROOT/genesis_lunar0"
```

With a prepared cache use `maps.py --offline` with the same data option
and omit `--fetch` on the regional conversion. To project a single preview,
append `--view copernicus --width 1152` to the final command. The wrapper
deletes the temporary combined atlas after projection. The archived
[digests](lunar/assets.json) cover only the distributed assets. Local
reproduction with other JPEG, floating point or PNG implementations can
differ in low bits or compression.

The native PNGs use lossless DEFLATE compression of the original engine
readback. The manifest includes the hashes of the RGBA scanlines,
including the zero PNG filter byte at the start of each row. This checks
pixel identity independently of file compression. The archive test also
checks all three native captures for expected dimensions, dynamic range
and missing or blank content.

The CPU tests check a ridge shadow, poles, seam, coordinate orientation,
day and night, malformed maps and numerical agreement between modes on
a synthetic two-colour Moon. The full three PNGs matched byte for byte
between both SDK builds on the reference host. No data downloads are
part of CTest. GPU-TWIN: exempt — these offline cartographic and data
conversion tools never update simulation state. Native display uses the
existing engine rendering pipeline.

Credit NASA's Scientific Visualization Studio, Ernie Wright, Noah Petro,
the LRO LROC and LOLA teams, Arizona State University, NASA/GSFC/MIT
and JAXA/SELENE. See [source details](lunar-maps.md) and
[the regional terrain publication](https://doi.org/10.1016/j.icarus.2015.07.039).
