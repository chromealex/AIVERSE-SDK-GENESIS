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
git show 9db4e525dffc63798603913431cb5c02e8ca0049:morphospace/r4/tree.py >"$dir/morphospace/r4/tree.py"
git show 560a38d228cf65481e418e44923d958e4eee1633:morphospace/r4/refine.py >"$dir/morphospace/r4/refine.py"
git show 567cacb729b65597f0bc9b15d53033798e9e23e9:morphospace/r4/field.py >"$dir/morphospace/r4/field.py"
git show e07733912c66c909793f4c527ddfd26bccb855a4:morphospace/r4/union.py >"$dir/morphospace/r4/union.py"
git show bc2b27727fcabc67a96a81ec3571750bcfcf3f60:morphospace/r4/extract.py >"$dir/morphospace/r4/extract.py"
export PYTHONPATH="$dir:tests"
unset PYTHONOPTIMIZE
case "${1:-}" in
    field) exec python3 -B research/ms10q-r4-c5/check.py field ;;
    c8)
        pin=697b9292ced74b650d5d0e9436f464ba923eb45f
        for f in check.py assembly.py assembly.txt; do
            git show "$pin:research/ms10q-r4-c8/$f" >"$dir/$f"
        done
        python3 -B "$dir/assembly.py" >"$dir/actual"
        cmp -s "$dir/assembly.txt" "$dir/actual"
        awk '{print $2,$3}' "$dir/actual"
        exit ;;
    "") ;;
    *) exit 2 ;;
esac
for h in 7 31;do
    PYTHONHASHSEED=$h python3 -B research/ms10q-r4-c5/check.py "$dir/$h"
done
cmp -s "$dir/7" "$dir/31"
echo "Two processes identical"
