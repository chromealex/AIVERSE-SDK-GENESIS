# Visual V2 · lunar regolith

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
visual range of **45–145 µm** for one visible population. It omits much
of the fine dust and the coarse tail. The
[Apollo 11 preliminary science report](https://www.nasa.gov/wp-content/uploads/static/history/alsj/a11/as11psr.pdf#page=34)
and [NASA's description of lunar regolith](https://science.nasa.gov/biological-physical/what-is-lunar-regolith/)
informed the irregular broken surfaces. No photographs are sampled in
the shader. The two rough nonmetallic materials approximate scattering
using the engine PBR model. Opposition brightening, spectral mineralogy
and electrostatic dust motion are outside this example.

## Native geometry and materials

* An ECS entity owns a rigid patch in metres. X points east, Y up, −Z
  north. The ground occupies ±16 m on each horizontal axis. A graded
  513 × 513 triangulation resolves about 0.18 mm at the origin. The
  outer three metres ease to Y = −0.081 m under the terrain's −0.08 m
  tangent. The flight queries triangle-interpolated ground height.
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
* The outer landing mesh can call `Patch::addBelt` before finalization.
  Three more scatter domains cover radii 17–44, 44–130 and 130–320 m,
  excluding the inner square. They use nominal diameters of 0.1–2 m
  and a coarser rock mesh. A height callback must query the landing
  triangles by index because appending vertices can move their storage.
  The belt contributes a separate primitive and a separate material.
  On a synthetic sloping surface, 2,052 fragments added 164,160
  triangles, all with verified ground contact. Actual counts depend on
  local slopes. A repeat of the 2 cm frame after extending the
  generator was byte-identical.
* The ground uses metric tangent coordinates (X, −Z) per 0.8192 m
  repeat, a 1024² periodic aggregate normal texture and the engine's
  granular MACRO profile. Dense faceted layout 10 places overlapping
  sites in 80 µm cells, with height up to 43 µm. Renderer3D traces
  grains within the raster footprint of the surface at MACRO3.
  Individual grains add no collision geometry or persistent entities.
  Foreshortening and pixel footprint filter the response. On this pin
  layout 10 fades grain visibility between 0.45 and 3 projected pixels
  across the minor diameter. A MACRO3 draw counter alone cannot prove
  any particular number of visible grains.
* The material override for the comparison keeps both meshes, textures,
  light and camera and clears the granular profile. The rock material
  has no MACRO profile in either view. Its ordinary rough PBR draw may
  appear as one `appearanceDisabled` diagnostic, or two including the
  dust when detail is switched off.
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
upload. A local run produced 670 rocks, 441,969 vertices, 583,888
triangles and 924 hits out of 1,024 CPU probes. The latter is a
kernel test, independent of the framebuffer.

After building `genesis_lunar_flight`, an independent close-up needs
only a graphics session and an existing directory. The close camera
skips the orbital assets. Use the same binary for both frames.

```sh
export AIVERSE_BACKGROUND=1
"$FLIGHT" "$BUILD_ROOT" --still 0.020 "$BUILD_ROOT/grain.png" --size 1200 675
"$FLIGHT" "$BUILD_ROOT" --still 0.020 "$BUILD_ROOT/bare.png" --size 1200 675 --off
```

In a Metal test at 1200 × 675 the logged `grains3` count was 1 and
0 respectively. Pillow L conversion followed by a per-pixel comparison
gave a mean absolute difference of 23.33 on a 0–255 scale. 60.86% of
pixels changed by more than eight levels. An unchanged-camera repeat
gave zero mean absolute difference. At 20, 50 and 100 µm camera
distance increments the mean stayed within 72.85–72.90, while local
absolute differences averaged 10.37–24.34. Motion can still shimmer at
pixel scale. The pass uses single-frame analytical grain samples. The
diagnostic measures repeatability and whole-frame exposure, without
claiming temporal antialiasing or a calibrated lunar reflectance.
