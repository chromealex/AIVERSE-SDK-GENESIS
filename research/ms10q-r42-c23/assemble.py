"""Rebuild R4.1 from its frozen manifest, isolate three R4.2 files."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
OLD = HERE.with_name("ms10q-r41-c23")
BASE = "25818cdad49175161173401d4ef7d0563a60438e"
ROOT = Path(os.environ["BUILD_ROOT"]).resolve()
PATCHES = {6:"field",12:"contacts",7:"union"}


def git(*args):
    return subprocess.check_output(["git",*args])


def sha(data):
    return hashlib.sha256(data).hexdigest()


def collect():
    pins = {}
    for number, name in PATCHES.items():
        path = f"morphospace/r4/{name}.py"
        ref = f"codex/genesis-ms10q-r42-c{number}"
        rev = git("log","-1","--format=%H",ref,"--",path).decode().strip()
        assert rev, path
        pins[path] = [rev,sha(git("show",rev+":"+path))]
    return pins


def verify_control():
    manifest = git("show",BASE+":research/ms10q-r41-c23/FREEZE.md").decode()
    for name in ("stage.py","probe.py","pins.json","synthetic.py","run.sh"):
        assert sha((OLD/name).read_bytes()) in manifest
    for path, (rev, digest) in json.loads((OLD/"pins.json").read_text()).items():
        assert f"- {path} {rev} {digest}" in manifest


def stage():
    assert not ROOT.is_relative_to(Path.cwd()) and __debug__
    verify_control()
    subprocess.run([sys.executable,"-B",OLD/"stage.py"],check=True)
    src, dst = ROOT/"r41", ROOT/"r42"
    assert not dst.is_symlink()
    assert not list(dst.rglob("*.pyc"))
    paths = {p.relative_to(src) for p in src.rglob("*") if p.is_file()}
    assert {p.relative_to(dst) for p in dst.rglob("*") if p.is_file()} <= paths
    pins = json.loads((HERE/"pins.json").read_text())
    assert set(pins)=={f"morphospace/r4/{n}.py" for n in PATCHES.values()}
    for path in sorted(paths):
        assert (dst/path).resolve().is_relative_to(dst)
        (dst/path).parent.mkdir(exist_ok=True,parents=True)
        if str(path) in pins:
            rev,digest = pins[str(path)]
            data = git("show",rev+":"+str(path))
            assert sha(data)==digest
            (dst/path).write_bytes(data)
        else:
            shutil.copyfile(src/path,dst/path)
    print("R4.2 replacement count",len(pins))


if __name__=="__main__":
    if sys.argv[1:]==["--collect"]:
        print(json.dumps(collect(),sort_keys=True,indent=2))
    else:
        stage()
