#!/bin/sh
set -eu
cd "$(git rev-parse --show-toplevel)"
: "${BUILD_ROOT:?set external BUILD_ROOT}"
mkdir -p "$BUILD_ROOT"
b=$(mktemp -d "$BUILD_ROOT/c6.XXXXXX")
d=research/ms10q-r42-c6
mkdir -p "$b/morphospace/r4"
cp morphospace/*.py "$b/morphospace/"
cp morphospace/r4/*.py "$b/morphospace/r4/"
git show c4d85e082c7330b2c6a12dafb2de27aa9dd0a215:morphospace/r4/field.py > "$b/morphospace/r4/baseline.py"
export PYTHONPATH="$b" PYTHONDONTWRITEBYTECODE=1
python3.10 -B "$d/check.py" > "$b/results.json"
cat "$b/results.json"
cmp "$b/results.json" "$d/results.json"
git show 5c26b99337bec28ab9bbeb1a44c3f8051b2883e5:morphospace/r4/contacts.py > "$b/morphospace/r4/contacts.py"
python3.10 -B "$d/peer.py"
