#!/bin/sh
set -eu
cd "$(git rev-parse --show-toplevel)"
: "${BUILD_ROOT:?set external BUILD_ROOT}"
mkdir -p "$BUILD_ROOT"
b=$(mktemp -d "$BUILD_ROOT/bounds.XXXXXX")
d=research/ms10q-r41-c6
mkdir -p "$b/morphospace/r4"
cp morphospace/*.py "$b/morphospace/"
cp morphospace/r4/*.py "$b/morphospace/r4/"
git show c4d85e082c7330b2c6a12dafb2de27aa9dd0a215:morphospace/r4/field.py > "$b/morphospace/r4/baseline.py"
git show afcb89c9c0d4eb67274864f8ed5f16acf065d85e:morphospace/r4/refine.py > "$b/morphospace/r4/refine.py"
git show 27cd1c1801bdb2437ca95818cca703b05f906601:research/ms10q-r41-c25/proof.py > "$b/proof.py"
export PYTHONPATH="$b" PYTHONDONTWRITEBYTECODE=1
python3.11 -B "$d/check.py" > "$b/results.json"
cat "$b/results.json"
cmp "$b/results.json" "$d/results.json"
git show 34d7d4ffd438eae62f904fa209878eb396064c9b:morphospace/r4/contacts.py > "$b/morphospace/r4/contacts.py"
python3.11 -B "$d/peer.py"
