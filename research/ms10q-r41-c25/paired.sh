set -eu
d=research/ms10q-r41-c25
root="${BUILD_ROOT:?}/paired"
rev=${1:?frozen C23 revision required}
folder=research/ms10q-r41-c23
mkdir -p "$root"
git show "$rev:$folder/FREEZE.md" > "$root/FREEZE.md"
test -s "$root/FREEZE.md"
git show "$rev:$folder/pins.json" > "$root/pins.json"
cp -R "$BUILD_ROOT/control/." "$root/"
cp "$root/morphospace/r4/contacts.py" "$root/control_contacts.py"
cp "$d/replay.py" "$d/proof.py" "$root/"
mkdir -p "$root/research/ms10q-r2-c17"
cp research/ms10q-r2-c17/audit.jsonl.gz research/ms10q-r2-c17/mid.jsonl "$root/research/ms10q-r2-c17/"
python3.11 -B - "$root" <<'PY'
import sys,json,hashlib,subprocess
from pathlib import Path
root=Path(sys.argv[1])
raw=(root/"pins.json").read_bytes()
assert hashlib.sha256(raw).hexdigest() in (root/"FREEZE.md").read_text()
pins=json.loads(raw)
for file in ("contacts","union"):
    rel="morphospace/r4/"+file+".py"
    rev,sha=pins[rel]
    data=subprocess.check_output(["git","show",rev+":"+rel])
    assert hashlib.sha256(data).hexdigest()==sha
    (root/rel).write_bytes(data)
PY
cd "$root"
for run in 1 2;do
    PYTHONPATH=. PYTHONHASHSEED=$run python3.11 -B replay.py > "run$run.json"
done
cmp run1.json run2.json
cat run1.json
