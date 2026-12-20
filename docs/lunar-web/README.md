# Lunar flight in WebGL 2

[Open the demo](https://chromealex.github.io/AIVERSE-SDK-GENESIS/). The first frame shows the lunar disk from 4,200 km. Drag the lunar disk to rotate it and click a point to centre the view. Zoom using the wheel. The first inward wheel gesture also picks a location under the pointer if the globe has not been rotated. Home returns to the initial Apollo 11 coordinates. Space has no action. Drag vertically with the left button held to tilt toward the horizon and horizontally to turn. Use WASD to travel relative to the camera below 700 km and geographically above that height and M to toggle generated detail. H switches to the horizon at 16 m.

| Keys | Camera distances in order |
|---|---|
| 1 through 5 | 4,200 km, 250 km, 50 km, 5 km, 200 m |
| 6 through 0 | 40 m, 4 m, 65 cm, 8.5 cm, 2 cm |

![Orbit](globe.png)
![Copernicus from 250 km](cop250.png)
![Apollo 11 from 1.2 km](km.png)
![Landing site at 40 m](tilt.png)
![Lander approach at 5 m](near.png)
![Orbital relief at 1134 km](orbit.png)
![Regolith at 88.9 cm](chips.png)
![Regolith at 8.5 cm](sand.png)
![Synthetic dust at 2 cm](grain.png)

## Rendering

AIVERSE Renderer3D and PRISMA handle lighting and temporal resolve. The pinned WebGL 2 backend lacks virtual sun shadow support. A directional 2048² map fits the receiver, landing gear and projected shadow at walking distances. The 321² core and 768 rings form one indexed surface with 496,257 vertices, 992,000 triangles, common normals and a single material projection. Two overlapping chart scales shade the same cluster selection during zoom. The base elevations come from [LOLA and SLDEM2015](../lunar-terrain.md). The web atlas reduces the global DEM to 2,880 × 1,440 samples, about 3.8 km per cell at the equator. Copernicus uses a 1,025² inset at about 178 m per cell. Reflectance is derived from relative linear luminance. Craters below those scales, the Apollo surface relief and loose fragments are illustrative. This demo cannot establish actual grain sizes or landing safety.

## Virtual sun shadows

The default WebGL 2 demo uses streaming STRATA with PRISMA temporal resolve. Use the [separate desktop WebGPU build](https://chromealex.github.io/AIVERSE-SDK-GENESIS/vsm/?gfx=webgpu&webgpuslots=32) for virtual sun shadows. The pinned engine allows SunVSM on desktop WebGPU, Metal and Vulkan. It rejects WebGPU for portable STRATA. In the alternate browser build the HUD reports STRATA OFF and the renderer uses the original indexed surface. FXAA supplies spatial antialiasing because temporal colour resolve prevents admission of SunVSM in this renderer.

The WebGPU build requests virtual pages within 24 m. The caster set covers the complete local ground rings to approximately 3 km, the landing vehicle where present, stones and active grains. The camera far plane is at most 1,920 m in that range. The current finite region fits the SunVSM bounds contract. The HUD shows SUN VSM with the count of actual receiver draws. WAIT means the renderer has not yet used the requested pages. Inspect `canvas.dataset.sunVsm` for the binding, admission, page jobs and pipeline fallbacks. At other distances the standard shadow path applies.

Build this version with [web_gpu_build.sh](../../tools/reproduce/lunar/web_gpu_build.sh). Serve the generated site including shaders.wgslpack as binary. Append `?gfx=webgpu&webgpuslots=32` to the URL. The optional landing query accepts a distance in metres, for example `&landing=16`. On Chrome using Metal the 39-program pack covered the complete flight with four virtual receiver draws at 16 m and 19 at 2 cm. It adds 1,151,369 bytes. The local view does not certify virtual shadows on the entire Moon.

For a native Metal check run `genesis_lunar_flight . --still 0.02 frame.png --single-sample --size 480 270` in the build directory with `GENESIS_LUNAR_MEMORY=1`. The finite Copernicus still used 16 page jobs and 36 caster draws before three receiver draws. The native streamed flight and temporal views retain conventional shadows.

## Geometry streaming

A Web Worker builds the portable STRATA hierarchy once per source key. IndexedDB stores its manifest, pinned roots and groups of sibling index pages. The cache keeps up to eight sources. The renderer requests pages based on the visible frustum and projected error. On a repeat visit the worker can reuse a matching manifest. The canvas exposes actual reads, faults, pending requests and residency through `dataset.strataPages`.

The WebGL 2 path keeps source vertices and a full fallback mesh. The 48 MiB limit applies to additional resident indices per source, not total browser memory. The globe, elevation atlas and surface files are ordinary downloads. The browser streams **index pages** from its local database. A cleared or unavailable database requires regeneration or leaves the source mesh visible. The HUD shows STRATA depths only when the renderer submits a cluster selection. OFF can appear during preparation and fast movement while the visible selection is incomplete.

The globe and the connected terrain overlap from 630 to 345 km. The projected globe fades over the same line of sight. Cluster selection can still change individual silhouettes.

At the surface, MACRO reports actual mesh layers. At 65 cm the first layer shows chips, at 8.5 cm the second adds smaller fragments and at 2 cm the third includes dynamically generated sand. Four overlapping populations of fragments use world cells, a location seed, fractured faces and vertex pigment. The finest population includes a connected bed of fines. There is no baked grain atlas. The terrain beneath the geometry still has a base colour and normal map. At Apollo 11 the close camera shifts toward the Sun to avoid the vehicle. Elsewhere the landing grids sample the same spherical elevation and procedural detail fields. Selecting the same coordinate repeats its local fragment seed. Surface grains are local to the selected landing frame. The appearance of unresolved features can change between independent landings. When the local offset exceeds five camera distances (clamped to 48 m through 180 km), the camera moves to a new tangent frame on the sphere. The patch is rebuilt synchronously. A pause and a change to loose fragments can occur on crossing. The landing vehicle belongs only to its original Apollo frame.

The fine bed and fragments are generated during the flight. Two shared 512² fields describe mineral pigment and slope. Visual references include the [Apollo close-up camera catalog](https://www.lpi.usra.edu/resources/apollo/catalog/alscc/) and [lunar soil grain size distributions](https://ntrs.nasa.gov/citations/19740027286). The generated size distribution is illustrative.

## Zoom regression checks

The first grain layer now uses a five-by-five neighbourhood with two overlapping populations. The visible set settles by 1.4 m. The powder bed adds two sizes of shallow depressions and granular rims. On a grazing view the close shadow fit stays proportional to the camera distance.

| Run with Playwright CLI | Frames or measurement |
| --- | --- |
| [web_continuity.js](../../tools/reproduce/lunar/web_continuity.js) | 29 stops in both directions, including [1.10 m](metre.png) and [0.987 m](below.png) |
| [web_boundary.js](../../tools/reproduce/lunar/web_boundary.js) | Same site at [598.5 km](598.png), [590 km](590.png) and back. The ground uses one chart throughout the globe overlap. |
| [web_trips.js](../../tools/reproduce/lunar/web_trips.js) | Four round trips to MACRO 3. Observe WASM and JS separately from process RSS. |
| [Grazing view at 2 cm](powder.png) | Directional shadow resolution 41.75 micrometres per texel at this angle. |

An instrumented 2200 × 1234 Chrome run showed two leaked depth targets per return to orbit before the retirement fix. On the repeated run after the fix the depth target count stayed at seven, texture counts were 41 / 42 / 41 and live buffer bytes were 83 / 229 / 83 MiB. This counts WebGL buffers separately from textures. The WASM heap stayed at 166 MiB. RSS peaked above 1 GiB on a cold load. The reported 20 GB process usage was not reproduced.

## Chrome checks

In the initial 1280 × 720 streaming test before adding orbital tiles after worker preparation, 479 of 494 moving frames used STRATA. The other 15 used the full source mesh. The session read 4,920 groups totalling 38.54 MB with no page faults. At 1.2 km, Apollo 11 used 17.78 MB and Copernicus used 19.15 MB of resident indices in the separate route test. Browser storage and total process memory are separate measurements.

## Loading

Use the [web build steps](../lunar-budget/README.md). Only the launcher, runtime, compressed WebAssembly and globe block startup. After the first frame the browser fetches four integrity-checked files in parallel and prepares one resource per frame. Descent waits at 650 km if the site is still loading. The previous site-only build loaded 5,023,210 bytes before its first frame. This version starts with about 3.06 MB and loads another 8,459,250 bytes in the background. After the first interactive frame, the orbital renderer requests visible 1024² normal tiles, centre first. All 32 JPEGs together are 10,593,520 bytes. The 8192 × 4096 RGBA8 allocation with mipmaps costs about 171 MiB on the GPU even if only a few tiles are fetched. The first disk remains visible while its replacement fills. The published tiles use LOLA LDEM_64. Set GENESIS_LUNAR_ORBIT_NORMAL as described in [web_orbit.py](../../tools/reproduce/lunar/web_orbit.py) to reproduce them. Without that source the packer uses the lower-resolution V5 grid.

To reproduce, open Chrome at 1280 × 720 with a clean cache, then reload with caching enabled. Inspect the Performance marks `lunar-ready` for the first interactive frame and `lunar-site-ready` for scene preparation. Press 0 from orbit, check the distance and MACRO indicator and inspect the console for errors.

Check the worker console messages separately from site readiness. Wait until STRATA reports a range. Repeat with a point far from Apollo 11. Compare coordinates before and after a round trip, verify that the lander is absent and pan across grain tiles at 2 cm. Check Space, Home and wheel zoom from both sides of the globe.

Use the [Playwright CLI script](../../tools/reproduce/lunar/web_check.js) with an open tab and a writable capture directory. The script drives the wheel through 1.2 km, 40 m and all three MACRO tiers. It also checks STRATA disk reads and the memory budget at Apollo 11 and Copernicus.

Run [web_walk.js](../../tools/reproduce/lunar/web_walk.js) through the same CLI for sustained WASD and a vertical drag. At 40 m, the recorded pass covered 225 m over 516 frames without a change of zoom. Recentring stalled for 647 ms.

Public Chrome on Metal captures at [16 m](vsm16.png) and [2 cm](vsm2.png). The trip between captures took 21.6 s including camera settling. Both reported zero shader fallbacks.

### Cast shadows at grazing incidence

Compare [the original virtual map](vsm-before.png) with [the enlarged local frame](vsm-after.png) at 13.73760°, 24.90553°, 2 cm. Look to the right of the central rock. The first run already reported 30 virtual receiver draws but the 7.32 mm minimum texel lost the projected shadow. The second captured 32 receiver draws with 32 page jobs and zero shader fallbacks.

Below 1 m the WebGPU camera and objects scale together, reaching 128 renderer units per metre at 8.5 cm. The 15/2048 unit texel then represents 57 µm. Grain placement stays in physical metres. Only the inner ±61 m caster range participates in the enlarged frame. The outer ring still contributes to the colour image.

To repeat in Chrome, open the WebGPU link at 1280 × 720, wait for the landing data and drag from (1210,350) to (1205,407) on the initial disk. Descend to 2 cm and inspect at a low angle. Check the cast shadow visually as well as SUN VSM in the HUD.

The final WebGPU build also passed the 16 m → 2 cm → 16 m return with 6 → 21 → 6 receiver draws at Apollo 11. One earlier prototype lost the WebGPU device during descent. The final two routes completed without device loss. The first frame after a jump may report WAIT. The 32 page updates at grazing incidence remain expensive.

### Safari graphics memory at the horizon

On Safari 18.6 WebGL 2 the operating system attributed up to 29 GB of unmapped graphics memory to WebContent. RSS missed this charge. In an isolated reproduction the footprint jumped from 1.7 to 15 GiB during descent while the instrumented upload total increased by only 22 MiB. Synchronizing readback alone still reached 10 GiB. Omitting nonzero-offset indexed draws in a diagnostic run stopped the spike but removed geometry.

WebStrata now gathers the indices of the selected resident nodes into one zero-offset draw per single-material surface. The original vertices, visibility selection, page requests and parent coverage remain in use. Reuse an unchanged node list and wait on the preceding submission before replacing a buffer. After PRISMA settles, stop drawing unchanged views until navigation, a resize or new data requires another frame. WebGPU waits outside the host loop to avoid aging out virtual shadow feedback.

Run a local SafariDriver with remote automation enabled and pass its port to [web_safari_memory.py](../../tools/reproduce/lunar/web_safari_memory.py) along with the site URL. The script creates an isolated session and measures the largest increase in macOS physical footprint among WebContent processes. Other tabs can affect this number. The 2400 MiB abort threshold is sampled, so transient peaks can exceed it. The script closes only its own session.

The first patched public WebGL build (321176ab) reached a peak increase of 1940 MiB over one orbit → 2 cm → mouse tilt and eight seconds stationary → orbit route. STRATA showed 0–13 during the hold and 0–3 after return. In a separate 2200 × 1258 check at 303.2 m, 468 ranges were grouped and the whole scene took five renderer draws. The largest observed WebContent footprint settled to 949 MiB. The 1 GiB target remains open.

### Fine regolith in MACRO 3

[WebGL 2](regolith.png) and [WebGPU](regolith-vsm.png) at 13.73760°, 24.90553° and 2 cm show the same loose bed with different shadow backends. The earlier grazing-angle comparison above predates this material. In the [current grazing view](regolith-low.png), detail still falls off on distant slopes.

WebGrains.h builds shallow impact bowls and disturbed rims in the local geometry. A deterministic distribution of 118,000 samples in three size groups produces two shared mipmapped fields during the flight. The top grain at a texel determines its pigment and the relief gradient determines its normal. Each texel covers about 20 µm on flat ground. These are statistical visual details, not a reconstruction of individual lunar particles. No grain images are downloaded. The coarser fragments and the connected bed are meshes.

For a repeat test use the Safari command above with `--cycles 3`. Keep the same session through all returns and compare the current footprint increases at like positions, separately from the running peak.

Safari 18.6, final pigment build on localhost, three cycles with one session. At 2 cm after tilting, the largest current WebContent increase was 1687, 1674 and 1680 MiB. Three seconds after returning to orbit it was 1549, 1555 and 1546 MiB respectively. The sampled peak was 1722 MiB. No unbounded growth was observed in this run.
