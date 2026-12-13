#!/bin/sh
set -eu
: "${BUILD_ROOT:?Set BUILD_ROOT on the build volume}"
dir="$BUILD_ROOT/interior"
mkdir -p "$dir"
ref=research/planetary/interior
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -pedantic -Isrc "$ref/run.cpp" -o "$dir/run"
"$dir/run" "$dir"
for f in carbon epochs impact; do
    cmp "$ref/$f.csv" "$dir/$f.csv"
done
