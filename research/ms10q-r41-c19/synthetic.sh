#!/bin/sh
# Stage the frozen base with the five C23 pins. Only synthetic controls.
set -eu
: "${BUILD_ROOT:?external build directory required}"
root=$(mktemp -d "$BUILD_ROOT/caps.XXXXXX")
export BUILD_ROOT="$root"
rev=ec5ac98b4d31b9bdbfe4378d46efd68fd245f6f9
for name in stage.py synthetic.py pins.json; do
    git show "$rev:research/ms10q-r41-c23/$name" > "$root/$name"
done
python3 -B "$root/stage.py"
export PYTHONPATH="$root/r41:$root/r41/tests"
for seed in 1 2; do
    PYTHONHASHSEED=$seed python3 -B "$root/synthetic.py" > "$root/run-$seed"
done
cmp "$root/run-1" "$root/run-2"
python3 -B - "$root/run-1" <<'PY'
import json
import sys
with open(sys.argv[1]) as f:
    single, joined = map(json.loads,f)
assert single["sha256"] == "d0d543f2fec5c0c8fb8159d22fe45cb5d89d3babf70af2d9c6f3c87080c4edf5"
assert "sha256" in joined["joined"]
for row in (single,joined):
    stats = row["stats"]
    assert stats["stage"]=="exported"
    print({k:stats[k] for k in ("parts","samples","vertices","triangles","bytes")})
PY
