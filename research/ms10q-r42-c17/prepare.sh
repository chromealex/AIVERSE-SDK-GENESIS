#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${BUILD_ROOT:?}" "${AIVERSE_ROOT:?}"
s="$BUILD_ROOT/r42"
mkdir -p "$s"
git archive 8558f981 |tar -xf - -C "$s"
test ! -e "$s/src/Core20Types.h"
cd "$s"
unset PYTHONPATH
export TMPDIR="$s/tmp"
mkdir -p "$TMPDIR"
cmake -S . -B native -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG" "-DCMAKE_OSX_ARCHITECTURES=$(uname -m)" -DGENESIS_MORPH_FULL_REPLAY=OFF >config.log 2>&1
cmake --build native --parallel 3 --target check0 check1 >build.log 2>&1
