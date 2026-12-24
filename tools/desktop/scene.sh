#!/usr/bin/env bash
# The scene for the application: the one the site shows, of the same commit, built without the station (GENESIS_NO_STATION). With the pinned emsdk active (AGENTS.md):
#   AIVERSE_ROOT=... BUILD_ROOT=... tools/desktop/scene.sh SITE OUT          SITE: a checkout of gh-pages; bundle.py takes OUT as --scene
set -euo pipefail
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT to the pinned AIVERSE checkout}"
: "${BUILD_ROOT:?Set BUILD_ROOT on the build volume}"
site=${1:?A checkout of gh-pages}; out=${2:?Where to put the scene}; home=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); src="$BUILD_ROOT/source"
commit=$(head -n 1 "$site/world/COMMIT.txt"); engine=$(sed -n 's/^engine //p' "$site/world/COMMIT.txt")
[ "$(git -C "$AIVERSE_ROOT" rev-parse HEAD)" = "$engine" ] || { echo "The scene of the site is made with the engine $engine" >&2; exit 1; }
git -C "$home" cat-file -e "$commit^{commit}" 2>/dev/null || { echo "Fetch the branch COMMIT.txt names: $commit is not here" >&2; exit 1; }
[ -d "$src" ] || git -C "$home" worktree add -q --detach "$src" "$commit"
git -C "$src" checkout -q --detach "$commit"
grep -q GENESIS_NO_STATION "$src/examples/world/CMakeLists.txt" || { echo "$commit does not know GENESIS_NO_STATION yet" >&2; exit 1; }
emcmake cmake -S "$src/examples/world" -B "$BUILD_ROOT/world" -DCMAKE_BUILD_TYPE=Release "-DAIVERSE_ROOT=$AIVERSE_ROOT" -DGENESIS_NO_STATION=ON > /dev/null
cmake --build "$BUILD_ROOT/world" --target genesis_world --parallel "${JOBS:-4}"
mkdir -p "$out"; cp "$BUILD_ROOT/world/engine.js" "$BUILD_ROOT/world/engine.wasm" "$site/world/COMMIT.txt" "$out/"
