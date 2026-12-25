#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d="$PWD/research/ms10q-r42-c17"
s="$BUILD_ROOT/r42"
export R4_LOCK="$s/lock.json" MORPH_NATIVE="$s/native"
p="$MORPH_NATIVE/authoring"
test -s "$s/research/ms10q-r42-c23/FREEZE.md"
test -x "$MORPH_NATIVE/morphospace_1"
export PYTHONPATH="$PWD/research/ms10q-r4-c17:$PWD/research/ms10q-r41-c17:$p:$p/tests:$p/research/ms10q-package:$s/research/ms10q-events-package:$s"
git show 2fd36ebd271af55367b927db0d2042a9772b99e2:research/ms10q-r42-c25/proof.py >"$s/independent25.py"
cd "$s"
python3 -B "$d/controls.py"
python3 -B "$d/synthetic.py"
for seed in 1 2;do
    PYTHONHASHSEED=$seed python3 -B "$d/probe.py" 0 >"six-0-$seed.json" &
    pid=$!
    rc=0
    PYTHONHASHSEED=$seed python3 -B "$d/probe.py" 1 >"six-1-$seed.json" || rc=$?
    wait "$pid" || rc=$?
    test "$rc" -eq 0
    cmp "six-0-$seed.json" "six-1-$seed.json"
done
cmp six-0-1.json six-0-2.json
