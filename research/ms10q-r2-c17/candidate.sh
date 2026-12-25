#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r2-c17
e=research/ms10q-relative-c17
root="$BUILD_ROOT/$(sh "$e/stage.sh")"
python3 -B - "$d" "$root" <<'PY'
import sys,json
from pathlib import Path
sys.path.insert(0,sys.argv[1])
import stage
pins=json.loads((Path(sys.argv[1])/"pins.json").read_text())
for path,pin in pins.items():
    (Path(sys.argv[2])/path).write_bytes(stage.composed(path,pins))
PY
cp "$e/audit2.py" "$e/mid2.py" "$e/repeat.py" "$root/"
printf '%s\n' "${root##*/}"
