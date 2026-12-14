#!/bin/sh
set -eu
freeze=$(git rev-parse --verify "$1^{commit}")
d=research/ms10q-r41-c23
out=$(mktemp -d "${BUILD_ROOT:?}/paired.XXXXXXXX")
export BUILD_ROOT="$out"
git show "$freeze:$d/FREEZE.md" > "$out/manifest"
for f in stage.py pins.json; do
  git show "$freeze:$d/$f" > "$out/$f"
  grep -q "$(shasum -a 256 "$out/$f" | cut -d' ' -f1)" "$out/manifest"
done
git show 27cd1c1801bdb2437ca95818cca703b05f906601:research/ms10q-r41-c25/proof.py > "$out/proof.py"
export PYTHONPATH="$out:$out/r41:$out/r41/tests"
python3.11 -B "$out/stage.py"
cmp morphospace/r4/contacts.py "$out/r41/morphospace/r4/contacts.py"
for seed in 1 2; do
  PYTHONHASHSEED=$seed python3.11 -B research/ms10q-r41-c12/replay.py > "$out/$seed.txt"
done
cmp "$out/1.txt" "$out/2.txt"
cat "$out/1.txt"
