#!/bin/sh
set -eu
freeze=$(git rev-parse --verify "$1^{commit}")
export BUILD_ROOT=$(mktemp -d "${BUILD_ROOT:?}/paired.XXXXXXXX")
d=research/ms10q-r42-c23
out="$BUILD_ROOT/ms10q-r42-c23"
old="$BUILD_ROOT/ms10q-r41-c23"
mkdir "$out" "$old"
git show "$freeze:$d/FREEZE.md" > "$out/manifest"
for f in assemble.py pins.json;do
  git show "$freeze:$d/$f" > "$out/$f"
  grep -q "$(shasum -a 256 "$out/$f"|cut -d' ' -f1)" "$out/manifest"
done
for f in stage.py probe.py pins.json synthetic.py run.sh;do
  git show "25818cdad49175161173401d4ef7d0563a60438e:research/ms10q-r41-c23/$f" > "$old/$f"
done
git show 2fd36ebd271af55367b927db0d2042a9772b99e2:research/ms10q-r42-c25/proof.py > "$out/proof.py"
python3 -B "$out/assemble.py"
cmp morphospace/r4/contacts.py "$BUILD_ROOT/r42/morphospace/r4/contacts.py"
for s in 1 2;do
  export PYTHONHASHSEED=$s
  for mode in r41 r42;do
    export PYTHONPATH="$out:$BUILD_ROOT/$mode:$BUILD_ROOT/$mode/tests"
    python3 -B research/ms10q-r42-c12/replay.py "$mode" > "$out/$mode-$s.txt"
  done
done
for mode in r41 r42;do cmp "$out/$mode-1.txt" "$out/$mode-2.txt";done
cat "$out/r42-1.txt"
