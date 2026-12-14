#!/bin/sh
set -eu
cd "$(git rev-parse --show-toplevel)"
: "${BUILD_ROOT:?set external BUILD_ROOT}"
mkdir -p "$BUILD_ROOT"
b=$(mktemp -d "$BUILD_ROOT/r42.XXXXXX")
d=research/ms10q-r42-c6
export BUILD_ROOT="$b" PYTHONDONTWRITEBYTECODE=1
rev=a671a602201e57dca8bfc03adfbf071d0acd683f
git archive "$rev" research/ms10q-r42-c23 research/ms10q-r41-c23 | tar -xf - -C "$b"
src="$b/research/ms10q-r42-c23"
for f in assemble.py pins.json; do
    grep -q "$(shasum -a 256 "$src/$f" |cut -d' ' -f1)" "$src/FREEZE.md"
done
git show 2fd36ebd271af55367b927db0d2042a9772b99e2:research/ms10q-r42-c25/proof.py > "$b/proof.py"
python3.10 -B "$src/assemble.py"
cmp morphospace/r4/field.py "$b/r42/morphospace/r4/field.py"
for s in 1 2; do
    export PYTHONHASHSEED=$s
    export PYTHONPATH="$b/r41:$b/r41/tests:$b"
    python3.10 -B "$d/post.py" control "$b/control-$s"
    export PYTHONPATH="$b/r42:$b/r42/tests:$b"
    python3.10 -B "$d/post.py" candidate "$b/control-$s" "$b/records-$s" > "$b/out-$s"
done
for name in control records out; do cmp "$b/$name-1" "$b/$name-2"; done
cat "$b/out-1"
cmp "$b/out-1" "$d/contact.json"
