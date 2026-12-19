# Lunar landing sites

The native lunar flight ([Flight.cpp](../tools/reproduce/lunar/Flight.cpp))
can visit every lander and rover that LROC has located on the Moon. The
spacecraft stand at their measured coordinates on the
[whole-Moon base grid](lunar-terrain.md#streamed-region-and-whole-moon-base),
with the tracks that the crews and rovers left behind. Without an atmosphere
these tracks persist; LROC still images them today.

```sh
genesis_lunar_flight docs/lunar --site A11_LM --still 40 apollo11.png
```

Interactively, **N** and **P** cycle through the sites and back to
Copernicus. The zoom keys and wheel work as before, down to 2 m above a site.

## Data

[sites.py](../tools/reproduce/lunar/sites.py) writes
[docs/lunar/sites.json](lunar/sites.json) from public sources, each pinned by
SHA-256:

| Source | Used for |
|---|---|
| [LROC Anthropogenic Objects](https://data.lroc.im-ldi.com/lroc/view_rdr/SHAPEFILE_ANTHROPOGENIC_OBJECTS) | 71 objects: landers, rovers, ALSEPs, retroreflectors and impact sites (Mean Earth frame) |
| [LROC Apollo 11](https://data.lroc.im-ldi.com/lroc/view_rdr/SHAPEFILE_APOLLO_11), [12](https://data.lroc.im-ldi.com/lroc/view_rdr/SHAPEFILE_APOLLO_12), [14](https://data.lroc.im-ldi.com/lroc/view_rdr/SHAPEFILE_APOLLO_14) spatio-temporal shapefiles | Mapped walking paths of both astronauts on every EVA (Gonzales et al., LPSC 2019) |
| Haase et al. (2019), *Earth and Space Science*, doi:10.1029/2018EA000408, tables 5–13 | Measured LRV parking position at each Apollo 17 station |

Each track records how it is known:

* `mapped`: traced by LROC on the NAC orthophotos (Apollo 11, 12, 14 crews).
* `stations`: measured stops joined in visiting order by straight segments
  (Apollo 17 LRV). The drive between stops is not mapped.
* `schematic`: only the lander and the rover's final position are measured
  (Lunokhod 1 and 2, Yutu). The route between them is an illustration.

Not yet included: LRV routes of Apollo 15 and 16 (no station table found),
Yutu-2 and Pragyan (no LROC position in the dataset), flags and small
hardware. Impact sites (Ranger, S-IVB, GRAIL, LCROSS, crashed landers) are
listed but not drawn.

## Placement

[Sites.h](../tools/reproduce/lunar/Sites.h) is ECS: each modelled object is
an entity with a `Craft` component, each track a `Trail`. Choosing a site
derives a `Placement` per craft and rebuilds the track ribbons.

* The site frame puts the landing at the origin with east +X, up +Y, south
  +Z, the same axes as the Copernicus anchor. Up is the normal of the base
  grid facet under the landing. One matrix moves the whole Moon into this
  frame, so the camera, lighting, STRATA selection and renderer are unchanged.
* Heights come from the radial intersection with the exact two triangles per
  cell that the flight renders from `v5/globe.i16`, not from bilinear
  interpolation. Each craft is aligned to the normal of its facet; landers
  that ended on their side (IM-1, IM-2, SLIM, Luna 23) rest on their lowest
  corner.
* Tracks are resampled every 8 m or less so they follow each facet. They are
  translucent dark ribbons 0.3 m above the exact surface: the base grid is
  stored as float metres up to 2,400 km from the anchor, and its transformed
  surface lies within that margin. Wheel tracks have their real width and
  gauge (LRV 0.23 m at 1.83 m, Lunokhod 0.30 m at 1.60 m, Yutu 0.15 m at
  1.16 m); astronaut paths are 0.55 m. Vehicle routes also have a 6 m band
  that fades in between 300 m and 1.5 km, where the true tracks are far below
  a pixel.
* A still away from Copernicus waits until the streamed STRATA frontier stops
  changing. A partly refined, coarse cluster can lie tens of metres above the
  exact surface in the highlands and hide a lander.

## Models

[Craft.h](../tools/reproduce/lunar/Craft.h) builds 17 procedural models at
published dimensions: Apollo LM descent stage, LRV, ALSEP central station
with its RTG, seismometer, retroreflector and SEP, Lunokhod, Surveyor, Luna
sample-return and rover descent stages, Chang'e landers with and without a
rover ramp, Yutu, Vikram, SLIM, Nova-C and Blue Ghost. They carry the parts
that read from a few metres: wire-mesh wheels with chevrons (LRV), spoked
wheels with grousers (Lunokhod, Yutu), double wishbones and rocker-bogies,
legs with shock absorbers, secondary struts and footpads, solar arrays with
string gaps, umbrella and dish antennas, helical antennas, engine bells and
verniers, cameras, seats, console and tool pallet. Detail below about 1 cm
is omitted, headings are unknown except the westward Apollo LMs, and the
attitudes of tipped landers are approximate.

The Apollo LM descent stage uses the detailed NASA model instead
(`docs/lunar/craft/lm.glb`, 47 344 triangles, legs, ladder, porch, struts
and engine bell). [nasa_lm.py](../tools/reproduce/lunar/nasa_lm.py) takes
"Apollo Lunar Module" from [NASA 3D Resources](https://github.com/nasa/NASA-3D-Resources)
(commit `11ebb4ee`, [NASA media usage guidelines](https://www.nasa.gov/nasa-brand-center/images-and-media)),
drops the ascent stage, decodes Draco and scales the model by 1.45 to the
real 3.23 m descent stage and 9.4 m footpad span. The blankets get the foil
finish of the procedural craft. Without that file the procedural LM is used.

## Ground at a site (`SitePatch.h`)

**Copernicus on demand.** The 14 nested maps, the globe's inset pair and the landing mesh of Copernicus (about 2 GB) are resident only while that region can be above the horizon (`Region` in `Terrain.h`), judged from the site's angle to Copernicus and the camera height. They load on worker threads, one upload per frame; captures wait for them, an interactive view shows the globe's base map until they arrive. STRATA geometry and its arenas stay resident.

**Shared textures.** The craft finishes, the regolith normal map and the breccia maps exist once on the GPU (`SharedTextures.h`); every craft, patch and ring borrows them. The library owns them until the app closes.

**Camera-centred.** The coarse (4.4 cm) and fine (1 cm) patches are not tied to the lander: `FollowPatch` rebuilds both around the eye on a worker thread once it drifts 1.5 m from their common centre. The centre snaps to a 1.75 m lattice (a whole number of cells for both), heights, noise, stones and MACRO uv use world coordinates, so recentring is invisible; the old pair is released six frames after the swap. Stage 1 is the CPU reference; the GPU twin of the height function is still to do.

The globe is lowered by `SitePatch::sink` (24 m) near a site and four terrain
meshes in site metres take its place, each dipping under the globe at its rim:

| Mesh | Half-size | Cell | Content |
|---|---|---|---|
| patch | 14 m | 4.4 cm | MACRO sand, stones, boot prints and wheel ruts pressed into the heights |
| ring | 240 m | 0.5 m | craters from 1.6 to 60 m, undulation |
| ring | 1.25 km | 3 m | craters from 10 to 210 m |
| ring | 8 km | 25 m | craters from 95 m to 4 km |
| ring | 64 km | 200 m | craters from 0.8 to 32 km |

Heights come from the exact base grid (`Sites::heightAt`) plus hashed craters
(bowl and raised rim), so the rings follow the real relief and curvature. Rings
are shown only when they fill the view (3, 20 and 110 km) and cast no shadows.
Footprints and ruts are real geometry in the 14 m patch; mapped tracks beyond it
stay as ribbons. Craft textures are procedural PBR maps (`CraftTextures.h`), not
photographs; the Apollo LM is the NASA 3D Resources model.

## Limits

The craters in the rings are procedural, not measured. The ring pads differ in
tone from the photographic globe. Local terrain from SLDEM2015 tiles and LROC
NAC DTMs is the next step.
