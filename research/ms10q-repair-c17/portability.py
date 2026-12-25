"""Check both architectures without installing any change to the path."""
import os
from pathlib import Path
import subprocess
import sys
import json
from stage import git, resolve, stage, require


def capture():
    import morphospace as m
    refs=sorted((Path(m.__file__).parent/"references").glob("*.json"))
    rows=[]
    for seed in (42,43):
        for f in refs:
            a,b=[m.snapshot(m.read(f),seed,i) for i in (0,1)]
            require(a==b,"snapshot drift")
            rows.append(m.q1.digest(m.plan(a["vector"],seed)))
    require(len(rows)==28,"coverage")
    print(json.dumps(rows))


if __name__=="__main__":
    if sys.argv[1]=="worker":
        capture()
    else:
        sha=resolve(sys.argv[1])
        root=stage([])
        def run():
            return [json.loads(subprocess.check_output(["arch","-"+cpu,sys.executable,"-B",
                    __file__,"worker"],env=dict(os.environ,PYTHONPATH=str(root))))
                    for cpu in ("arm64","x86_64")]
        before=run()
        for f in ("deterministic_math.py","plan.patch"):
            raw=git("show",sha+":research/ms10q-repair-c21/"+f)
            if f.endswith(".py"):
                (root/"morphospace"/f).write_bytes(raw)
            else:
                subprocess.run(["patch","-s","-p1"],cwd=root,input=raw,check=True)
        after=run()
        def delta(pair):
            return sum(a!=b for a,b in zip(*pair,strict=True))
        drift=list(map(delta,zip(before,after)))
        print(json.dumps(dict(owner=sha,changed=drift,unequalBefore=delta(before),
                              unequalAfter=delta(after))))
        sys.exit(int(any(drift)))
