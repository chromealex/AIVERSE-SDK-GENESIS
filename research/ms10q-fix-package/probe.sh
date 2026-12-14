#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-fix-package
: "${BUILD_ROOT:?external directory required}"
test "$#" -ge 2
mkdir -p "$BUILD_ROOT"
probe=$(python3 -B "$d/pins.py" "$1" "$2")
shift 2
export Q1_ROOT="$BUILD_ROOT/$probe"
sh "$d/quick.sh" "$@"
