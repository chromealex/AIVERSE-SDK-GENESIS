set -eu
d=research/ms10q-r42-c25
root="${BUILD_ROOT:?}/r41"
mkdir -p "$root"
git archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e morphospace | tar -xf - -C "$root"
python3 -B - "$root" <<'PY'
import hashlib,json,subprocess,sys
from pathlib import Path
pins=json.loads(Path("research/ms10q-r4-c23/pins.json").read_text())
pins.update(json.loads(Path("research/ms10q-r41-c23/pins.json").read_text()))
for name in ("contacts","field","union"):
    rel="morphospace/r4/"+name+".py"
    rev,sha=pins[rel]
    data=subprocess.check_output(["git","show",rev+":"+rel])
    assert hashlib.sha256(data).hexdigest()==sha
    dest=Path(sys.argv[1])/rel
    dest.parent.mkdir(exist_ok=True)
    dest.write_bytes(data)
PY
cp "$d"/*.py "$root/"
cd "$root"
PYTHONPATH=. python3 -B controls.py
