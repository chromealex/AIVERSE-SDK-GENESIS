# V1 lunar geometry

[Moon](lunar/moon.glb) and [Copernicus](lunar/copernicus.glb) are
self-contained glTF 2.0 binary models. Coordinates are in metres with
vertical exaggeration 1. The files include a static indexed triangle
mesh, tangent basis, sRGB base colour and a linear tangent-space normal
map. No camera, baked solar shadows, extra surface features or external
files are required. Illuminate the surface in the host application.

| Asset | Vertices | Triangles | Base colour | Normal map | Signed vertex elevations |
|---|---:|---:|---:|---:|---:|
| Moon | 205759 | 408320 | 4096 × 2048 | 2048 × 1024 | −8296 to +9701 m |
| Copernicus | 263169 | 524288 | 456 × 456 | 1536 × 1536 | −3665 to +811 m |

These extrema refer to spatially filtered vertices. The original measurements
retain more detail. The surface uses a nonmetallic roughness of 0.95 and
the NASA visualization colours. The generic metallic-roughness response
is an approximation to lunar regolith. It does not reconstruct a calibrated
photometric phase function or subpixel opposition effects.

## Frames and terrain

The [NASA CGI Moon Kit](https://science.nasa.gov/svs/cgi-moon-kit/)
supplies LROC colour and the 64 pixels per degree LOLA elevation map.
Credit NASA's Scientific Visualization Studio, Ernie Wright, Noah Petro,
LRO, the LROC team at ASU and the LOLA team. The 16-bit unsigned TIFF
uses half-metres with a 20000-count offset from the 1737400 m reference
radius. Pixel centres are half a sample from the edges. At east-positive
longitude λ and latitude φ,

```
U = (λ + 180°) / 360°
V = (90° − φ) / 180°
N = (cos φ cos λ, sin φ, −cos φ sin λ)
P = [1737400 + (raw − 20000)/2] N .
```

The near-side centre is +X, north +Y, and 90° east −Z. For an initial
view, look from +X at the origin with +Y up and a horizontal span of
3.65 million metres. Preserve the spherical frame when rotating the body.

The globe uses 640 longitudinal divisions. Each vertex receives the mean
of the 36 × 36 native raster footprint centred on the vertex. Longitude
wraps, and each polar vertex takes the mean of the corresponding half-band.
Two copies of the back meridian share the same Cartesian position, normal
and tangent at U=0 and U=1. The poles have one midpoint U per wedge
and triangular fans. No triangle crosses the texture seam. No quad collapses
to a zero-area triangle.

The local frame is tangent to the reference sphere at the
[IAU Copernicus centre](https://planetarynames.wr.usgs.gov/Feature/1296),
9.62° N and 20.08° W. +X points east, +Y outward, −Z north. The origin
is at the reference radius. The 6° × 6° patch retains lunar curvature,
so local Y away from the centre includes curvature as well as elevation.
The open edges represent the extent of the selected terrain. A useful
oblique view looks from (80, 180, 180) km at the origin with +Y up.
A low Sun from (−1, 0.19, −0.27) reveals the terraced rim and central peaks.

Local heights come from [NASA and JAXA SLDEM2015](https://pgda.gsfc.nasa.gov/products/54),
a combined LOLA and SELENE/Kaguya terrain-camera product
([Barker et al.](https://doi.org/10.1016/j.icarus.2015.07.039)).
The [PDS JP2 tile](https://imbrium.mit.edu/DATA/SLDEM2015/TILES/JP2/)
covers 315°–360° east and 0°–30° north at 512 pixels/degree,
about 59 m along a meridian. The signed elevation scale is 0.5 m per
count, confirmed against the auxiliary XML and decoded extrema. The
prepared file `copernicus.f32` stores little-endian float32 metres
above the datum, 8192 columns by 7168 rows from west to east and north
to south. Its edges are 28°–12° W and 16°–2° N. After 8 × 8 reduction
to the corresponding LOLA cells, the two datasets have correlation
0.99862, median LOLA minus SLDEM difference +0.34 m and difference
standard deviation 26.65 m. This checks registration and units. The
products share LOLA observations.

Within that raster, the 6° crop uses centre-aligned interpolation.
A 6 × 6 native footprint per vertex yields about 355 m spacing.
The normal map uses a 2 × 2 reduction and centred derivatives with a
halo, giving about 118 m spacing. East-west distances include cos φ.
The colour map has lower resolution than the relief.

Both meshes use the radial direction as the shading basis. The complete
slope is applied once from the normal texture. Tangent X points east
and tangent Y north, with handedness +1 under the
[glTF bitangent rule](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#meshes).
Texture rows run southward. The displaced mesh supplies the silhouette,
occlusion and geometric shadows. A viewer ignoring normal textures
will lose most of the fine shading detail.

## Reproduction and tests

Use Python with NumPy and Pillow including JPEG 2000 support. The
reference conversion used NumPy 2.2.6 and Pillow 12.3.0. The optional
offline conversion is exempt from the engine GPU twin requirement.
Prepare the common colour and global elevation maps first. The geometry
step reads `ldem_64_uint.tif`, `albedo-4k.jpg`, `normal-2k.png`,
`copernicus-albedo.png` and the regional elevation crop. The PDS script
downloads about 173 MB when explicitly requested with `--fetch`. Without
that flag it checks already downloaded inputs. All three SHA-256 digests
are pinned in [sldem.py](../tools/reproduce/lunar/sldem.py).

```sh
python3 -B tools/reproduce/lunar/sldem.py --data "$DATA" --fetch
python3 -B tools/reproduce/lunar/geometry.py --data "$DATA" --out "$OUT"
python3 -B tools/reproduce/lunar/geometry.py --verify --out "$OUT"
python3 -B tools/reproduce/lunar/check_geometry.py --out "$OUT"
```

The final two commands also run on the distributed files with
`--out docs/lunar` and require no source maps or network access.
The exporter reuses [the SDK packer](../examples/bake.py) and
[the structural checks](../examples/gltf_check.py). Tests inspect the
serialized data for winding, unused vertices, pole and seam closure,
unit axes, UV orientation, texture bindings, dimensions and correlation
of both normal channels with signed height gradients. Negative tests
reverse a face, invert a tangent and flip latitude. Both GLBs rebuilt
byte-for-byte in the reference environment. Khronos glTF Validator
2.0.0-dev.3.10 reported zero errors and warnings on each model, with two
informational entries for the non-power-of-two regional textures.
