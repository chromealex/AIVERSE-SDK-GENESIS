#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/morphospace10-integration
: "${BUILD_ROOT:?external build directory}"
export PYTHONDONTWRITEBYTECODE=1
export MORPH_NATIVE="$BUILD_ROOT/native"
export PYTHONPATH="$PWD:$PWD/tests"
stage=inputs
trap 'if [ "$?" -ne 0 ];then echo "Morphospace check failed at $stage" >&2;fi' EXIT
python3 -B "$d/inputs.py"
case "${1:-}" in
    --audit) python3 -B "$d/audit.py"; exit ;;
    --sweep|"") ;;
    *) exit 2 ;;
esac
stage=build
sh "$d/build.sh"
stage=isolation
python3 -B "$d/isolation.py"
stage=wire
python3 -B "$d/wire.py"
stage=traits
python3 -B "$d/transition_check.py" "$BUILD_ROOT/grid.csv"
cmp "$BUILD_ROOT/grid.csv" "$d/results/grid.csv"
stage=geometry
python3 -B tests/morphospace_geometry.py "$d"/results/glb/*.glb >"$BUILD_ROOT/geometry.jsonl"
cmp "$BUILD_ROOT/geometry.jsonl" "$d/results/geometry.jsonl"
stage=negative
python3 -B "$d/negative.py" >"$BUILD_ROOT/negative.txt"
cmp "$BUILD_ROOT/negative.txt" "$d/results/negative.txt"
stage=export
python3 -B "$d/inputs.py" --export
if test "${1:-}" = --sweep;then
    stage=transitions
    python3 -B "$d/sweep.py"
    python3 -B "$d/analyze.py" "$BUILD_ROOT/sweep/all.csv" "$BUILD_ROOT/sweep"
    gzip -dc "$d/results/all.csv.gz" | cmp - "$BUILD_ROOT/sweep/all.csv"
    cmp "$BUILD_ROOT/sweep/pairs.csv" "$d/results/pairs.csv"
fi
echo 'Morphospace checks complete in selected scope'
