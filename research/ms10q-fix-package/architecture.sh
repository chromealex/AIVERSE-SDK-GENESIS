#!/bin/sh
# Q1: run both local gates first, never conflate failures with full replay.
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-fix-package
n="${BUILD_ROOT:?dedicated external directory}/native"
export PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="$PWD:$PWD/tests:$PWD/research/ms10q-package"
python3 -B "$d/pins.py"
for source in morphospace/*.py morphospace/*.json morphospace/references/*.json tests/morphospace_*.py;do
    cmp "$source" "$n/authoring/$source"
done
cmp "$n/q1-references-0.jsonl" "$n/q1-references-1.jsonl"
py=$(awk -F= '/^_Python3_EXECUTABLE:/{print $2}' "$n/CMakeCache.txt")
test -x "$py"
cmake -E env "PYTHONPATH=$PYTHONPATH" "$py" -B "$d/angles.py" "$n/q1-references-0.jsonl" >"$BUILD_ROOT/angles.jsonl"
python3 -B "$d/platform_check.py" "$n/q1-references-0.jsonl" >"$BUILD_ROOT/platform.json"
python3 -B - "$BUILD_ROOT/platform.json" <<'PY'
import sys,json
doc=json.load(open(sys.argv[1]))
if doc["cmake"]==doc["direct"] or not doc["samples"]:
    print("architecture comparison unavailable")
    sys.exit(2)
diff=sum(not r["sameGLB"] for r in doc["samples"])
print("cross-architecture unequal GLBs",diff,"of",len(doc["samples"]))
sys.exit(int(bool(diff)))
PY
