#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
driver="$PWD/research/ms10q-r4-c17/matrix.py"
s="$BUILD_ROOT/r4"
export R4_LOCK="$s/lock.json"
export MORPH_NATIVE="$s/native"
p="$MORPH_NATIVE/authoring"
export PYTHONPATH="$p:$p/tests:$p/research/ms10q-package:$s/research/ms10q-events-package:$s"
cd "$s"
test -x "$MORPH_NATIVE/morphospace_1"
test -s controls.json
test -f "$p/morphospace/r4/__init__.py"
python3 -B "$driver" "$1" "$2"
