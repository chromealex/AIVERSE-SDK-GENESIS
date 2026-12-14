#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${BUILD_ROOT:?Set an external build root}"
mkdir -p "$BUILD_ROOT"
dir=$(mktemp -d "$BUILD_ROOT/pbr.XXXXXXXX")
git archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e morphospace | tar -xf - -C "$dir"
mkdir -p "$dir/morphospace/r4"
cp morphospace/r4/materials.py "$dir/morphospace/r4/"
git show 029f91d2acc03f94ab2bb0b4d72d0ecf9c28eb19:morphospace/r4/uv.py >"$dir/morphospace/r4/uv.py"
git show 1a30c1c5e6715ed628a2d2ef6daa843130738243:morphospace/r4/attribution.py >"$dir/morphospace/r4/attribution.py"
git show 2e5353238c66167beda14b4dd94b01648e49f2dd:morphospace/r4/rig.py >"$dir/morphospace/r4/rig.py"
git show b8dfa9c59e340b9f83cf07418d48de37f3808f03:morphospace/r4/__init__.py >"$dir/morphospace/r4/__init__.py"
export PYTHONPATH="$dir:tests"
unset PYTHONOPTIMIZE
for h in 7 31;do
    PYTHONHASHSEED=$h python3 -B research/ms10q-r4-c5/check.py "$dir/$h"
done
cmp -s "$dir/7" "$dir/31"
echo "Two processes identical"
