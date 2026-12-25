#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d="$PWD/research/ms10q-r41-c17"
driver="$PWD/research/ms10q-r4-c17"
case "$1" in
r4) s="$BUILD_ROOT/r4";;
r41) s="$BUILD_ROOT/r41";test -s "$s/research/ms10q-r41-c23/FREEZE.md";;
*) exit 2;;
esac
export R4_LOCK="$s/lock.json" MORPH_NATIVE="$s/native"
p="$MORPH_NATIVE/authoring"
export PYTHONPATH="$driver:$p:$p/tests:$p/research/ms10q-package:$s/research/ms10q-events-package:$BUILD_ROOT/r4/research/ms10q-r4-c23:$s"
cd "$s"
for mode in 0 1;do
    for repeat in 1 2;do
        PYTHONHASHSEED=$repeat python3 -B "$d/six.py" "$mode" >"six-$mode-$repeat.json"
        cmp six-0-1.json "six-$mode-$repeat.json"
    done
done
