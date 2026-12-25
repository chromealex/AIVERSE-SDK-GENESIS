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
| Smith and Mastin (1973), [NASA TN D-7469](https://ntrs.nasa.gov/citations/19740003321) | Bearing and range that the LRV navigation showed along the Apollo 15, 16 and 17 drives |
| Karachevtseva et al. (2017), *Icarus* 283, 104–121, tables 6–7 | 23 positions of Lunokhod 2 in driving order |
| Stooke, route maps of [Yutu](https://www.planetary.org/space-images/yutu-route-map) and [Yutu-2](https://www.planetary.org/space-images/yutu-2-drive-map-up-to-early) | Stops and drives, read in metres from the lander |
| [LROC, Yutu-2](https://lroc.im-ldi.com/images/1168) | 502 m driven and 385 m from the lander on 18 October 2020 |
| Stooke (2025), 56th LPSC, abstract 1025 | Order of the Pragyan drives |
| [IAU Gazetteer](https://planetarynames.wr.usgs.gov/) | Craters named along the way of Lunokhod 1 |

Every vehicle has one unbroken track from its lander to its last known place.
[routes.py](../tools/reproduce/lunar/routes.py) holds the published numbers of
all routes except the LROC walks and rebuilds them without any download. Each
track records how it is known:

* `mapped`: traced by LROC on the NAC orthophotos (Apollo 11, 12, 14 crews).
* `stations`: measured stops joined smoothly (first Apollo 17 drive,
  Lunokhod 2).
* `navigation`: LRV readings in steps of 1° and 100 m, smoothed and pulled to
  the measured stops of Apollo 17. The report gives errors up to 100 m for
  Apollo 16 and 17 and 350 m for Apollo 15.
* `chart`: read from a route map (Yutu, Yutu-2 to 3 March 2019).
* `reconstructed`: only parts are known. Lunokhod 1 passes the craters named
  along its way, Yutu-2 continues to the published distance, Pragyan follows
  the described order of drives. The last leg of each LRV and the walks
  between module, experiments and rover on Apollo 15, 16 and 17 belong here.

Between the published points the way is an interpolation, so the drawn tracks
are shorter than the odometers.

| Vehicle | Drawn | Driven |
|---|---|---|
| Apollo 15 LRV | 19.9 km | 27.8 km |
| Apollo 16 LRV | 20.4 km | 26.7 km |
| Apollo 17 LRV | 29.9 km | 35.9 km |
| Lunokhod 1 | 6.2 km | 10.5 km |
| Lunokhod 2 | 28.2 km | 39.1 km |
| Yutu | 112 m | 114 m |
| Yutu-2 | 496 m | 502 m by October 2020 |
| Pragyan | 84 m | 101 m |

Not yet included: work around the LRV at each stop, Yutu-2 after October 2020,
flags and small hardware. Impact sites (Ranger, S-IVB, GRAIL, LCROSS, crashed landers) are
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
  1.16 m, Pragyan 0.08 m at 0.58 m); astronaut paths are 0.55 m. Vehicle
  routes also have a 6 m band that fades in between 300 m and 1.5 km, where the true tracks are far below
  a pixel.
* A still away from Copernicus waits until the streamed STRATA frontier stops
  changing. A partly refined, coarse cluster can lie tens of metres above the
  exact surface in the highlands and hide a lander.

## Models

[Craft.h](../tools/reproduce/lunar/Craft.h) builds 18 procedural models at
published dimensions: Apollo LM descent stage, LRV, ALSEP central station
with its RTG, seismometer, retroreflector and SEP, Lunokhod, Surveyor, Luna
sample-return and rover descent stages, Chang'e landers with and without a
rover ramp, Yutu, Pragyan, Vikram, SLIM, Nova-C and Blue Ghost. They carry the parts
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

[Updated hardware, materials, memory measurements and native tests](lunar-craft/README.md)

## Ground at a site (`SitePatch.h`)

**Copernicus on demand.** The [default renderer](lunar-budget/README.md)
keeps the active charts and rebuilds the adaptive grids when switching sites.
When [prepared STRATA pages](lunar-strata.md) are present, fixed meshes stream cluster selections. Unprepared and moving meshes use the indexed path.

**Shared textures.** The regolith and breccia maps are shared across visits.
Only craft types used by the active missions are uploaded. Returning to
Copernicus releases their finishes after all borrowers have been released.

**Persistent landing and camera ground.** The first pair of meshes stays
at the landing until the site changes. Its 28 m square contains the contact
shadows, rocks and carved tracks. A second pair follows the eye once the
fine square centred on the snapped camera would extend outside that site.
The worker omits cells inside the fixed square and reserves its boundary
for the original stones. The 1.75 m centre spacing and the 14 m boundary
are whole numbers of cells for both meshes. The skirts meet below the
continuous terrain ring.

The moving pair rebuilds when the eye shifts over 1.5 m along either
axis. Still captures wait for the requested centre. Interactive flight
can temporarily show the underlying ring while a worker catches up.
Returning to the site discards stale work. Switching sites first stops
the worker that reads the old height frame. Retired GPU meshes remain
alive for six frames. The 16 immutable chipped rock prototypes are shared
across builds. Scattering, placement and contact shading still depend on
local terrain. The terrain height calculation is a presentation-only
CPU reference. Its GPU counterpart remains open.

Run the upload and return check on a native build with these commands.

```sh
export GENESIS_LUNAR_CACHE="$BUILD_ROOT/lunar-stream"
genesis_lunar_flight docs/lunar --site A11_LM --still 10 "$BUILD_ROOT/home.png" --size 960 540
genesis_lunar_flight docs/lunar --site A11_LM --east 37 --still 10 "$BUILD_ROOT/away.png" --size 960 540
genesis_lunar_flight docs/lunar --site A11_LM --check-ground --still 10 "$BUILD_ROOT/back.png" --size 960 540
```

The check moves the ground centre through overlapping and disjoint
positions, checks for triangles inside the reserved area, returns to
the initial mesh and rejects a late job after a second departure.
The final still uses the original view. For site stills, `--east`
accepts up to 100 m in either direction at close range.

Compare the RGB output with Pillow and NumPy. Count a pixel once if any
channel changed. The mean is over all channels in 8-bit intensity units.

```sh
python3 - "$BUILD_ROOT" <<'PY'
import sys
from pathlib import Path
import numpy as np
from PIL import Image

def frame(name):
    return np.asarray(Image.open(Path(sys.argv[1]) / (name + ".png")).convert("RGB"), dtype=np.int16)

home = frame("home")
for name in ("away", "back"):
    delta = np.abs(home - frame(name))
    peak = delta.max(axis=2)
    print(name, "changed", (peak > 0).sum(), "over 1", (peak > 1).sum(),
          "max", peak.max(), "mean", delta.mean())
PY
```

On Metal with STRATA and supersampling, this Apollo 11 run retained 392
stones and 3,873 occupied mask cells across both fixed meshes. Moving
37 m east changed 506,635 of 518,400 pixels. After the return, 264,473
pixels differed by one intensity level at most. No channel exceeded
that difference. The mean absolute channel difference was 0.307 out
of 255. This compares settled stills. It does not measure flicker during
interactive travel.

The globe is lowered by `SitePatch::sink` (24 m) near a site. Two ground meshes
and four rings cover the site. The outermost rim dips under the globe.

| Mesh | Half-size | Cell | Content |
|---|---|---|---|
| fine patch | 6 m | 1 cm | local relief and carved tracks |
| coarse patch | 14 m | 4.4 cm | MACRO sand, stones, boot prints and wheel ruts pressed into the heights |
| ring | 240 m | 0.5 m | craters from 1.6 to 60 m, undulation |
| ring | 1.25 km | 3 m | craters from 10 to 210 m |
| ring | 8 km | 25 m | craters from 95 m to 4 km |
| ring | 64 km | 200 m | craters from 0.8 to 32 km |

The steps in the table are reference spacings. The rings widen their cells
towards the edge. Inside the landing patch the adaptive mesh preserves pressed
areas with a 0.1 mm sample tolerance. Fine and coarse areas elsewhere use
2.2 and 6.5 mm respectively.

Heights come from the exact base grid (`Sites::heightAt`) plus hashed craters
(bowl and raised rim), so the rings follow the real relief and curvature. The rings
are submitted within 110 km and cast no shadows.
Footprints and ruts are real geometry in the 14 m patch; mapped tracks beyond it
stay as ribbons. The [craft materials](lunar-craft/README.md) combine procedural maps
with generated and photographic inputs. Apollo uses an augmented NASA mesh.
Boot offsets, turning angles and pressure vary deterministically along the
mapped path. Each impression is an illustration of a possible step.

## Limits

The craters in the rings are procedural, not measured. The ring pads differ in
tone from the photographic globe. Local terrain from SLDEM2015 tiles and LROC
NAC DTMs is the next step.
