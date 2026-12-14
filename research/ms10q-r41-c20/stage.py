"""Stage only the modules under test. Never resolve floating branch tips."""
from pathlib import Path
from hashlib import sha256
from subprocess import check_output
import re
import sys

dst = Path(sys.argv[1])
patches = dict(s.split("=") for s in sys.argv[2:])
assert set(patches) <= {"tree","refine","extract"}
assert all(re.fullmatch("[0-9a-f]{40}",v) for v in patches.values())
modules = {"tree","refine","extract","field","union","__init__"}
freeze = check_output(["git","show","804d1c000cb5558a358d952dff3ab2ce5443309e:research/ms10q-r4-c23/FREEZE.md"])
for line in freeze.decode().splitlines():
    if not line.startswith("- morphospace/r4/"):
        continue
    _,path,rev,digest = line.split()
    name = Path(path).stem
    if name not in modules:
        continue
    modules.remove(name)
    if rev == "C23":
        rev = "de882ba9f2a9c6991e022481ab760a46121b5694"
    raw = check_output(["git","show",rev+":"+path])
    if sha256(raw).hexdigest() != digest:
        raise ValueError("pin mismatch")
    if name in patches:
        raw = check_output(["git","show",patches[name]+":"+path])
    (dst/path).write_bytes(raw)
assert not modules
