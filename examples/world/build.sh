#!/usr/bin/env bash
# Builds the viewer of worlds into OUT. Run with the pinned emsdk active (AGENTS.md).
#   AIVERSE_ROOT=... BUILD_ROOT=... examples/world/build.sh OUT          PROFILE=1: names of functions stay, for tools/bench/world_glide.mjs --profile
set -eu
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT to the pinned AIVERSE checkout}"
: "${BUILD_ROOT:?Set BUILD_ROOT on the build volume}"
src=$(cd "$(dirname "$0")" && pwd); out=${1:?Where to put the page}; mkdir -p "$out"
emcmake cmake -S "$src" -B "$BUILD_ROOT/world" -DCMAKE_BUILD_TYPE=Release "-DAIVERSE_ROOT=$AIVERSE_ROOT" "-DGENESIS_NAMES=${PROFILE:-OFF}" > /dev/null
cmake --build "$BUILD_ROOT/world" --target genesis_world genesis_pictures --parallel "${JOBS:-8}" &
rules=$(cat "$src"/Abode*.h "$src/Footing.h" "$src/HamletKit.h" "$src/../../src/"{Mass,Raised,Cast,Fabric}.h | cksum | cut -d" " -f1)      # what a browser keeps of the forms of houses is good for these sources only
lives=$(cat "$src"/Descended*.h "$src/../../src/"{Descent,Embryo,Flesh,Skeleton,Soma,Salts,Climb,Cloak,CloakSky,CloakSoma,Pigment,Locomotion,DetMath}.h | cksum | cut -d" " -f1)      # and what it keeps of the animals of a planet, for these
em++ -std=c++20 -O3 -msimd128 "-DGENESIS_FORMS=\"$rules\"" "-DGENESIS_LIVES=\"$lives\"" -I"$src/../../src" -I"$AIVERSE_ROOT" "$src/Worker.cpp" "$src/Relief.cpp" "$src/../planet/Open.cpp" -o "$out/ground.js" -sMODULARIZE -sEXPORT_NAME=GenesisGround \
  -sENVIRONMENT=worker,web -sALLOW_MEMORY_GROWTH -sMEMORY_GROWTH_LINEAR_STEP=8MB -sSTACK_SIZE=1MB -sEXPORTED_FUNCTIONS=_malloc,_free -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAP32,UTF8ToString
# The search for houses, in a worker of its own (homes-worker.js): the same bits in every browser as on any computer.
em++ -std=c++20 -O3 -msimd128 -ffp-contract=off -I"$src/../../src" -I"$src" -I"$AIVERSE_ROOT" "$src/Homes.cpp" "$src/Village.cpp" "$src/LaterYard.cpp" "$src/../planet/Open.cpp" -o "$out/homes.js" -sMODULARIZE -sEXPORT_NAME=GenesisHomes -sENVIRONMENT=worker,web -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=1MB \
  -sEXPORTED_FUNCTIONS=_malloc,_free -sEXPORTED_RUNTIME_METHODS=HEAPU8,UTF8ToString
wait %1
cp "$BUILD_ROOT/world/engine.js" "$BUILD_ROOT/world/engine.wasm" "$BUILD_ROOT/world/pictures.js" "$BUILD_ROOT/world/pictures.wasm" "$src/world.js" "$src/age.js" "$src/then.js" "$src/era.js" "$src/lives.js" "$src/fall.js" "$src/helm.js" "$src/inside.js" "$src/gas.js" "$src/holes.json" "$src/neutrons.json" "$src/suns.json" "$src/rogues.json" "$src/clusters.json" "$src/nebulae.json" "$src/../atlas/time.js" "$src/../atlas/star.js" "$src/../atlas/glass.js" "$src/../atlas/touch.js" "$src/ground-worker.js" "$src/homes-worker.js" "$src/homes-pool.js" "$src/index.html" "$src/systems.json" "$src/worlds.json" "$src/destroyer.bin" "$out/"
mkdir -p "$out/plants"; cp "$src"/../atlas/plants/* "$out/plants/"
cp -r "$src/clusters" "$src/nebulae" "$src/galaxies" "$src/neutrons" "$src/plants" "$src/town" "$src/landmarks" "$src/plots" "$src/walk" "$src/sun" "$src/../atlas/sea" "$src/../atlas/heights" "$src/wreck" "$out/"
cp "$src/cosmos.js" "$out/"; cp -r "$src/cosmos" "$out/"      # the history of the Universe
rm -rf "$out/animals"; cp -r "$src/animals" "$out/animals"; cp "$src/fauna.json" "$out/animals/"
rm -rf "$out/bygone"; cp -r "$src/bygone" "$out/bygone"; cp "$src/bygone.js" "$src/bygone.json" "$out/"
mkdir -p "$out/sky"; cp "$src/data/stars.bin" "$src/data/milkyway.jpg" "$src/../site/galaxy.webp" "$out/sky/"
rm -rf "$out/materials"; cp -r "$src/materials" "$out/materials"; cp "$src/../atlas/ground/stones.bin" "$out/"
rm -rf "$out/ready"; cp -r "$src/ready" "$out/ready"      # houses for the first minute, until those of the visitor are found
rm -rf "$out/traffic"; cp -r "$src/traffic" "$out/traffic"
rm -rf "$out/descended"; cp -r "$src/descended" "$out/descended"      # who came of the choosing of the planets, reckoned beforehand (DescendedKept.h)
mkdir -p "$out/seasons" "$out/silt"; cp "$src/seasons/earth.bin" "$out/seasons/"; cp "$src/silt/earth.bin" "$out/silt/"
cp "$src/../solar/dive.json" "$out/giants.json"; cp "$src/traces.txt" "$out/"; cp "$src/../planets/earth-photo-half.jpg" "$out/earth-half.jpg"
