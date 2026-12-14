#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r41-c11
: "${BUILD_ROOT:?external build directory}"
mkdir -p "$BUILD_ROOT"
case "$(cd "$BUILD_ROOT" && pwd -P)/" in "$(pwd -P)/"*) exit 2 ;; esac
out=$(mktemp -d "$BUILD_ROOT/c11.XXXXXXXX")
git archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e morphospace > "$out/source.tar"
tar -xf "$out/source.tar" -C "$out"
python3 -B "$d/stage.py" "$out"
for version in r4 r41; do
    for case in gap touch early axis centre multi mesh nodes samples leaves triangles; do
        PYTHONPATH="$out" python3 -B "$d/smoke.py" "$version" "$case" >> "$out/runs.jsonl"
    done
done
cp "$out/runs.jsonl" "$BUILD_ROOT/runs.jsonl"
