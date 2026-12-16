# Earth grazer close-up study

An opt-in art study for [roadmap items 6 and 7](../ROADMAP.md), materials and the demo scene. The starting profile had circular head sections with both sensors near the mouth, smooth unbranched rods and the same deep ridged surface over the cheek and neck. A [roe deer portrait](https://naturfotografen-forum.de/o1936562-Sch%C3%B6nheit) guided the eye position, the depth of the ears and the transition between the forehead and muzzle. The geometry and textures are generated in C++.

## Metal comparison

| Original | Close-up profile |
|---|---|
| ![Original head](fauna/grazer-head-before.jpg) | ![Refined head](fauna/grazer-head-after.jpg) |
| ![Original body](fauna/grazer-body-before.jpg) | ![Refined body](fauna/grazer-body-after.jpg) |

The two pairs are full 1280 × 720 Metal frames, encoded as JPEGs. Each shows Earth grazer 68 on founder line 1 in the same scene at frame 15. The native Walk clock at that frame read 0.18789 s in all four captures. CPU pose calculation and the live terrain were enabled. The offline portrait camera isolates one render instance at LOD 0. It follows the animal's simulated trajectory and leaves its population and locomotion untouched.

## What changes

* `src/MorphGrazer.h` reshapes the existing head and neck sweeps, narrows the flank and adds mass around the shoulder and haunch. Skull, ear, antler, tail and hoof proportions scale with the source plan. The warm coat still inherits the plan colour. A pale muzzle, graded eye socket, lower-leg markings and finer relief break up the surface. Two short alpha-cutout fur shells copy the skinned mesh and facial offsets.
* Curved pinnae, the corneal surface with a horizontal pupil, rims of the eyelids, a recessed nose pad, tines and cloven hooves attach to existing bones. The face remains on one skin. The plan retains the leg axes and graph. Moving the sensor attachment changes the number of automatically generated stations, so consumers should use the exported leg nodes rather than fixed indices.
* `GENESIS_SCENE_GRAZER_DETAIL=1` requests this profile for the scene's native grazer breeds. The cache suffix `-grazer1` keeps the standard bodies available. A supported plan needs fur, a near-horizontal trunk, four legs, an elongated neck, two head sensors and either two head antennae or none. Other plans keep the normal bake. The scene keeps its default profile when the flag is absent. The flag has no effect on externally supplied GLBs.

## Reproduce

Build the scene's `genesis_bake` and `genesis_wild` targets. Set `SCENE_BIN` to their directory and `BUILD_ROOT` to the external build directory. Use a fresh cache or warm it once before recording. Run with both values of `DETAIL`, using the same preset and camera.

```sh
DETAIL=1
export AIVERSE_BACKGROUND=1 AIVERSE_BENCH_UNCAPPED=1 GENESIS_QUALITY=medium
export GENESIS_WILD_SCRIPT=portrait GENESIS_WILD_REGIONAL=0 GENESIS_WILD_REALM=0
export GENESIS_WILD_GOVERNOR=0 GENESIS_WILD_FIGURE=0 GENESIS_WILD_COMPUTE=cpu
export GENESIS_WILD_ASYNC_LOAD=0 GENESIS_WILD_CLOSE=1 GENESIS_WILD_ALARM=0
export GENESIS_WILD_ANGLE=100 GENESIS_WILD_FOCUS=24 GENESIS_WILD_HEIGHT=69
export GENESIS_WILD_DISTANCE=87 GENESIS_WILD_PITCH=3
export GENESIS_SCENE_BAKER="$SCENE_BIN/genesis_bake" GENESIS_SCENE_CACHE="$BUILD_ROOT/portrait-cache"
export GENESIS_SCENE_RECORD="$BUILD_ROOT/head-$DETAIL" GENESIS_SCENE_RECORD_FRAMES=17
export GENESIS_SCENE_GRAZER_DETAIL="$DETAIL"
mkdir -p "$GENESIS_SCENE_RECORD"
"$SCENE_BIN/genesis_wild" '{"preset":"earth","seed":0,"creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]}'
```

For the body pair change the output directory and set angle, focus, height, distance and pitch to 107, 0, 40, 205 and 4 respectively. Angle is in degrees, pitch in hundredths of a radian. Focus, height and distance are percentages of standing height. Bake the individual asset with this command.

```sh
"$SCENE_BIN/genesis_bake" tests/gait_earth.vector.json "$BUILD_ROOT/grazer.glb" --seed 8 --gravity .994 --grazer-detail
```

## Acceptance and remaining work

`tests/scene_bake.py` compares the same founder in both profiles. The native outputs had 16 clips with identical names and durations. All 588 sampled toe positions matched across Walk, Trot and Gallop. Two separate detailed bakes produced identical GLB bytes, and the six-legged 3 g fixture retained the original GLB. The structural checker reads sparse facial offsets and the complete weight vector keyed at each expression sample.

| Cost per loaded founder | Original | Close-up |
|---|---:|---:|
| LOD 0 triangles | 17,846 | 66,616 |
| Most distant LOD triangles | 428 | 38,894 |
| GLB bytes | 2,477,504 | 6,062,680 |
| Scene-reported GPU allocation | 5.8 MB | 72.3 MB |

The profile is suitable for single-animal review. Fur levels replace the usual crowd simplification, so the distant body remains expensive. Before enabling this for herds, restore the standard distant geometry and measure GPU memory with the same species count. The coat still reads as a short pile in grazing light. Test directional guard hairs, shadowing at the roots and an independently animated ear and eyelid against side and frontal footage. Check head movement and sole contact on slopes throughout a stride. This study preserves joint trajectories but does not measure sole penetration for every pose or establish photographic fidelity.
