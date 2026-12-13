#!/bin/sh
set -eu
: "${BUILD_ROOT:?export BUILD_ROOT pointing to an external build directory}"
case "$BUILD_ROOT" in /*) ;; *) echo "Use an absolute BUILD_ROOT" >&2; exit 1 ;; esac
here=research/atmospheric-physics
cd "$(dirname "$0")/../.."
work=$(mktemp -d "$BUILD_ROOT/rce.XXXXXXXX")
export PYTHONDONTWRITEBYTECODE=1
compile() {
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -O3 -Isrc "$1" -o "$2"
}
sh "$here/longwave/verify.sh"
compile "$here/shortwave/check.cpp" "$work/sw"
"$work/sw" > "$work/sw.csv"
diff -u "$here/shortwave/controls.csv" "$work/sw.csv"
compile "$here/thermo.cpp" "$work/thermo"
"$work/thermo"
compile "$here/run.cpp" "$work/run"
"$work/run" "$work"
python3 -B "$here/score.py" "$work"
python3 -B "$here/figures.py" "$work"
if [ -n "${CIA_CACHE:-}" ]; then
    python3 -B "$here/cia.py" "$CIA_CACHE" "$work"
    diff -u "$here/results/cia.csv" "$work/cia.csv"
fi
python3 -B "$here/regression.py" "$work"
echo "Fresh outputs under BUILD_ROOT/$(basename "$work")"
