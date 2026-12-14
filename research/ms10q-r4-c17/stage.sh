#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${BUILD_ROOT:?}"
freeze=35cca8e9a265993a49dbd00c06dfd8561cc1a9f1
base=8558f9816f8e20aeef382d0cc75a3305467a0c5e
s="$BUILD_ROOT/r4"
mkdir -p "$s"
git archive "$base" | tar -xf - -C "$s"
git archive "$freeze" research/ms10q-r4-c23 morphospace/r4 | tar -xf - -C "$s"
export GIT_DIR=$(git rev-parse --absolute-git-dir) GIT_WORK_TREE="$PWD"
loader="$BUILD_ROOT/r4-loader"
mkdir -p "$loader"
git archive "$freeze" research/ms10q-r4-c23 morphospace/r4 | tar -xf - -C "$loader"
(cd "$loader" && python3 -B research/ms10q-r4-c23/stage.py)
cd "$s"
python3 -B - "$freeze" <<'PY'
from pathlib import Path
import hashlib,json,sys
lock={}
for line in Path("research/ms10q-r4-c23/FREEZE.md").read_text().splitlines():
    if not line.startswith("- "): continue
    _,name,rev,sig=line.split()
    f=Path(name)
    if rev!="C23" and not name.startswith("morphospace/"):
        f=Path(f.name)
    if hashlib.sha256(f.read_bytes()).hexdigest()!=sig:
        raise ValueError("C23 freeze mismatch")
    if name.startswith("morphospace/r4/"):
        lock[f.name]=sig
assert len(lock)==11
Path("lock.json").write_text(json.dumps(dict(sources=lock,freeze=sys.argv[1]),sort_keys=True,indent=2)+"\n")
PY
export PYTHONPATH="$s:$s/tests:$s/research/ms10q-package"
python3 -B research/ms10q-r4-c23/controls.py >controls.json
