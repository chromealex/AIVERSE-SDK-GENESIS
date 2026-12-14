#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r4-c11
: "${BUILD_ROOT:?external build directory}"
mkdir -p "$BUILD_ROOT"
case "$(cd "$BUILD_ROOT" && pwd -P)/" in "$(pwd -P)/"*) exit 2 ;; esac
out=$(mktemp -d "$BUILD_ROOT/c11.XXXXXXXX")
git archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e morphospace > "$out/source.tar"
tar -xf "$out/source.tar" -C "$out"
r=morphospace/r4
mkdir -p "$out/$r"
git show "b8dfa9c59e340b9f83cf07418d48de37f3808f03:$r/__init__.py" > "$out/$r/__init__.py"
git show "1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0:$r/tree.py" > "$out/$r/tree.py"
git show "4afe84fc36a34ee0c7b4b9b8e7b490768a1e16b5:$r/extract.py" > "$out/$r/extract.py"
git show "560a38d228cf65481e418e44923d958e4eee1633:$r/refine.py" > "$out/$r/refine.py"
cp "$r/budget.py" "$out/$r/"
for case in success max_nodes max_leaves max_samples max_triangles success support support; do
    PYTHONPATH="$out" python3 -B "$d/smoke.py" "$case" >> "$out/runs.jsonl"
done
cp "$out/runs.jsonl" "$BUILD_ROOT/runs.jsonl"
echo synthetic-only-ok
