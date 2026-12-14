set -eu
d=research/ms10q-r42-c25
bash "$d/stage.sh"
bash "$d/synthetic.sh"
root="$BUILD_ROOT/r42"
mkdir -p "$root"
cp -R "$BUILD_ROOT/synthetic/." "$root/"
git show a671a602201e57dca8bfc03adfbf071d0acd683f:research/ms10q-r42-c23/FREEZE.md > "$root/FREEZE.md"
python3 -B - "$root" <<'PY'
from pathlib import Path
import sys,hashlib
root=Path(sys.argv[1])
files=set()
for line in (root/"FREEZE.md").read_text().splitlines():
    if line.startswith("- morphospace/r4/"):
        _,f,rev,sha=line.split()
        assert hashlib.sha256((root/f).read_bytes()).hexdigest()==sha
        files.add(Path(f).stem)
assert files=={"union","contacts","field"}
PY
for seed in 1 2; do
    export PYTHONHASHSEED=$seed
    before="$BUILD_ROOT/r41"
    PYTHONPATH="$before" python3 -B "$before/replay.py" control > "$BUILD_ROOT/old$seed.json"
    PYTHONPATH="$root" python3 -B "$root/replay.py" "$BUILD_ROOT/old$seed.json" > "$BUILD_ROOT/new$seed.json"
done
cmp "$BUILD_ROOT/old1.json" "$BUILD_ROOT/old2.json"
cmp "$BUILD_ROOT/new1.json" "$BUILD_ROOT/new2.json"
cat "$BUILD_ROOT/new1.json"
