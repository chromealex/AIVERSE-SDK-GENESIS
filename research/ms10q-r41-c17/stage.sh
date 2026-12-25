#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${BUILD_ROOT:?}" "${1:?full freeze commit}"
freeze=$(git rev-parse --verify "$1^{commit}")
test "$freeze" = "$1"
git show "$freeze:research/ms10q-r41-c23/FREEZE.md" >/dev/null
base=8558f9816f8e20aeef382d0cc75a3305467a0c5e
s="$BUILD_ROOT/r41"
loader="$BUILD_ROOT/r41-loader"
mkdir -p "$loader"
git archive "$freeze" research/ms10q-r41-c23 | tar -xf - -C "$loader"
python3 -B "$loader/research/ms10q-r41-c23/stage.py"
git archive "$base" |tar -xf - -C "$s"
git archive "$freeze" research/ms10q-r41-c23 |tar -xf - -C "$s"
python3 -B - "$s" "$freeze" <<'PY'
from pathlib import Path
import hashlib,json,sys
s=Path(sys.argv[1])
freeze=sys.argv[2]
control=json.loads(Path("research/ms10q-r4-c17/lock.json").read_text())["sources"]
pins=json.loads((s/"research/ms10q-r41-c23/pins.json").read_text())
assert len(pins)==5
for name,(rev,sha) in pins.items():
    control[Path(name).name]=sha
actual={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in (s/"morphospace/r4").glob("*.py")}
assert actual==control and len(actual)==11
(s/"lock.json").write_text(json.dumps(dict(sources=actual,freeze=freeze),sort_keys=True,indent=2)+"\n")
PY
export PYTHONPATH="$s:$s/tests"
for seed in 1 2;do
    PYTHONHASHSEED=$seed python3 -B "$s/research/ms10q-r41-c23/synthetic.py" >"$s/synthetic-$seed.jsonl"
done
cmp "$s/synthetic-1.jsonl" "$s/synthetic-2.jsonl"
