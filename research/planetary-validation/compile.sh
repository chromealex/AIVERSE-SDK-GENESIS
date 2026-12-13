#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${BUILD_ROOT:?}" "${AIVERSE_ROOT:?}"
test "$(git -C "$AIVERSE_ROOT" rev-parse HEAD)" = c5e0fffd57dd87bfadba64f05ce50342fc02ab11
for mode in 0 1; do
  dir="$BUILD_ROOT/native"
  set --
  if [ "$(uname -s)" = Darwin ]; then
    target=$(sed -n 's/^CMAKE_OSX_DEPLOYMENT_TARGET:STRING=//p' "$dir/CMakeCache.txt")
    if [ -n "$target" ]; then export MACOSX_DEPLOYMENT_TARGET="$target"; fi
    for arch in $(lipo -archs "$dir/specimens$mode"); do set -- "$@" -arch "$arch"; done
  fi
  c++ "$@" -std=c++20 -O2 -DAIVERSE_NUMERIC_FLOAT=$mode -I../../src -isystem "$AIVERSE_ROOT" \
      -isystem "$AIVERSE_ROOT/libraries/include" probe.cpp \
      "$dir/CMakeFiles/specimens$mode.dir/src/"*.cpp.o "$dir/libhost$mode.a" -o "$BUILD_ROOT/planet$mode"
done
