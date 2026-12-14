#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r41-c2
: "${BUILD_ROOT:?external build directory required}"
mkdir -p "$BUILD_ROOT"
BUILD_ROOT=$(mktemp -d "$BUILD_ROOT/replay.XXXXXXXX")
export BUILD_ROOT PYTHONDONTWRITEBYTECODE=1 GIT_NO_LAZY_FETCH=1
python3.10 -B - <<'PY'
from pathlib import Path
import os,subprocess,hashlib,sys
assert sys.version_info[:3]==(3,10,22)
rev="25818cdad49175161173401d4ef7d0563a60438e"
def get(name):
    return subprocess.check_output(["git","show",rev+":"+name])
root=Path(os.environ["BUILD_ROOT"])
folder="research/ms10q-r41-c23/"
manifest=get(folder+"FREEZE.md").decode()
for name in ("probe.py","stage.py","pins.json"):
    data=get(folder+name)
    assert "- "+folder+name+" "+hashlib.sha256(data).hexdigest() in manifest
    (root/name).write_bytes(data)
assert hashlib.sha256(Path("morphospace/r4/refine.py").read_bytes()).hexdigest() in manifest
PY
export PYTHONPATH="$BUILD_ROOT:$BUILD_ROOT/r41:$BUILD_ROOT/r41/tests"
python3.10 -B "$BUILD_ROOT/stage.py"
for seed in 1 2;do
    PYTHONHASHSEED=$seed python3.10 -B "$d/aggregate.py" > "$BUILD_ROOT/$seed.txt"
done
cmp "$BUILD_ROOT/1.txt" "$BUILD_ROOT/2.txt"
cat "$BUILD_ROOT/1.txt"
