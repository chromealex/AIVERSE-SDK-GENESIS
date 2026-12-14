#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${BUILD_ROOT:?}" "${1:?full freeze commit}"
freeze=$(git rev-parse --verify "$1^{commit}")
test "$freeze" = "$1"
git show "$freeze:research/ms10q-r42-c23/FREEZE.md" >/dev/null
s="$BUILD_ROOT/r42"
loader="$BUILD_ROOT/r42-loader"
mkdir -p "$loader" "$s/assembly"
git archive "$freeze" research/ms10q-r42-c23 research/ms10q-r41-c23 | tar -xf - -C "$loader"
BUILD_ROOT="$s/assembly" python3 -B "$loader/research/ms10q-r42-c23/assemble.py"
cp -R "$s/assembly/r42/." "$s/"
git archive "$freeze" research/ms10q-r42-c23 |tar -xf - -C "$s"
git show 34d7d4ff:morphospace/r4/contacts.py >"$s/schedule41.py"
python3 -B - "$s" "$freeze" <<'PY'
from pathlib import Path
import hashlib,json,sys
s=Path(sys.argv[1])
control=json.loads(Path("research/ms10q-r41-c17/lock.json").read_text())["sources"]
pins=json.loads((s/"research/ms10q-r42-c23/pins.json").read_text())
assert len(pins)==3
for name,(rev,sha) in pins.items():
    control[Path(name).name]=sha
actual={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in (s/"morphospace/r4").glob("*.py")}
assert actual==control and len(actual)==11
(s/"lock.json").write_text(json.dumps(dict(sources=actual,freeze=sys.argv[2]),sort_keys=True,indent=2)+"\n")
PY
