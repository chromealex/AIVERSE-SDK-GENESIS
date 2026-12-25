#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${BUILD_ROOT:?external build directory}" "${AIVERSE_ROOT:?pinned engine}"
b="$BUILD_ROOT/native"
export TMPDIR="$BUILD_ROOT/tmp"
mkdir -p "$b" "$TMPDIR"
stage=engine
trap 'if [ "$?" -ne 0 ];then echo "Morphospace build failed at $stage" >&2;fi' EXIT
python3 -B "$AIVERSE_ROOT/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" --rev c5e0fffd57dd87bfadba64f05ce50342fc02ab11 --target native >"$b/engine.log" 2>&1
case "$(uname -s)" in
    Darwin) set -- "-DCMAKE_OSX_ARCHITECTURES=$(uname -m)" ;;
    *) set -- ;;
esac
stage=configure
cmake -S . -B "$b" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG" "-DGENESIS_MORPH_FULL_REPLAY=${MORPH_FULL_REPLAY:-OFF}" "$@" >"$b/configure.log" 2>&1
stage=package
cmake --build "$b" --parallel "${MORPH_BUILD_JOBS:-3}" --target check0 check1 >"$b/package.log" 2>&1
stage=ctest
ctest --test-dir "$b" -j2 >"$b/tests.log" 2>&1
grep -E 'Passed|tests passed' "$b/tests.log"
