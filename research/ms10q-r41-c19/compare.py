"""Read the C23 freeze from its pinned Git object and aggregate the same six jobs."""
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

FREEZE="25818cdad49175161173401d4ef7d0563a60438e"
SOURCE="research/ms10q-r41-c23/"


def read(name):
    return subprocess.check_output(["git","show",FREEZE+":"+SOURCE+name])


def replay(root):
    sys.path[:0]=[str(root),str(root/"r41"),str(root/"r41/tests")]
    import probe
    assert Path(probe.r4.__file__).resolve()==root/"r41/morphospace/r4/__init__.py"
    assert os.environ["PYTHONHASHSEED"] in ("1","2")
    jobs=list(probe.cases())
    assert len(jobs)==6
    contacts,stages,reasons=Counter(),Counter(),Counter()
    for job in jobs:
        row=probe.measure(*job)
        contacts.update(row["contacts"])
        stages.update(row["entered"])
        reasons[row.get("refusal","exported")]+=1
        print(json.dumps(row,sort_keys=True),flush=True)
    assert sum(contacts.values())==109 and contacts["overlap_overlap"]==92
    print(dict(contacts),dict(stages),dict(reasons),file=sys.stderr)


def run():
    assert __debug__
    with tempfile.TemporaryDirectory(dir=os.environ["BUILD_ROOT"]) as temp:
        root=Path(temp).resolve()
        assert not root.is_relative_to(Path.cwd())
        manifest=read("FREEZE.md").decode().splitlines()
        for name in ("probe.py","stage.py","pins.json","synthetic.py","run.sh"):
            data=read(name)
            assert "- "+SOURCE+name+" "+hashlib.sha256(data).hexdigest() in manifest
            (root/name).write_bytes(data)
        for path,(rev,sha) in json.loads((root/"pins.json").read_text()).items():
            assert f"- {path} {rev} {sha}" in manifest
        assert hashlib.sha256(Path("morphospace/r4/extract.py").read_bytes()).hexdigest() in read("FREEZE.md").decode()
        env=dict(os.environ,BUILD_ROOT=str(root))
        subprocess.run([sys.executable,"-B",str(root/"stage.py")],env=env,check=True)
        results=[]
        for seed in ("1","2"):
            data=subprocess.check_output([sys.executable,"-B",__file__,"measure"],
                                         env=dict(env,PYTHONHASHSEED=seed))
            results.append(data)
        assert results[0]==results[1]
        print("replay",hashlib.sha256(results[0]).hexdigest())


if __name__=="__main__":
    if sys.argv[1:]==["measure"]:
        replay(Path(os.environ["BUILD_ROOT"]))
    else:
        run()
