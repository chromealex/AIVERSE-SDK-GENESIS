#!/bin/sh
set -eu
d=research/ms10q-r42-c7
: "${BUILD_ROOT:?use a dedicated external directory}"
export PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="$BUILD_ROOT/r42:$BUILD_ROOT/r42/tests"
old=research/ms10q-r41-c23
src=research/ms10q-r42-c23
mkdir -p "$BUILD_ROOT/$src" "$BUILD_ROOT/$old"
for file in stage.py pins.json probe.py synthetic.py run.sh; do
  git show "25818cdad49175161173401d4ef7d0563a60438e:$old/$file" > "$BUILD_ROOT/$old/$file"
done
if [ "$#" = 0 ]; then
  git show "ae4c5073452a53492efc8f0d9ddd39b3452c1824:$src/assemble.py" > "$BUILD_ROOT/$src/assemble.py"
  cp "$d/synthetic.json" "$BUILD_ROOT/$src/pins.json"
else
  export C23_FREEZE="$1"
  git cat-file -e "$1:$src/FREEZE.md"
  for file in assemble.py pins.json; do
    git show "$1:$src/$file" > "$BUILD_ROOT/$src/$file"
  done
fi
python3.10 -B "$BUILD_ROOT/$src/assemble.py"
for s in 1 2; do
  PYTHONHASHSEED=$s python3.10 -B "$d/check.py" > "$BUILD_ROOT/unit-$s"
done
cmp "$BUILD_ROOT/unit-1" "$BUILD_ROOT/unit-2"
cat "$BUILD_ROOT/unit-1"
if [ "$#" != 0 ]; then
  python3.10 -B "$d/compare.py"
fi
