#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${BUILD_ROOT:?}" "${MORPH_NATIVE:?}"
export PYTHONDONTWRITEBYTECODE=1
tmp=$(mktemp "$BUILD_ROOT/c13.XXXXXXXX")
check() {
    want=$1
    shift
    "$@" > "$tmp"
    cmp "$want" "$tmp"
}
python3 -B controls.py
check archive.json python3 -B audit.py archive
check reference.json arch -x86_64 python3.12 -B inputs.py reference
check midpoint.json python3.11 -B inputs.py midpoint
check synthetic.json python3.11 -B paired.py
check pending.json python3.11 -B candidate.py b8dfa9c59e340b9f83cf07418d48de37f3808f03 midpoint
echo 'R2 archive, native plans, synthetic R4, freeze barrier checked.'
