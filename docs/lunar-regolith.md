# Visual V3 · lunar regolith

[Regolith.h](../tools/reproduce/lunar/Regolith.h) supplies the close end
of the native AIVERSE lunar flight. The local view is a **procedural
illustration**. The orbit and crater use [lunar data](lunar-maps.md).
No orbital image resolves the surface particles or the individual rocks
shown here. Their arrangement, colour, abundance and shape are authored
for a camera path through the origin. Do not infer a site survey or a
size distribution from a frame.

## Physical scales and sources

The [Lunar Sourcebook, chapter 7, table 7.8 and discussion](https://www.lpi.usra.edu/publications/books/lunar_sourcebook/pdf/Chapter07.pdf)
reports that most sampled mean grain sizes lie between 45 and 100 µm.
These are means across samples. The model uses a deliberately bounded
visual range of **10–45 µm** for one visible population: the fine fraction that coats the coarser grains and gives the surface its powdery look. It omits much
of the fine dust and the coarse tail. The
[Apollo 11 preliminary science report](https://www.nasa.gov/wp-content/uploads/static/history/alsj/a11/as11psr.pdf#page=34)
and [NASA's description of lunar regolith](https://science.nasa.gov/biological-physical/what-is-lunar-regolith/)
informed the irregular broken surfaces. No photographs are sampled in
the shader. The rough nonmetallic materials approximate scattering
using the engine PBR model. Opposition brightening, spectral mineralogy
and electrostatic dust motion are outside this example.

## Native geometry and materials

* An ECS entity owns a rigid patch in metres. X points east, Y up, −Z
  north. The ground occupies ±16 m on each horizontal axis. A graded
  513 × 513 triangulation resolves about 0.18 mm at the origin. The
  perimeter eases under the landing mesh between 12.8 and 15.6 m.
  The two surfaces cross around a radius of 15.05 m. The flight queries triangle-interpolated ground height.
* The TerraWeave rock generator provides 16 seeded prototypes.
  Seven scaled TerraWeave scattering domains preserve the engine's
  integer placement lattice even for tiny chips. The layer filters
  overlapping footprints and leaves a clear camera approach. Five
  placed fragments establish scale, from a nominal 65 cm boulder to
  the two final 6.6 and 3.3 mm fragments. The nominal sizes precede
  rotation and chipping. Radial noise cuts the surfaces. The inverse
  transpose of that deformation updates their normals. The material
  combines darker pits with light inclusions and vertex-scale mottling.
  Nearby dust carries local contact darkening. Renderer3D casts the
  directional shadows.
* The inner patch and landing mesh sample a single camera-independent
  scatter across their seam. A stone belongs to the patch below 15.05 m
  radius and to the outer surface otherwise. Both sides use the same
  candidate positions, sizes, orientations, variants and overlap decisions.
  Height and slope cannot change this partition. Each side finally seats
  its own rocks on the corresponding surface. `Patch::addBelt` also
  adds two coarser rings at 44–130 and 130–320 m where the slope filter
  uses the actual terrain. Its height callback reads the original mesh
  by index because adding vertices can reallocate storage.
* The camera and landing mesh share a world scale above 200 m. V3
  applies the same scale to the close patch and retains it to 4 km.
  The 65 cm anchor spans about 0.16 px at that distance and 720p.
  The analytic material is disabled while world units differ from metres.
  Rock positions, topology and colour remain constant across 200 m.
* Every fragment with its centre within 80 mm and nominal diameter
  at least 220 µm receives a dedicated MACRO3 material. This includes
  background and foreground stones around the main specimens. At build
  time a diameter-to-distance estimate selects tessellation. Outlying
  fragments above a ratio of 0.115 also use the finest prototype.
  Above 0.33, each of its triangles produces 16 smaller facets. Subdivision samples
  project towards the three original tangent planes, then acquire chipped
  edges. Each facet has its own orthogonal metric UV chart. Inclusions
  on the rock are modelled as 28–58 µm sites in 40 µm cells. Their
  sizes, pigmentation, density and roughness are illustrative choices.
  Distant and smaller chips retain the ordinary textured rock material.
* The ground uses metric tangent coordinates (X, −Z) per 0.8192 m
  repeat, a 1024² periodic aggregate normal texture and the engine's
  granular MACRO **sand** profile (the engine's `Sand` microstructure
  preset). Dense faceted layout 10 places overlapping sites in 25 µm
  cells. Grains span 10–45 µm and rise at most 10 µm, with a micro-shadow
  strength of 0.35 and 0.8 mm appearance mottling. At the 2 cm stop a
  pixel is about 15 µm, so grains stay at or below a few pixels and the bed
  reads as fine powder, as in the Apollo close-up stereo photographs,
  rather than as sand or gravel. Coarser 40–140 µm grains read as gravel
  at that stop. Rounder layouts 2 and 3 left dark blotches at 8.5 cm. Renderer3D traces
  grains within the raster footprint of the surface at MACRO3.
  Individual grains add no collision geometry or persistent entities.
  Foreshortening and pixel footprint filter the response. On this pin
  layout 10 fades grain visibility between 0.45 and 3 projected pixels
  across the minor diameter. A MACRO3 draw counter alone cannot prove
  any particular number of visible grains.
* The comparison keeps geometry, lighting, textures and camera and clears
  both granular profiles. At 2 cm the rock and dust draws each register
  a MACRO3 tier. The other stones use ordinary PBR and may produce one
  `appearanceDisabled` diagnostic.
* GPU-TWIN: exempt — CPU assembly and validation are one-time cosmetic
  asset preparation. The flight uses the engine's GenNoise, TerraWeave,
  Renderer3D, MACRO and PRISMA. The live surface intersection and
  shading execute on the GPU. Build with the matching engine
  `engine/game/gen/GenNoise.cpp`. There is no simulation state in
  the mesh and no additional control mapping.

## Checks

The flight calls `Patch::init` before drawing. The pre-upload check
covers the ground topology, upward winding, metric UVs, tangents and
the ±5 cm central chart against the pinned analytical shader's metric
and normal tolerances. Each rock must have vertices above and below
the actual ground triangles. A deterministic 32 × 32 set of oblique
CPU rays through the engine's MACRO implementation must find positive
hits within the displacement budget. Texture handles must survive
upload. Close stone checks require per-facet metric edge errors below
0.5% and vertex to face normal dot products above 0.995. An isolated
V3 patch had 1,701 rocks (184 with analytic grains), 1,314,369 vertices
and 874,688 triangles. The ground profile produced 924 hits out of
1,024 CPU probes. This is a kernel test independent of the framebuffer.

After building `genesis_lunar_flight`, an independent close-up needs
only a graphics session and an existing directory. The close camera
skips the orbital assets. Use the same binary for both frames.

```sh
export AIVERSE_BACKGROUND=1
"$FLIGHT" "$BUILD_ROOT" --still 0.020 "$BUILD_ROOT/grain.png" --size 1280 720
"$FLIGHT" "$BUILD_ROOT" --still 0.020 "$BUILD_ROOT/bare.png" --size 1280 720 --off
```

For a controlled Metal test using the V2 ground and V3 rock geometry
and sampling, the 1280 × 720 frame at 2 cm logged two `grains3` draws
and zero with detail off. The mean absolute difference in Pillow L
was 30.03 levels out of 255. Four fixed rectangles inside the lit
surfaces gave the following differences.

| Stone | Pixel bounds (left, top, right, bottom) | Mean absolute difference |
|---|---|---:|
| Upper | 765, 70, 822, 114 | 11.16 |
| Lower | 980, 588, 1039, 623 | 11.04 |
| Left | 365, 360, 439, 401 | 14.39 |
| Right | 792, 206, 966, 271 | 10.54 |

A separate single-sample regression used matched 200.01 and 199.99 m
poses with the V2 landing map to isolate the 200 m switch. In the
central 160 × 160 pixels the mean absolute luminance change across the
two poses fell from 1.35 in V2 to 0.04 levels with the V3 rock patch.
Pixels changing by over 32 levels fell from 99 to 5. This measures a
particular approach at one resolution. The result does not rule out
subpixel motion or temporal aliasing of fine grains.
