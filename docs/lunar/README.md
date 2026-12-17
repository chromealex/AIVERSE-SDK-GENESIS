# The Moon · GENESIS V1

[Download the Moon GLB](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/main/docs/lunar/moon.glb) · [Download Copernicus GLB](https://raw.githubusercontent.com/chromealex/AIVERSE-SDK-GENESIS/main/docs/lunar/copernicus.glb) · [Run in AIVERSE](../lunar-native.md)

## AIVERSE Renderer3D · PRISMA

[![The Moon rendered in AIVERSE](native-moon.png)](native-moon.png)

[![The far side in AIVERSE](native-far.png)](native-far.png)

[![Copernicus rendered in AIVERSE](native-copernicus.png)](native-copernicus.png)

The first two frames show the near and far sides at 2048 × 2048. The
third shows Copernicus at 2560 × 1600. Each frame comes directly from
the engine on Metal. Both models include metric geometry, an sRGB colour texture and a
tangent-space normal texture. Move the light to see relief across the
terminator. The actual elevation scale is preserved.

| Model in this revision | Coverage | Triangles | Size |
|---|---|---:|---:|
| [Moon](moon.glb) | Complete globe | 408,320 | 20.26 MB |
| [Copernicus](copernicus.glb) | 6° × 6° around the crater | 524,288 | 22.39 MB |

## Reference plates from the height maps

### Near side

The dark maria dominate this view. The ray systems of Copernicus and Tycho
cross the older terrain. [Open at 4096 × 4096](near.png).

[![Near side of the Moon with the western limb in shadow](near.png)](near.png)

### Far side

The evening terminator separates sunlit highlands from shadowed crater floors.
[Open at 4096 × 4096](far.png).

[![Far-side highlands and Mare Moscoviense](far.png)](far.png)

### Copernicus

With the Sun 9° above the horizon, long shadows reveal the terraced rim
and a cluster of central peaks. [Open at 3072 × 2048](copernicus.png).

[![Oblique terrain view across Copernicus](copernicus.png)](copernicus.png)

These are rendered views of measured terrain under selected lighting.
[Methods and limitations](../lunar.md) · [Colour and topography](../lunar-maps.md) · [Geometry](../lunar-geometry.md) · [Checksums](assets.json)

Credit NASA's Scientific Visualization Studio, Ernie Wright, Noah Petro,
LRO LROC and LOLA teams, Arizona State University, NASA/GSFC/MIT and
JAXA/SELENE. Sources include the [CGI Moon Kit](https://svs.gsfc.nasa.gov/4720/)
and [SLDEM2015](https://pgda.gsfc.nasa.gov/products/54).
