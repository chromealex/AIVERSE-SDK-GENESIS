# Visual V1 · Lunar source maps and material

[The NASA CGI Moon Kit](https://svs.gsfc.nasa.gov/4720/) supplies the
color and the measured relief. Credit NASA's Scientific Visualization
Studio, Ernie Wright (USRA), Noah Petro (NASA/GSFC), and the LRO LROC WAC
and LOLA instrument teams. The archived [LROC mosaic description](https://wms.lroc.asu.edu/lroc/view_rdr/WAC_HAPKE)
and [LOLA archive](https://pds-geosciences.wustl.edu/missions/lro/lola.htm)
describe the underlying science products. These render assets use NASA's
adaptation for visual work.

## Reproduce the external cache

Run [maps.py](../tools/reproduce/lunar/maps.py) with Python 3, NumPy,
Pillow built with libtiff, and curl. Allow several GB of space in the
external data directory. Source TIFFs and the full texture cache stay
outside version control.

```sh
python3 tools/reproduce/lunar/maps.py --test
python3 tools/reproduce/lunar/maps.py --data "$DATA"
python3 tools/reproduce/lunar/maps.py --data "$DATA" --offline
```

The first command checks orientation, derivatives and sampling on
synthetic surfaces. The second downloads missing files over HTTPS and
builds the maps. The third repeats from the cache. Interrupted transfers
can resume from a partial file. The script checks byte counts and
SHA-256 hashes before decoding, rejects an unexpected version, checks
landmarks and the longitude seam, and writes the input URLs, credits,
diagnostics and derived hashes to `maps.json`. JPEG encoders and Pillow
versions can affect output bytes. The two master hashes define the
input pair independently of the local image libraries.

| Source | Grid | Representation |
|---|---:|---|
| [LROC 2025 color](https://assets.science.nasa.gov/content/dam/science/cds/svs/a000000/a004700/a004720/lroc_color_16bit_srgb.tif) | 27360 × 13680 | RGB sRGB, 16 bits per channel |
| [LOLA topography](https://assets.science.nasa.gov/content/dam/science/cds/svs/a000000/a004700/a004720/ldem_64_uint.tif) | 23040 × 11520 | Unsigned 16-bit integers, 0.5 m per count |

Both are simple cylindrical maps with east-positive longitude. In
degrees the pixel centre is at `lon = 360 (x + 0.5)/width − 180` and
`lat = 90 − 180 (y + 0.5)/height`. Longitude wraps. The first row
lies just south of the north pole. Always use angular coordinates to
register the two images, since one has 76 samples per degree and the
other 64. Convert the LOLA counts to floating point **before**
subtracting 20000, then multiply by 0.5 for metres relative to the
1737400 m reference radius. The observed counts 1771–41514 correspond
to −9114.5 through +10757 m. There is no height exaggeration.

## Material conventions

* `albedo.jpg` uses the full color grid, `albedo-4k.jpg` the 4096 × 2048
  global preview. Pillow decodes the TIFF to 8-bit RGB. The global images
  use quality 95 JPEG with 4:4:4 sampling. Read as sRGB and linearize
  before lighting. The compact texture uses Lanczos resampling.
* `copernicus-albedo.png` is sampled directly from the decoded TIFF,
  centred at 9.62° N, 20.08° W. Its 456 × 456 pixel centres cover a
  6° × 6° region at the native angular sampling, with bilinear interpolation
  for fractional alignment. Higher resolution local geometry does not
  add measured color detail.
* LROC red, green and blue use the 643, 566 and 415 nm bands. NASA adjusted
  white balance and exposure, repaired gaps, and filled the region beyond
  70° latitude in either hemisphere with lower-resolution monochrome
  LOLA reflectance. Absolute albedo, polar colors and mineral composition
  cannot be inferred from these textures.
* `normal.png` is 8192 × 4096, `normal-2k.png` is 2048 × 1024. Both are
  **linear** RGB8 in a radial tangent frame with axes east, north, up.
  Decode each as `2 × byte / 255 − 1` and normalize. Use radial shading
  normals and an east tangent with positive handedness. A mesh with
  derivatives of its own displaced relief in the vertex normals needs
  residual detail, since using both complete slopes would count terrain
  twice. These are geometric slopes at the selected filter scale. No
  procedural craters or texture noise have been added.

The normal calculation box-filters measured elevations onto the output
grid. Write the local radius as r, latitude φ and grid angle δ. Northward
height change uses the two adjacent rows divided by 2r sin δ. To cross a
pole, continue along the opposite meridian. The east derivative uses
wrapped samples ±m columns apart from the centre, dividing their height
difference by 2r cos φ sin(mδ). Set m near 1/cos φ, limited to a quarter
turn, to avoid amplifying sub-metre quantization close to a pole.
Interpolate neighbouring integer secant estimates continuously in
latitude. The normalized vector (−east derivative, −north derivative, 1)
is exact before quantization for the spherical test field used by
`--test`. Real terrain is resolved only at the retained scales.

## Geographic checks

The [USGS/IAU Copernicus](https://planetarynames.wr.usgs.gov/Feature/1296),
[Tycho](https://planetarynames.wr.usgs.gov/Feature/6163) and
[Mare Crisium](https://planetarynames.wr.usgs.gov/Feature/3671)
entries supply landmark locations. Sample the median at 25–60% of the
listed radius and compare with the 90–110% rim interval. Each crater's
rim must exceed its interior by 1000 m and its interior must be brighter
than the dark mare by 10 grayscale codes. The observed median rim rises
are 3450 m at Copernicus and 4228 m at Tycho. Compare the mean absolute
jump at the date line to the mean of nearby column differences within
16 columns on each side. The acceptance limit is a factor of three.
These checks catch axis flips and gross displacement. They do not measure
subpixel registration or establish the accuracy of local polar relief.

For the pinned masters the date-line ratios are 1.008 for height and
1.083 for color. The interior grayscale medians for Copernicus, Tycho
and Mare Crisium are 203, 229 and 134 out of 255. The local verification
used Pillow 13.0.0 with libtiff and NumPy 2.5.3. The pinned digests identify
our copies of the downloads and are independent of their file locations.
