#!/bin/sh
set -eu
cd "$(git rev-parse --show-toplevel)"
: "${BUILD_ROOT:?set external BUILD_ROOT}"
mkdir -p "$BUILD_ROOT"
b=$(mktemp -d "$BUILD_ROOT/c6.XXXXXX")
d=research/ms10q-r4-c6
mkdir -p "$b/morphospace/r4"
cp morphospace/*.py "$b/morphospace/"
cp morphospace/r4/field.py "$b/morphospace/r4/"
while read -r sha name; do
    git show "$sha:morphospace/r4/$name.py" > "$b/morphospace/r4/$name.py"
done <<'PINS'
e07733912c66c909793f4c527ddfd26bccb855a4 union
6c0457ca780a09e3365e726ee78cb617ee7deb6c refine
1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0 tree
b8dfa9c59e340b9f83cf07418d48de37f3808f03 __init__
4afe84fc36a34ee0c7b4b9b8e7b490768a1e16b5 extract
1a30c1c5e6715ed628a2d2ef6daa843130738243 attribution
PINS
export PYTHONPATH="$b" PYTHONDONTWRITEBYTECODE=1
python3.11 -B "$d/test_field.py" > "$b/results.json"
cat "$b/results.json"
cmp "$b/results.json" "$d/results.json"
python3.11 -B "$d/integration.py" > "$b/integration.json"
cat "$b/integration.json"
cmp "$b/integration.json" "$d/integration.json"
