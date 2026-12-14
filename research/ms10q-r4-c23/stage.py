"""Reproduce the exact owner overlay off-tree without modifying checkouts."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

here = Path(__file__).parent
base = "8558f9816f8e20aeef382d0cc75a3305467a0c5e"
owners = {1:"tree",2:"refine",5:"materials",6:"field",7:"union",8:"uv",
          12:"contacts",18:"attribution",19:"extract",22:"rig"}


def git(*args):
    return subprocess.check_output(["git", *args])


def collect():
    pins = {}
    for number, name in owners.items():
        path = f"morphospace/r4/{name}.py"
        rev = git("log", "-1", "--format=%H", f"codex/genesis-ms10q-r4-c{number}",
                  "--", path).decode().strip()
        pins[path] = rev
    pins["research/ms10q-r3-c4/morphospace_sections_s11.py"] = (
        "c447e308e51bc03855e5ff85c622729d30e8c68c")
    pins["research/ms10q-sections-c17/morphospace_boundary.py"] = base
    return {path: [rev, hashlib.sha256(git("show", rev+":"+path)).hexdigest()]
            for path, rev in pins.items()}


if __name__ == "__main__":
    if sys.argv[1:] == ["--pins"]:
        print(json.dumps(collect(), indent=2, sort_keys=True))
        sys.exit()
    root = Path(os.environ["BUILD_ROOT"]).resolve() / "r4"
    assert not root.is_relative_to(Path.cwd())
    root.mkdir(exist_ok=True)
    subprocess.run(["tar", "-xf", "-", "-C", root], check=True,
                   input=git("archive", base, "morphospace", "tests", "research/ms10q-package"))
    target = root/"morphospace/r4"
    target.mkdir(exist_ok=True)
    (target/"__init__.py").write_bytes(Path("morphospace/r4/__init__.py").read_bytes())
    for path, (rev, sha) in json.loads((here/"pins.json").read_text()).items():
        content = git("show", rev+":"+path)
        assert hashlib.sha256(content).hexdigest() == sha
        dest = root/path if path.startswith("morphospace/") else root/Path(path).name
        dest.write_bytes(content)
    assert {p.stem for p in target.glob("*.py")} == set(owners.values()) | {"__init__"}
