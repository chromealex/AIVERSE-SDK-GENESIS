"""Stage only the files needed for synthetic probes."""
import hashlib
import json
import subprocess
from pathlib import Path
import sys

root = Path(sys.argv[1])
pins = json.loads(Path("research/ms10q-r4-c23/pins.json").read_bytes())
for name,peer in zip(("tree","field","union","refine","attribution","extract"),["","","","",*sys.argv[2:]],strict=True):
    path = "morphospace/r4/"+name+".py"
    rev,sha = pins[path]
    data = subprocess.check_output(["git","show",rev+":"+path])
    assert hashlib.sha256(data).hexdigest()==sha
    if peer:
        assert len(peer)==40
        data = subprocess.check_output(["git","show",peer+":"+path])
    (root/path).write_bytes(data)
