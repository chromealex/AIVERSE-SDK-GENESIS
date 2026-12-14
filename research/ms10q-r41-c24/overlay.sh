#!/bin/sh
set -eu
mkdir -p "${BUILD_ROOT:?}"
BUILD_ROOT=$(mktemp -d "$BUILD_ROOT/overlay24.XXXXXXXX")
export BUILD_ROOT
rev=${1:?C23 commit}
case "$2" in
  synthetic) ;;
  frozen) git cat-file -e "$rev:research/ms10q-r41-c23/FREEZE.md" ;;
  *) exit 2 ;;
esac
d=research/ms10q-r41-c23
r=research/ms10q-r41-c24
git archive "$rev" "$d" > "$BUILD_ROOT/src.tar"
tar -xf "$BUILD_ROOT/src.tar" -C "$BUILD_ROOT"
git show ffb58cd1d96bfe1913b74474b23544be05360848:research/ms10q-r4-c24/seam24.py > "$BUILD_ROOT/seam24.py"
export PYTHONHASHSEED=${3:-1}
python3.10 -B "$BUILD_ROOT/$d/stage.py"
export PYTHONPATH="$BUILD_ROOT/$d:$BUILD_ROOT/r41:$BUILD_ROOT/r41/tests:$BUILD_ROOT"
if test "$2" = frozen; then
    (cd "$BUILD_ROOT/$d"
     for f in *.py pins.json run.sh; do
         sha=$(shasum -a 256 "$f" | cut -d' ' -f1)
         grep -q "$sha" FREEZE.md
     done)
    python3.10 -B "$r/watch24.py"
else
    python3.10 -B "$r/synthetic.py"
    python3.10 -B "$r/joined.py"
fi
