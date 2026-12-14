#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${BUILD_ROOT:?}" "${MORPH_NATIVE:?}"
export PYTHONDONTWRITEBYTECODE=1
work=$(mktemp -d "$BUILD_ROOT/c13.XXXXXXXX")
pin=25818cdad49175161173401d4ef7d0563a60438e
python3 -B check.py preflight e27263ed96281e7a17c1a10b70c6821d5be244c9 >"$work/early"
cmp early.json "$work/early"
python3 -B check.py preflight "$pin" >"$work/frozen"
cmp frozen.json "$work/frozen"
python3 -B check.py synthetic 34d7d4ffd438eae62f904fa209878eb396064c9b >"$work/synthetic"
cmp synthetic.txt "$work/synthetic"
for mode in 0 1; do
    for seed in 1 2; do
        PYTHONHASHSEED=$seed python3 -B replay.py "$pin" "$mode" >"$work/log-$mode-$seed"
    done
done
python3 -B summary.py "$work"/log-* >"$work/result"
cmp result.json "$work/result"
echo 'Verified four identical logs. No export accepted.'
