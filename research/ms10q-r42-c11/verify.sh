#!/bin/sh
set -eu
D=research/ms10q-r42-c11
python3 -B "$D/test_budget.py"
mkdir -p "${BUILD_ROOT:?}"
work=$(mktemp -d "$BUILD_ROOT/account.XXXXXXXX")
export BUILD_ROOT="$work"
python3 -B research/ms10q-r41-c23/stage.py
dst="$work/r41/morphospace/r4"
git show 7abcc3ba93534bb20768c7809ca859dbc6ba7fed:morphospace/r4/field.py > "$dst/field.py"
git show 5c26b99337bec28ab9bbeb1a44c3f8051b2883e5:morphospace/r4/contacts.py > "$dst/contacts.py"
PYTHONPATH="$work/r41:$work/r41/tests" python3 -B "$D/synthetic.py"
