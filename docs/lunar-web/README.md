# Lunar flight in WebGL 2

[Open the demo](https://chromealex.github.io/AIVERSE-SDK-GENESIS/). The first frame shows the lunar disk from 4,200 km. Press Space to descend, or use the wheel. Drag with the left button to look around. WASD moves the target. H switches to the horizon at 16 m.

| Keys | Camera distances in order |
|---|---|
| 1 through 5 | 4,200 km, 250 km, 50 km, 5 km, 200 m |
| 6 through 0 | 40 m, 4 m, 65 cm, 8.5 cm, 2 cm |

![Orbit](globe.png)
![Landing site at 40 m](tilt.png)
![Horizon at 5 m](near.png)
![Synthetic dust at 2 cm](grain.png)

## Rendering

AIVERSE Renderer3D and PRISMA handle lighting and temporal resolve. The pinned WebGL 2 backend lacks virtual sun shadow support. A directional 2048² map fits the receiver, landing gear and projected shadow at walking distances. The region and local 513² grid share relief around their boundary. The local terrain, fragments and regional craters are synthetic. They cannot establish actual crater positions or grain sizes at Apollo 11.

The browser uses indexed meshes. STRATA pages are available in the [native flight](../lunar-strata.md). BAKED identifies the browser's colour and tangent-normal maps. The first tier starts at 120 m, the second at 85 cm and the third at 10.5 cm. At 2 cm a 1024² map spans 25.6 mm. Sunlight remains dynamic. The target moves 6 m toward the sun below 10 m to avoid descending through the vehicle. Representation switches can remain visible during zoom. At regional scale the distribution of craters still looks too dense near the centre.

## Loading

Use the [web build steps](../lunar-budget/README.md). Only the launcher, runtime, compressed WebAssembly and globe block startup. After the first frame the browser fetches three integrity-checked files in parallel and prepares one resource per frame. Descent waits at 500 km if the site is still loading. The previous site-only build loaded 5,023,210 bytes before its first frame. This version starts with 2,314,227 bytes and loads another 3,820,249 bytes in the background. The entire visit transfers more data on a cold cache.

To reproduce, open Chrome at 1280 × 720 with a clean cache, then reload with caching enabled. Inspect the Performance marks `lunar-ready` for the first interactive frame and `lunar-site-ready` for scene preparation. Press 0 from orbit, check the distance and BAKED indicator and inspect the console for errors.

Local Chrome measured 419 / 285 ms to the first interactive frame and 875 / 711 ms to site readiness on cold / repeat visits respectively. The 40 m and 5 m captures include the four contact zones. The terrain generator checks that the space between them retains relief.
