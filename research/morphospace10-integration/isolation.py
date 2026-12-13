"""Inspect only the standalone release branch and the compiled package."""
from pathlib import Path
import os,subprocess,re


def git(*args):
    return subprocess.check_output(["git",*args],stderr=subprocess.DEVNULL,text=True).strip()


def require(value):
    if not value:
        raise ValueError("isolation")


base="a4f34f211ae0093d9d219ece78b78542450c5618"
require(git("rev-parse","HEAD").startswith(base) or git("merge-base",base,"HEAD")==base)
require(not git("rev-list","--merges",base+"..HEAD"))
paths=git("diff","--name-only",base).splitlines()
for name in ("ROADMAP.md","docs/handoff.md"):
    require(git("hash-object",name)==git("rev-parse","b9fb75c2:"+name))
allowed={"ROADMAP.md","docs/handoff.md","src/Plugin.cpp","src/Morphospace.h","docs/morphospace-contract.md",
         "docs/delivery.json","CMakeLists.txt","tests/morphospace_geometry.py",
         "tests/morphospace_replay.py"}
for name in paths:
    require(name in allowed or (name.startswith("README") and name.endswith(".md"))
            or name.startswith(("morphospace/","research/morphospace10-integration/")))
    require(not re.search(r"core2[01]",name,re.I))
    if name.endswith("isolation.py"):
        continue
    if not name.endswith((".glb",".gz")):
        require(not re.search(rb"core2[01]",Path(name).read_bytes(),re.I))
require(len([s for s in paths if s.startswith("README")])==9)
b=Path(os.environ["BUILD_ROOT"])/"native"
for platform in "linux windows android ios web macos".split():
    p=b/"package"/platform/"plugins/genesis/src"
    for src in ("Plugin.cpp","Morphospace.h"):
        require((p/src).read_bytes()==(Path("src")/src).read_bytes())
    require(not any(q.name.startswith("Core") for q in p.glob("*")))
for p in Path("morphospace").rglob("*"):
    if p.suffix in (".json",".py"):
        require((b/"authoring"/p).read_bytes()==p.read_bytes())
require(not list((b/"authoring").rglob("*.glb")))
print("delivery ancestry, file boundary, 9 locales, 6 target selections and mesh-free authoring package OK")
