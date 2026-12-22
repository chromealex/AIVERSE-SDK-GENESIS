# Lunar flight in WebGPU and WebGL 2

[Open the Moon](https://chromealex.github.io/AIVERSE-SDK-GENESIS/#moon): it is part of the main screen of the site, and `moon/` leads there. `moon/?alone` opens the player by itself, for measurements. The first frame shows the lunar disk from 4,200 km. Zooming out preserves your heading as the camera tilts down. Orbital drag and movement follow the rotated view. Leaving LRO restores the heading used before inspection. Drag to orbit the camera around the fixed Moon and click a point to centre the view. Zoom using the wheel. Wheel zoom anchors the point beneath the pointer on the lunar sphere from orbit and on the local height field near the ground. The central pixels preserve the guided descent. Rays that miss the Moon or exceed the bounded terrain search leave zoom unanchored. Home returns to the initial Apollo 11 coordinates. Space has no action. Drag vertically with the left button held to tilt toward the horizon and horizontally to turn. Hold either Shift key for five times the normal travel speed. Use WASD to travel relative to the camera below 700 km and geographically above that height and M to toggle generated detail. H switches to the horizon at 16 m.

## Touch controls

Drag one finger to orbit or tilt the camera. Tap a point to select it. Tap a numbered marker to open its list, then tap a row. A long list has a page control at the bottom. Drag two fingers together to move across the surface. Spread or pinch them to zoom around their midpoint.

Hold **+** or **−** to travel farther. Slide off the button to stop. The horizon button switches to a 16 m view and the ringed planet returns to orbit. The arrows beside the Sun change local time. Tap the Sun to restore the initial lighting.

![Portrait with touch controls](touch-orbit.png)

![Landscape near the lunar module](touch-ground.png)

The viewport uses a dedicated InputFlow context for the touch adapter and its relative axes. The overlay supplies hit rectangles. Touch coordinates stay in CSS pixels until projection into the render buffer. With Playwright and Chrome installed, run `node tools/reproduce/lunar/web_touch_check.cjs https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/`. Repeat with `?gfx=webgl2`. These tests use emulated touch in Chrome. Physical devices still need a separate check.

## Local solar time

Hold **J** to move time backward or **L** to move forward. Release to hold the lighting and press **K** to restore the original Sun direction. The camera stays in place. The viewport crosshair marks the ray for flashlight aiming and wheel zoom.

The readout divides a lunar solar day into 24 equal hours. The Sun moves west over the equator at two displayed hours per second of input. The readout stays anchored to the starting longitude. Picking another site changes the local incidence angle while preserving the global Sun direction and session time. This lighting study omits seasonal declination and calendar dates. Set an initial hour in [0, 24) with `?time=8.5` for 08:30 at the starting site.

Compare [08:00](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?track=boots&time=8) and [16:00](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?track=boots&time=16) at Apollo 11. The captures use the WebGPU variant with virtual shadows.

| 08:00 | 16:00 |
| --- | --- |
| ![Morning tread shadow](solar-8.png) | ![Afternoon tread shadow](solar-16.png) |

Run `web_check.js` from the default disk with `?check=clock` to check the crosshair fallback, camera stability, both directions and reset from orbit and 40 m.

## Camera distances

| Keys | Camera distances in order |
|---|---|
| 1 through 5 | 4,200 km, 250 km, 50 km, 5 km, 200 m |
| 6 through 0 | 40 m, 4 m, 65 cm, 8.5 cm, 2 cm |

![Catalogue on the orbital view](catalogue.png)
![Sun at the lunar limb](sun-limb.png)
![South pole from 429.6 km](pole.png)

![Grazing view at two centimetres](clearance.png)
![Crater slopes at a radius of 17 metres](craters.png)

Earlier comparison frames

![Orbit](globe.png)
![Copernicus from 250 km](cop250.png)
![Apollo 11 from 1.2 km](km.png)
![Landing site at 40 m](tilt.png)
![Lander approach at 5 m](near.png)
![Orbital relief at 1134 km](orbit.png)
![Regolith at 88.9 cm](chips.png)
![Regolith at 8.5 cm](sand.png)
![Synthetic dust at 2 cm](grain.png)

## Orbital markers

Hover over a dot or a numbered group. Click an entry to centre its coordinates, then use the wheel to descend. The globe hides objects beyond the limb. The catalogue combines 71 [LROC features](https://data.lroc.im-ldi.com/lroc/view_rdr/SHAPEFILE_ANTHROPOGENIC_OBJECTS) with 39 [additional records and their sources](../lunar/extra-sites.json). The total includes instruments, stages and impact locations. Several payloads share one landing site. The ≈ symbol marks an estimate, a candidate or a reference location such as a rover's delivery site. Objects with no published location are omitted. The selected marker stays visible during approach. Click its edge indicator to return to the site. [Surveyor 5](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?site=Surveyor5&distance=11&time=13) has a model. Its [retrorocket impact](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?site=S5_Retrorocket&distance=1200&time=12) has a reconstructed debris field.

48 hardware entries use 19 shared models including the separate Apollo 11 exhibit. Another 25 impact locations share a debris mesh rotated per site, with its vertices between 1.94 and 3.70 m from the centre. The floor is clear of spacecraft parts. The terrain follows the local grade with a warped crest, slumped walls and an uneven floor. The crater size and fragment shapes are illustrative. The viewer fetches a family within 2 km and releases it after leaving the 3 km neighbourhood of its last instance. The other 37 entries show locations only. SLIM, IM-2 and Luna 23 lie on their side and IM-1 leans by 30°, as reported. Their headings are unknown. The close terrain core fits a local plane from opposite samples across the support footprint. A smooth margin settles small procedural bumps under the rigid body. This reconstructs the local grade and does not measure historical attitudes. Check the decoded contact vertices and demand loading with `node tools/reproduce/lunar/web_hardware_check.cjs "$BUILD_ROOT/web"` against a staged build with Playwright and Chrome installed.

| Surveyor 5 on the local slope, WebGL 2 | Same site, WebGPU Sun VSM |
| --- | --- |
| ![Three pads on the slope](surveyor-low.png) | ![Side view](surveyor-vsm.png) |

Within 52 m of the terrain patch centre, the support footprint also excludes reconstructed tracks from the foot contacts. Rovers stand in their own ruts, turned along the last metres of the track. Co-located experiments share the grade of the larger base. Outside the close core, placement samples the ground at the marker only. These vehicles illustrate a family. Exact vehicle condition, cable drape and individual mission attitudes are outside this reconstruction.

![LRO and the streamed Moon](lro-backdrop.png)

### Inspection transition

![LRO marker approach sampled in Chrome](lro-flight.png)

The initial crescent retains the orbital Sun direction. The inspection light fades in during descent. Scaling the camera and craft together keeps the Moon behind the vehicle during approach. The inspection light is illustrative.

## Ground clearance and focus

At a fixed slant range of 13.9 m the terrain material follows the target. Below 2 m of clearance it blends back to the nearby soil. In a WebGL 2 tilt at 30.46378° N, 158.51863° W and simulated 12:57 the mean green channel in a central 480 × 45 crop stayed between 166 and 168 across four pitches. The original dropped from 166 to 121. The fixture uses daylight because the HUD clock retains the initial longitude across picks.

![Centre focus at Macro 3](macro-focus.png)

Macro views use the original terrain triangles. On terrain without nearby hardware, more of the existing vertices sample the central few metres. The nearest soil chart spans 41 mm and includes seeded grains with a normal map. At a clearance of 2 cm the blur radius is capped at two pixels. This is a procedural reconstruction.

The sun map covers the eye and the inspection target, even on a shallow approach. At low solar elevation the regional fit now reaches its full depth at 2.8 km. In a check at 80.74717° N, 178.22508° E at simulated 07:00, all 49 ground probes were shaded by ridges 30 to 49 km away. The centre ray intersected the shadow of a ridge about 40 km away. At this scale a single shadow texel covered about 26 m.

The orbital atlas filters the outer part of each polar sector to reduce the change of sharpness at 67.5°. Fine contrast can still vary across the join, particularly with oblique views.

The macro camera uses PRISMA depth of field. The centre ray samples the terrain, with a bound estimate for nearby rocks. Only the local scene uses this focus plane. Macro 1 keeps a wide sharp range, Macro 2 narrows it and Macro 3 favours the nearest detail. A short response smooths small distance changes. The close view draws the original ground mesh to avoid simplification at grazing angles. Distant mip levels soften the grain relief. At survey distances gravel follows the soil tint. The two terrain layers use a bounded depth offset based on the camera clipping range. A 28.9 m WebGL 2 capture used the original mesh. The distant hatching with STRATA active still needs a matching view.

The powder and supporting mesh share a generated 1024² grey pigment and
normal map. At [23 cm](tread.png) the 41 mm and 145 mm scales overlap,
with a 560 mm intermediate chart before the 2 m scale. The earlier 2 m chart had 3.9 mm
spacing. The fine mesh uses the UV and tint of the supporting triangle
inside the terrain core. Irregular clusters have no wind-shaped crests.
The two finest fragment groups share 393,129 powder vertices instead of
drawing two overlapping beds with 532,458 vertices.

At grazing angles the edge of the fine bed blends over 18 mm. Adjacent
fragment groups exchange boundary cells using stable spatial seeds.
Individual fragments gradually lose fine relief with distance.

### Slope regression

Compare the [previous frame](slope-before.png) with the [shared material](slope-after.png).
Use a 1280 × 720 frame at 24.96832°, −49.43638°, radius 0.523 m, pitch
0.31259 radians and clearance 0.10024 m. Wait for streaming to settle.
Run `python3 tools/reproduce/lunar/check_powder_edge.py FRAME.png` with
Pillow installed. The check compares clipped inter-row luminance differences
in the centre and sides at matching depths. The ratio should stay within
0.75–1.33 and both means should exceed 3 grey levels. This detects a smooth
rectangle in that view. It does not measure flicker during motion.

![Macro 3 skyline at 26.24404 N, 147.73846 E](macro-horizon.png)

This 2 cm inspection used simulated 09:00 and 23.6 cm orbit radius. Depth of field softens the distant ridge. A separate view near 5.22690° N, 125.51516° W still shows an angular edge in the near ground.

## Bootprints and wheel tracks

[Bootprint](boots.png) · [Tread detail](tread.png) · [Powder at 2 cm](sole-powder.png) · [Lunar Roving Vehicle](lrv.png) · [Lunokhod](lunokhod.png) · [Yutu](yutu.png)

Loose stones are excluded over the entire boot contact area, including transverse ridges. Candidates are rejected by radius before emission so neighbouring fragments keep their placement. The connected fine powder remains. The revised Apollo sole presses 16–19 mm into the simulated soil. Flat transverse treads meet a narrow perimeter channel. Three bands of gradient noise shape the raised outer lip. Suppressing shadow writes in a diagnostic view left the previous periodic ridges visible. The new close mesh samples slope across the tread to reduce diagonal shading artifacts. The right edge remains darker than in the reference. The geometry test covers 61,225 contacts across six poses at 20 µm tolerance. The boot view used 54,448 of 110,000 additional vertices. The default approach six metres west of the lander uses 59,077. Previously this approach sampled a 35 mm tread at 67 mm intervals, producing wide stripes even with cast shadows disabled. The mesh now allocates up to 72 subdivisions at the approach and 24 at adjacent prints. Distant cells average unresolved grooves. Refinement stays local to the landing patch and does not follow every step of a long walk. All five track views finished with no STRATA faults in WebGL and no virtual shadow fallback in WebGPU.

[Stone profile at 2 cm](rock-profile.png) shows the irregular outline and arc-based UVs on a control slope. The original boulder location is unknown.

The web scene reads the same [route catalogue](../lunar-sites.md) as the native viewer. The additional background download contains 34,015 coordinates in 2,132 sections and takes 205 KB. The marks are a visual reconstruction. No individual footfall or tire lug has been surveyed. The [NASA Apollo 11 reference](https://science.nasa.gov/resource/apollo-11-bootprint/) shows the transverse tread, heel and disturbed soil at the margins.

| Visit | Route evidence |
| --- | --- |
| [Apollo 11 bootprints](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?track=boots) | LROC mapping covers 2,105 walking sections across Apollo 11, 12 and 14. |
| [Apollo 17 rover](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?track=lrv), [Apollo 15](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?site=A15_LM&distance=160&time=9), [Apollo 16](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?site=A16_LM&distance=160&time=9) | All nine drives, from the navigation readings of NASA TN D-7469 and the measured Apollo 17 stops. Errors reach 100 m, for Apollo 15 up to 350 m. Final parking legs and walks to the experiments are reconstructed. |
| [Lunokhod 2](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?site=Luna21&distance=160&time=9) | 23 measured positions joined into 28 km of the 39 km drive. |
| [Lunokhod 1](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?track=lunokhod) | Reconstructed past the craters named along the way. Only both ends are measured. |
| [Yutu](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?track=yutu), [Yutu-2](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?site=Yutu2&distance=60&time=9) | Published route maps. Yutu-2 continues after 3 March 2019 as a reconstruction to the published distance. |
| [Pragyan](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?site=Pragyan&distance=60&time=9) | Reconstructed from the described order of drives. The parking place is an estimate. |

Every track runs without a gap from the lander to the vehicle. [WebTracks.h](../../tools/reproduce/lunar/WebTracks.h) presses it into the ground within 60 m of the view centre. [WebRoutes.h](../../tools/reproduce/lunar/WebRoutes.h) drapes it over the remaining terrain to its end and filters each rut to the pixel. From about 100 m upwards the ruts merge into a line that stays at least two pixels wide until the view spans some 100 km, so a drive can be followed from orbit down to a single cleat. Both layers read the height from the uploaded triangles.

The walls of a rut crumble. Six bands of noise between 17 cm and 1.4 mm are fixed to the ground. They bend the wall, break the berm, wear the cleats and drop clods on the floor. The mesh gathers under the camera: at a height of 2 cm its pitch is about 0.3 mm at the focus (1.8 mm on phones) and grows with the distance. Bands finer than the mesh fade out.

Append `&distance=0.25` to an inspection URL to set the starting radius in metres. The normal entry remains the full disk. Track bookmarks initialise their own tangent frame. Hardware loads on approach to its site.

The local mesh shares its perimeter indices with the terrain. Camera height and the dust layer use the same triangles. Only cells around a route receive extra subdivisions, with up to 110,000 additional vertices for walking routes, 165,000 for vehicles (115,000 on phones) and 130,000 when adding new bootprints. The visual boot model has a 33 cm sole with a rounded toe, a narrower heel, nine transverse bars and an uneven rim of displaced grains. The spacing of the footprints and the depth of compression are illustrative.

Run `python3 tools/reproduce/lunar/check_web_tracks.py` with the SDK build environment for 14 cases including the Apollo 11 seismometer, the rover axles and ramp endpoints. It checks edge connectivity, area, the vertex limit, distant impressions and contact positions within 20 µm on the test grid. Use `node tools/reproduce/lunar/web_orbit_check.js` for the separate field-of-view regression (200 views and 2,470,505 visible rays).

## Camera and illumination

The wheel sets the radius to the point of interest. The HUD shows vertical terrain clearance (↕) and radius (↔) separately. At a 17 m radius, drag vertically toward the horizon to lower the eye to the ground. MACRO follows the eye clearance. The simulation keeps the solar direction in the lunar frame and transforms it into the tangent frame during descent. The visible Sun uses the same direction. On the night side a single soft-edged spotlight fades in below 150 km of clearance and reaches full power at 40 km. Move the pointer without clicking to aim. The cone follows the camera ray and can stretch across an inclined slope. It has no separate shadow pass.

![Flashlight at upper left](beam-left.png)
![Flashlight at lower right](beam-right.png)
![Flashlight at two centimetres](beam-macro.png)

The InputFlow AimBeam action wakes an idle night view. To check the light with Playwright, open the default build with `?check=beam` and run `web_check.js`. Compare the three pointer positions at each radius. The script checks the power ramp and frame wakeup. Inspect the saved images for beam shape.

The daylight pass no longer boosts direct light as the camera descends. Ground bounce and sky fill decrease smoothly below the orbital view.

![Sunlit slope at 114 metres](day-slope.png)

## Rendering

AIVERSE Renderer3D and PRISMA handle lighting and temporal resolve. The pinned WebGL 2 backend lacks virtual sun shadow support. A directional map (3072² on fine-pointer desktops without touch and 2048² otherwise) fits the receiver, landing gear and projected shadow at walking distances. The 321² core and 768 rings form one indexed surface with 496,257 vertices and 992,000 triangles before route refinement. Two overlapping chart scales shade the same cluster selection during zoom. The base elevations come from [LOLA and SLDEM2015](../lunar-terrain.md). The web atlas reduces the global DEM to 2,880 × 1,440 samples, about 3.8 km per cell at the equator. Copernicus uses a 1,025² inset at about 178 m per cell. Reflectance is derived from relative linear luminance. Craters below those scales, the Apollo surface relief and loose fragments are illustrative. This demo cannot establish actual grain sizes or landing safety.

## Aerial shadows

At survey distances the directional map uses a fixed orbit footprint and a forward shift based on yaw alone. At close range it gradually extends toward the far slope. Extra depth on the sunward side keeps more of the crater rim in the map. A single map still has a finite reach. The web player requests Renderer3D’s fixed 12-tap filter and skips the blocker search on conventional maps. The previous stable disk could use 128 bilinear comparisons per fragment on each chart. Virtual sun views retain contact hardening.

Run `node tools/reproduce/lunar/web_shadow_flight.cjs "$SITE" webgpu` with Playwright and repeat with `webgl2`. An optional final argument gives a screenshot prefix. The test substitutes a local fixture for a catalogue item only in the served HTML. Its marker is unrelated to the crater. The published catalogue stays unchanged.

In Chrome at 1041 × 1239, the fixture starts at 43.08318°, −120.70069°, local 06:52, range 19.4 km and clearance 10.825 km. Two 1.7 s key holds exercise descent and ascent. Before the change WebGPU submitted two frames per hold (939 and 813 ms between submissions). After the change a repeat recorded 35 and 35 frames with p95 intervals of 51 ms in both directions. WebGL 2 recorded 100 and 101 frames at 17 ms p95. These are intervals between render telemetry updates on one Mac. The test checks movement, map scale and stalls. Inspect captures separately for visible shadow coverage.

### Distant crater shadows

Previously the sunward depth margin was capped at 100 scene units. As the camera approached, the rim left the projection while the shaded point remained under the cursor. The regional camera now fits up to 40 km of extra depth towards the Sun. All draws and picking share the scale. The lateral footprint still follows the receiver.

Below 650 m of camera range the player blends in a single horizon estimate using the existing terrain height query from 1 to 40 km toward the Sun. This per-view light control is exempt from a separate GPU twin. Local shadows still use Renderer3D. A distant shadow boundary within a close view can be approximate because the estimate is shared across the frame.

The flight check also samples a 20 × 20 pixel patch at (660, 860) through 14 wheel steps in each direction from 19.4 km to about 90 m and back. Previously the patch brightened from 1 to 53 on the second step. In Chrome both backends kept it at 1 on all 29 captures. A separate WebGPU check of a lit patch at (520, 510) gave 61–76 throughout descent. Safari WebGL 2 at 800 × 628 recorded a 17 ms median submission interval on both legs of the keyboard flight.

## Surface shading

[Open the Moon](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/) without graphics parameters. The player ships both backends. PlatformWeb chooses the adapter using AIVERSE's default policy. WebGL 2 runs streaming STRATA with PRISMA temporal resolve if WebGPU is unavailable, the adapter is declined or the shader pack cannot load. A missing program or lost device causes the engine to reload once with `gfx=webgl2`. For troubleshooting, [request WebGL 2](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?gfx=webgl2) and inspect `canvas.dataset.backend` in the unified build.

[WebLean.h](../../tools/reproduce/lunar/WebLean.h) draws the terrain, stones and fragments for every profile. The desktop keeps the HDR frame, temporal resolve and depth of field of PRISMA. WebGL 2 also keeps the STRATA index streaming. The HUD reports STRATA OFF on WebGPU, where the engine pin does not admit it. The virtual sun map is requested only when the surface shader cannot be created. The standard shadow path applies otherwise.

[WebCraters.h](../../tools/reproduce/lunar/WebCraters.h) defines one crater field for the whole Moon. Fourteen octaves of cells, 0.75 m to 6 km wide, are cut by the sphere out of a fixed 3D lattice. The cell alone sets the place, diameter, age and tone of a crater. Two wide waves bend every rim and one crater in eight is oval. Fresh craters also have a broken rim, slides on the walls and hummocky ejecta, old ones are worn smooth. The mesh takes over this detail when its vertices can carry it. The terrain mesh carries the octaves that its vertices resolve and the fragment shader adds the narrower ones, with weights that sum to one. A crater therefore stays in place during an approach and only narrower ones appear. Phones read the narrow octaves from a tile repeated at widths of 24 m, 192 m and so on in steps of eight, because their GPUs cannot evaluate the cells per pixel, so their narrow craters differ from the desktop. These craters are procedural. They do not reproduce catalogued ones, and the Apollo 11 raster replaces them within 60 to 320 m of the landing point.

The stones and the pebbles wider than 3 mm are eight models built in Blender by [rocks.py](../../tools/reproduce/lunar/rocks.py), with five levels of detail each. The script writes [LunarRocks.h](../../tools/reproduce/lunar/LunarRocks.h). They are broken, worn blocks and do not reproduce catalogued samples.

[WebRegolith.h](../../tools/reproduce/lunar/WebRegolith.h) adds soil relief from one tile at widths fixed in metres, from 200 m to fractions of a millimetre. The phase of each width, the stones of [LunarGravel.h](../../tools/reproduce/lunar/LunarGravel.h) and the fragments of [WebGrains.h](../../tools/reproduce/lunar/WebGrains.h) use a chart that follows the camera across landing frames, so a nearby change of frame does not move them. A jump of more than 200 km starts a new chart.

At 2 cm the near plane pushes ground beyond about a kilometre into the last hundred-thousandth of the depth range, which PRISMA takes for sky. The surface shader moves it out of that band, otherwise the skyline breaks into blocks.

Build the unified player with [web_gpu_build.sh](../../tools/reproduce/lunar/web_gpu_build.sh). Serve the generated site including shaders.wgslpack as binary. CMake receives AIVERSE_WEBGPU_PACK so the runtime enables automatic selection. This engine pin reads its texture slot layout from the URL. During startup the host temporarily supplies 32 logical slots for the recorded shaders and restores the original address when the device is ready. Explicit slot and tier overrides take precedence. No browser detection is needed.

[web_backend_check.cjs](../../tools/reproduce/lunar/web_backend_check.cjs) tests Chrome on the first and repeat visit, with WebGPU hidden, with the pack unavailable, and with an explicit WebGL 2 override. It checks that the surface shader draws Surveyor 5 at 11 m. Hosts without Tint can add recorded programs to an existing pack with [wgsl_naga.py](../../tools/reproduce/lunar/wgsl_naga.py). On Chrome Metal the night descent reached 2 cm with zero missing programs. Safari 18.6 completed the orbit, 2 cm, horizon and return sequence on WebGL 2 without fetching WGSL locally. Safari WebGPU remains unverified.

For a native Metal check run `genesis_lunar_flight . --still 0.02 frame.png --single-sample --size 480 270` in the build directory with `GENESIS_LUNAR_MEMORY=1`. The finite Copernicus still used 16 page jobs and 36 caster draws before three receiver draws. The native streamed flight and temporal views retain conventional shadows.

## Geometry streaming

A Web Worker builds the portable STRATA hierarchy once per source key. IndexedDB stores its manifest, pinned roots and groups of sibling index pages. The cache keeps up to eight sources. The renderer requests pages based on the visible frustum and projected error. On a repeat visit the worker can reuse a matching manifest. The canvas exposes actual reads, faults, pending requests and residency through `dataset.strataPages`.

The WebGL 2 path keeps source vertices and a full fallback mesh. The 48 MiB limit applies to additional resident indices per source, not total browser memory. The globe, elevation atlas and surface files are ordinary downloads. The browser streams **index pages** from its local database. A cleared or unavailable database requires regeneration or leaves the source mesh visible. The HUD shows STRATA depths only when the renderer submits a cluster selection. OFF can appear during preparation and fast movement while the visible selection is incomplete.

The globe and the connected terrain overlap from 625 to 270 km. From 250 km down the visible surface uses only the connected mesh. The two representations can still differ in contrast between 500 and 350 km. The projected globe fades over the same line of sight. Cluster selection can still change individual silhouettes.

At the surface, MACRO reports actual mesh layers. At 65 cm the first layer shows chips, at 8.5 cm the second adds smaller fragments and at 2 cm the third includes dynamically generated sand. Four overlapping populations of fragments use chart cells, fractured faces and vertex pigment. The two finest populations share a single connected powder bed. There is no baked grain atlas. The terrain beneath the geometry still has a base colour and normal map. At Apollo 11 the close camera shifts toward the Sun to avoid the vehicle. Elsewhere the landing grids sample the same spherical elevation and procedural detail fields. When the local offset exceeds five camera distances (clamped to 48 m through 180 km), the camera moves to a new tangent frame on the sphere. The patch is rebuilt synchronously, which can cause a pause on crossing. Small stones reach 21 m from the origin of the frame, so some appear there after a long pan. The landing vehicle belongs only to its original Apollo frame.

The fine bed and fragments are generated during the flight. Loose fragments use separate 512² mineral pigment and slope fields. Visual references include the [Apollo close-up camera catalog](https://www.lpi.usra.edu/resources/apollo/catalog/alscc/) and [lunar soil grain size distributions](https://ntrs.nasa.gov/citations/19740027286). The generated size distribution is illustrative.

The regional grid now interpolates heights with monotone cubic segments. Sparse elevation samples still produce elongated highlights at low sun. The local far plane stays at least 8,192 m away when pitching across the horizon. Powder on the outer rings inherits the receiving triangle’s UV, tint and normal. Fast eye motion defers new powder tiles, then fills them in batches. Stone coverage can still end visibly at grazing angles.

## Flight checks

With Chrome at 1280 × 720, the local solarG build reached the first interactive disk after 395 ms on a cold visit and 326 ms on reload. Surface data became ready after 1585 and 1490 ms. The second row in the Apollo 11 group selected the retroreflector at 0.6734487°, 23.47307°. Selecting the Surveyor 1 dot centred −2.4745°, −43.3398°. The solar direction is a fixed demonstration phase. The Sun disappears behind the globe on the far side of the orbit.

The polar tiles use separate azimuthal sectors for the colour image and tangent-space slopes. The local view filters the longitude samples near the poles. The source resolution still limits orbital detail. The surface grid uses shorter edges near the landing site and chooses diagonals according to the terrain. The resulting mesh also drives terrain queries.

At 24.96832°, −49.43638° and 2 cm, expanding the near plane for grazing views removed holes in the WebGL skyline. An image check counted columns with a bright patch above a dark gap within 14 pixels of the terrain edge. It found 234 of 1280 columns in solarH, zero in solarI and one in the solarI WebGPU view. This is a single view. The 17 m crater check used 8.69557°, 28.62976°. The position of the original stair-step shadow report is unknown, so that exact view remains unverified.

## Zoom regression checks

The first grain layer now uses a five-by-five neighbourhood with two overlapping populations. The visible set settles by 1.4 m. The powder bed follows smooth undulations. Small impact circles have been removed. On a grazing view the close shadow fit stays proportional to the camera distance.

| Run with Playwright CLI | Frames or measurement |
| --- | --- |
| [web_continuity.js](../../tools/reproduce/lunar/web_continuity.js) | 29 stops in both directions, including [1.10 m](metre.png) and [0.987 m](below.png) |
| [web_boundary.js](../../tools/reproduce/lunar/web_boundary.js) | Same site at [598.5 km](598.png), [590 km](590.png) and back. The ground uses one chart throughout the globe overlap. |
| [web_trips.js](../../tools/reproduce/lunar/web_trips.js) | Four round trips to MACRO 3. Observe WASM and JS separately from process RSS. |
| [Grazing view at 2 cm](powder.png) | Directional shadow resolution 41.75 micrometres per texel at this angle. |

An instrumented 2200 × 1234 Chrome run showed two leaked depth targets per return to orbit before the retirement fix. On the repeated run after the fix the depth target count stayed at seven, texture counts were 41 / 42 / 41 and live buffer bytes were 83 / 229 / 83 MiB. This counts WebGL buffers separately from textures. The WASM heap stayed at 166 MiB. RSS peaked above 1 GiB on a cold load. The reported 20 GB process usage was not reproduced.

## Chrome checks

In the initial 1280 × 720 streaming test before adding orbital tiles after worker preparation, 479 of 494 moving frames used STRATA. The other 15 used the full source mesh. The session read 4,920 groups totalling 38.54 MB with no page faults. At 1.2 km, Apollo 11 used 17.78 MB and Copernicus used 19.15 MB of resident indices in the separate route test. Browser storage and total process memory are separate measurements.

## Orbital appearance

The [default](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/) shades a neutral grey surface with LROC reflectance. The same luminance curve applies to every tile and to the starter preview. It preserves the outline of the dark maria. The [relief view](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?orbit=relief) uses one constant grey value. It skips secondary colour downloads and the 6144 × 3072 colour atlas, saving 96 MiB of nominal GPU storage including mips. The startup globe still includes a colour preview. Both modes use a 1.65 multiplier on the normal strength for visibility. This artistic choice does not increase DEM resolution.

The [colour view](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?orbit=photo) retains the previous LROC colour and normal response. The orbit setting leaves the local soil material unchanged. Run `node tools/reproduce/lunar/web_orbit_check.js` to test visibility and the file handoff for all three variants.

[Grey](orbit-grey.png) · [Relief](orbit-relief.png) · [Original colour](orbit-photo.png)

On a 1280 × 720 pass from 4200 to 1200 and 430 km the grey and colour modes each requested 32 JPEG files (7,775,413 bytes). Relief alone used 16 (4,944,838 bytes). Small craters are still soft at 430 km.

## Orbital streaming

[Full disk](orbit-full.png) and [429.6 km](orbit-low.png) at 2200 × 1240. The selector clips each 45° sector against the lunar horizon and the four view planes. Camera changes cancel obsolete fetches and free queued file contents. A received page remains in its fixed GPU slot for return visits. Below 115 km the orbital layer has no requests. The shell still uses preallocated GPU atlases, so the primary savings are transfer and decode costs.

In Chrome at 1280 × 720, solarK selected 16 pairs at 4200 km, two at 250 km and zero at 50 km. Artificially delaying the responses and leaving the orbit cancelled three outstanding pairs. On return all 16 completed. A reference scan of 845,000 rays in 200 poses found no missed tile, including oblique views, narrow windows, poles and longitude wrap.

## Loading

Use the [web build steps](../lunar-budget/README.md). Only the launcher, runtime, compressed WebAssembly and globe block startup. After the first frame the browser fetches the integrity-checked surface files in parallel and prepares one resource per frame. Descent waits at 650 km if the site is still loading. The previous site-only build loaded 5,023,210 bytes before its first frame. The first disk uses a 2048 × 1024 preview generated directly from the same LROC master as the high-resolution tiles. After the first interactive frame the browser prioritizes visible tiles around the view centre. The 32 tile pairs populate a 6144 × 3072 colour atlas and an 8192 × 4096 RG8 normal atlas. With mipmaps the two atlases together take approximately 181 MiB on the GPU. These allocations are separate from the preview and the STRATA index budget. Supply GENESIS_LUNAR_ORBIT_COLOR from the [NASA CGI Moon Kit](https://svs.gsfc.nasa.gov/4720/) and GENESIS_LUNAR_ORBIT_NORMAL from LOLA LDEM_64 as described in [web_orbit.py](../../tools/reproduce/lunar/web_orbit.py). Without the source files the packer uses lower-resolution data.

To reproduce, open Chrome at 1280 × 720 with a clean cache, then reload with caching enabled. Inspect the Performance marks `lunar-ready` for the first interactive frame and `lunar-site-ready` for scene preparation. Press 0 from orbit, check the distance and MACRO indicator and inspect the console for errors.

Check the worker console messages separately from site readiness. Wait until STRATA reports a range. Repeat with a point far from Apollo 11. Compare coordinates before and after a round trip, verify that the lander is absent and pan across grain tiles at 2 cm. Check Space, Home and wheel zoom from both sides of the globe.

Use the [Playwright CLI script](../../tools/reproduce/lunar/web_check.js) with an open tab and a writable capture directory. The script drives the wheel through 1.2 km, 40 m and all three MACRO tiers. It also checks STRATA disk reads and the memory budget at Apollo 11 and Copernicus.

Run [web_walk.js](../../tools/reproduce/lunar/web_walk.js) through the same CLI for sustained WASD and a vertical drag. At 40 m, the recorded pass covered 225 m over 516 frames without a change of zoom. Recentring stalled for 647 ms.

Public Chrome on Metal captures at [16 m](vsm16.png) and [2 cm](vsm2.png). The trip between captures took 21.6 s including camera settling. Both reported zero shader fallbacks.

### Cast shadows at grazing incidence

At −45.71267°, 177.72726°, local 06:07, the WebGL 2 directional map used to switch off at 450 m. With continuous coverage the change in dark pixel fraction on two crossings fell from 16.6 percentage points to at most 0.5. At 140.9 m the footprint remained at 0.164 m per texel during turns and translation. Local changes at low solar elevation remain possible. This test tracks whole-frame coverage and cannot detect every moving edge.

Compare [the original virtual map](vsm-before.png) with [the enlarged local frame](vsm-after.png) at 13.73760°, 24.90553°, 2 cm. Look to the right of the central rock. The first run already reported 30 virtual receiver draws but the 7.32 mm minimum texel lost the projected shadow. The second captured 32 receiver draws with 32 page jobs and zero shader fallbacks.

Below 1 m the WebGPU camera and objects scale together, reaching 128 renderer units per metre at 8.5 cm. The 15/2048 unit texel then represents 57 µm. Grain placement stays in physical metres. Only the inner ±61 m caster range participates in the enlarged frame. The outer ring still contributes to the colour image.

To repeat in Chrome, open the WebGPU link at 1280 × 720, wait for the landing data and drag from (1210,350) to (1205,407) on the initial disk. Descend to 2 cm and inspect at a low angle. Check the cast shadow visually as well as SUN VSM in the HUD.

The final WebGPU build also passed the 16 m → 2 cm → 16 m return with 6 → 21 → 6 receiver draws at Apollo 11. One earlier prototype lost the WebGPU device during descent. The final two routes completed without device loss. The first frame after a jump may report WAIT. The 32 page updates at grazing incidence remain expensive.

### Android phones

Touch devices use the phone profile. `?profile=phone` and `?profile=full` override the choice. The target is 30 frames per second on a 4 GB phone with an Adreno 610 in Chrome with WebGL 2.

- [WebLean.h](../../tools/reproduce/lunar/WebLean.h) draws the ground, stones, grains and equipment with four small shaders. Shadow map, camera and passes stay with Renderer3D. Shadows use one hardware compare, which saves about 5 ms a frame there. There is no HDR target. The canvas resolves four samples in tile memory.
- [WebRegolith.h](../../tools/reproduce/lunar/WebRegolith.h) supplies the soil. One generated 1024² tile holds slope, reflectance and height of clods, chips and worn pits. The shader adds it at widths fixed in metres, each 6.4 times narrower than the last, and reads up to three neighbours per pixel. Zooming in fades narrower widths in. The wider ones stay in place. The height channel casts grain shadows. The reflectance follows Lommel-Seeliger in part. The relief is statistical and shows no surveyed stones.
- [WebBlocks.h](../../tools/reproduce/lunar/WebBlocks.h) keeps every level of detail in one static index buffer. Tiles leave out boot treads narrower than a pixel. The mesh coarsens when frames take longer than 29 ms.
- The orbital atlases have half the side length. The page may queue two frames.

Measured on 22 December 2026 on a Galaxy A05s with Android 15 and a visible tab. The canvas has at most 285,000 pixels. Each view settles for seven seconds before a three second sample while the sun moves. The first group is Apollo 11.

| View | Frames per second | 95th percentile frame |
|---|---:|---:|
| 50 km | 50.3 | 32 ms |
| 200 m | 39.0 | 34 ms |
| 40 m | 42.0 | 35 ms |
| 4 m | 29.8 | 58 ms |
| 65 cm | 33.7 | 41 ms |
| 8.5 cm | 34.2 | 38 ms |
| 2 cm | 37.8 | 36 ms |
| Apollo 11 bootprint, 79 cm | 29.1 | 52 ms |
| Apollo 17 rover track, 3.8 m | 27.2 | 60 ms |
| Apollo 17 rover track, 65 cm | 29.0 | 56 ms |
| Apollo 17 rover track, 2 cm | 37.2 | 36 ms |
| Lunokhod 1 track, 3.5 m | 39.8 | 36 ms |
| Lunokhod 2, 8 m | 34.9 | 39 ms |
| Surveyor 5, 9 m | 43.8 | 32 ms |

At the rover track the browser, renderer and GPU processes of Chrome held 742 to 801 MB (PSS).

The build published on 21 December ran at 0.6 to 7.8 frames per second with 1.1 to 1.2 GB. Results vary between runs. With 440,000 pixels the views from 4 m down gave 25 to 28 frames per second. A direct jump from kilometres to a macro view still drops frames while the prints are carved.

### Safari graphics memory at the horizon

On Safari 18.6 WebGL 2 the operating system attributed up to 29 GB of unmapped graphics memory to WebContent. RSS missed this charge. In an isolated reproduction the footprint jumped from 1.7 to 15 GiB during descent while the instrumented upload total increased by only 22 MiB. Synchronizing readback alone still reached 10 GiB. Omitting nonzero-offset indexed draws in a diagnostic run stopped the spike but removed geometry.

WebStrata now gathers the indices of the selected resident nodes into one zero-offset draw per single-material surface. The original vertices, visibility selection, page requests and parent coverage remain in use. Reuse an unchanged node list and wait on the preceding submission before replacing a buffer. After PRISMA settles, stop drawing unchanged views until navigation, a resize or new data requires another frame. WebGPU waits outside the host loop to avoid aging out virtual shadow feedback.

Run a local SafariDriver with remote automation enabled and pass its port to [web_safari_memory.py](../../tools/reproduce/lunar/web_safari_memory.py) along with the site URL. The script creates an isolated session and measures the largest increase in macOS physical footprint among WebContent processes. Other tabs can affect this number. The 2400 MiB abort threshold is sampled, so transient peaks can exceed it. The script closes only its own session.

The first patched public WebGL build (321176ab) reached a peak increase of 1940 MiB over one orbit → 2 cm → mouse tilt and eight seconds stationary → orbit route. STRATA showed 0–13 during the hold and 0–3 after return. In a separate 2200 × 1258 check at 303.2 m, 468 ranges were grouped and the whole scene took five renderer draws. The largest observed WebContent footprint settled to 949 MiB. The 1 GiB target remains open.

### Fine regolith in MACRO 3

[WebGL 2](regolith.png) and [WebGPU](regolith-vsm.png) at 13.73760°, 24.90553° and 2 cm show the same loose bed with different shadow backends. The earlier grazing-angle comparison above predates this material. In the [earlier grazing view](regolith-low.png), detail still falls off on distant slopes.

WebGrains.h generates the powder bed in the landing frame. A deterministic distribution of 118,000 samples in three size groups produces two shared mipmapped fields for loose fragments during the flight. The top grain at a texel determines its pigment and the relief gradient determines its normal. Each texel covers about 10 µm on flat ground. These are statistical visual details, not a reconstruction of individual lunar particles. No grain images are downloaded. The coarser fragments and the connected bed are meshes.

For a repeat test use the Safari command above with `--cycles 3`. Keep the same session through all returns and compare the current footprint increases at like positions, separately from the running peak.

Safari 18.6, previous pigment build on localhost, three cycles with one session. At 2 cm after tilting, the largest current WebContent increase was 1687, 1674 and 1680 MiB. Three seconds after returning to orbit it was 1549, 1555 and 1546 MiB respectively. The sampled peak was 1722 MiB. No unbounded growth was observed in this run.

### Track build memory check

Safari 18.6, one local WebGL session, three descents from orbit to 2 cm with horizon tilt. WebContent physical footprint increased by up to 2,096 MiB over baseline. Return samples were 1,883, 1,915 and 1,923 MiB. This exceeds the 1 GiB target and the previous build. Three cycles cannot establish long-term stability.

## First-person exploration

Choose Astronaut or press F. Walk with WASD, hold Shift for a short bounding run
and use Space or Jump to leave the ground. Drag to look, or use one finger
to look and two to move. Sound toggles synthesized inhalation and exhalation. The visor
and sound disappear on exit. The scene keeps up to 192 impressions in memory
across local terrain rebuilds until the tab reloads. They deform the ground mesh and its collision surface. Jump motion uses 1.62 m/s² and a 1.15 m/s takeoff speed.
The 45° upward and 50° downward limits are artistic settings. There is no
simulation of suit pressure. Movement tests loaded equipment and larger stones, without a full rigid body simulation.

The default clock uses the browser's local minute at the initial longitude.
J and L take manual control. K resynchronizes. A time query parameter in
[0,24) overrides the clock for reproductions. Lighting is an equatorial
study. Each of the six Apollo sites shows a US flag during surface operations,
before liftoff. Eagle also shows a reconstructed commemorative plaque.
The astronaut uses the NASA 3D Resources DigitalSpace mesh with new skinning
and materials. Run web_suit.py with DracoPy 2.2.0 to regenerate the web rig.
The ordinary build reads the baked rig. The English overlay checks local
terrain and intervening loaded hardware. Small procedural rocks are omitted
from the visibility query.

Run web_visibility_check.cjs with Node. Run web_eva_check.cjs with the staged
directory as first argument for a Chromium WebGL 2 walk, sprint, jump,
audio toggle, clock reset and model-load check. The GPU build also records
the corresponding WebGPU shader permutations. Test the illuminated cloth
at A11_LM, range 14 m, hour 10. For grazing detail use A15_SIVB at 12.3 m
and hour 14.12. The broad chart now spans 6 m at a 3 m clearance.

## Object dates and motion

See the [110-object hardware and trail audit](audit.md). The card shows the UTC lunar event date, the operator country or organization and the reported outcome. Yellow covers completed missions, green denotes reported operations, red marks a failure before the intended work started, and grey indicates an uncertain state. Passive laser reflectors can remain useful after rover shutdown. White clusters contain multiple states. Chang'e 4 is stationary. Its last review expires on 2027 jan 20 unless renewed. No current rover position stream has been established.

The orbital marker follows [JPL Horizons](https://ssd.jpl.nasa.gov/horizons/manual.html) using the browser clock, independently of solar controls. Observer -85 sees target 301. Samples give east-positive Moon-fixed longitude, latitude and centre range every minute. Interpolate in Cartesian space using the last two samples and the next sample, with at most 30 seconds of extrapolation after coverage ends. Hide the estimate beyond that window or behind the Moon. The daily workflow refreshes lro.json on gh-pages. The browser checks that branch hourly and can use a staged snapshot. For a local snapshot redirect python3 tools/reproduce/lunar/lro_feed.py to lro.json beside the staged index. This is a trajectory estimate, not live telemetry.

References include [NASA missions](https://science.nasa.gov/moon/missions/), [NASA laser ranging](https://science.gsfc.nasa.gov/solarsystem/planetarysystems/projects/605/), [Chang'e 4 status](https://www.planetary.org/space-missions/change-4), [ispace M2](https://2022.ispace-inc.com/news-en/?p=7671), [LROC](https://lroc.im-ldi.com/images/402) and [Chang'e 3 imagery](https://www.planetary.org/space-images/change-3-lander-from-the-southeast). The Earth mesh samples earth_atmos_2048.jpg and earth_clouds_1024.png from [three.js example textures](https://github.com/mrdoob/three.js/tree/dev/examples/textures/planets). The cloud layer is static.

The flashlight casts shadows from rocks and hardware. Terrain and suit casting are excluded in the night beam to avoid false occlusion from the projected ground plane. The solar halo uses a radial intensity falloff without spokes.

## Crater names

[Tycho](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?crater=Tycho&time=12.1), [Copernicus](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?crater=Copernicus&time=12.1) and [Little West](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?crater=Little%20West&time=12.1) have direct inspection bookmarks. The regional layer uses up to twelve translucent, depth-tested meshes sampled against the same surface as the camera. It fades at close range and on the way out to orbit. It does not write into the terrain height field.

The 1,616 entries in craters.tsv come from the [USGS Gazetteer of Planetary Nomenclature](https://planetarynames.wr.usgs.gov/GIS_Downloads), lunar centre points, reviewed 2026 dec 20. Columns give latitude, east longitude, diameter in km and approved name. The selection includes approved AA craters with nonzero diameter and the astronaut-named Little West. Coordinates refer to the real Moon. Small bowls and rims are illustrative and can differ from the mapped features.

The [Tranquility Base overview](https://science.nasa.gov/svs/a-new-look-at-the-apollo-11-landing-site/) informs the flat landing area. The authored local height raster covers the instruments out to 60 m and fades into the regional field over the next 260 m. This is a reconstruction. The powered approach, fine ground relief and debris are not a surveyed digital twin.

![WebGL view of the Tycho name projected on the surface](tycho-name.png)

![Apollo 11 seismometer with the mapped walking corridor at 9.6 m eye height](seismometer-tracks.png)

### Orbiter inspection and crater detail

The tracking camera streams the visible LROC reflectance and LOLA relief tiles. A secondary, illustrative normal layer supplies small depressions below the source resolution. Do not interpret these as mapped features.

Select the moving LRO pin to inspect the [orbiter](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?site=LRO). Drag and zoom use the existing flight actions. The camera flies into the moving frame. Scroll out beyond 36 m to release tracking and return to lunar orbit above the spacecraft. The JPL estimate drives the subpoint, altitude above a 1737.4 km sphere and one-second speed estimate. The model attitude, scale and lighting are illustrative. With expired data the model remains available without a ground track.

[Model B by NASA, Brian E. Kumanchik and Christian A. Lopez](https://science.nasa.gov/3d-resources/lunar-reconnaissance-orbiter-b/). Run `node web_lro.mjs input.glb orbiter.glb` in the lunar reproduction directory with glTF Transform 4.2.1, draco3dgltf and sharp installed. The bake decodes Draco, keeps PNG maps, and adds a silver insulation chart and photovoltaic strings. The compressed model is fetched only on selection.

Regenerate atlas.bin with web_atlas.py before staging. LATLAS02 keeps the 5760 × 2880 LDEM16 grid at 8 m height increments. The regional mesh has 896 rings and 640 spokes. Below the measured grid spacing, wall breaks, secondary bowls, fractured gravel and individual treads are illustrative. Crater decals fade by projected size inside the 270 km terrain pass. Compare [Titov](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?crater=Titov) and [Little West](https://chromealex.github.io/AIVERSE-SDK-GENESIS/moon/?crater=Little%20West).

Macro 3 samples the centre sightline against terrain up to 1.6 m ahead, trying lower rays if necessary. At close range the centre ray also tests approximate bounds of the larger stones. A nearby rock can therefore resolve at Macro 3 while the surrounding soil remains at Macro 2. A separate procedural basalt colour and slope pair follows the rock surface. The chips and pits are illustrative.

The browser stages regional sampling, UV generation and gravel placement over successive frames during orbital descent. It keeps the globe visible until the terrain is ready. Nearby grain updates prioritise the centre with a four millisecond soft budget checked between uploads. A single upload can exceed that budget. Wheel paths reserve subdivisions for the whole nearby traverse before refining the nearest cleats. The Chang'e 3 route follows its published map. Run check_web_tracks.py for contact and coverage checks from both ends.

### Approach verification

Chrome WebGL2, 980 × 550. In a local run, 24 wheel events from orbit reached 195 km. The largest requestAnimationFrame interval fell from 883 ms to 67 ms. A second approach reached 221 km with a 50 ms maximum. From 3.8 m to 2 cm at Titov the maximum fell from 250 ms to 33 ms. The final runs included the settling period after zoom. These measure browser scheduling. GPU presentation, full-screen Safari and slow connections can differ. The orbital globe can remain visible during a fast descent until the regional mesh is ready.

![Macro 3 on a nearby rock at an 8.5 cm camera distance](basalt-close.png)
