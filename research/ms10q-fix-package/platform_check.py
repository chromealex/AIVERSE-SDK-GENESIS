"""Private cross-host diagnostic. No meshes, plans or mappings retained in the report."""
import json
from pathlib import Path
import platform
import subprocess
import sys
from collections import Counter
import morphospace as m
from morphospace.q1 import digest
from pins import require

def capture(log):
    rows=list(map(json.loads,log.read_text().splitlines()))
    require(len(rows)==28,"incomplete matrix")
    files=sorted((Path(m.__file__).parent/"references").glob("*.json"))
    samples=[]
    for row in rows:
        if "sha256" not in row:
            continue
        vector=m.read(files[row["case"]])
        seed=row["seed"]
        snaps=[m.snapshot(vector,seed,i) for i in (0,1)]
        require(snaps[0]==snaps[1],"native mismatch")
        body=m.plan(snaps[0]["vector"],seed)
        raw,a=m.generate_q1(vector,seed,0)
        require((raw,a)==m.generate_q1(vector,seed,1),"mode drift")
        samples.append(dict(snapshot=digest(snaps[0]),plan=body,glb=a["sha256"],
                            status=row["status"],seed=seed,expected=row["sha256"]))
    return dict(cpu=platform.machine(),version=platform.python_version(),samples=samples)


def compare(log):
    native=log.parent
    cache=(native/"CMakeCache.txt").read_text().splitlines()
    python=next(x.split("=",1)[1] for x in cache if x.startswith("_Python3_EXECUTABLE:"))
    cmd=[python,"-B",__file__,str(log),"worker"]
    one,two=[json.loads(subprocess.check_output(prefix+cmd)) for prefix in ([],["cmake","-E","env"])]
    require(one["version"]==two["version"],"runtime")
    results=[]
    for x,y in zip(one["samples"],two["samples"],strict=True):
        require(x["snapshot"]==y["snapshot"] and y["glb"]==y["expected"],"unmatched snapshot or package")
        fields=Counter()
        delta=[]
        for a,b in zip(x["plan"]["parts"],y["plan"]["parts"],strict=True):
            fields.update(k for k in a if a[k]!=b[k])
            for u,v in zip(a["radii"],b["radii"],strict=True):
                delta.extend(abs(l-r) for l,r in zip(u,v,strict=True) if l!=r)
        results.append(dict(seed=x["seed"],status=x["status"],sameGLB=x["glb"]==y["glb"],
                        differentFields=fields,radiiChanged=len(delta),maxDeltaM=max(delta,default=0)))
    return dict(direct=one["cpu"],cmake=two["cpu"],python=one["version"],samples=results)


if __name__=="__main__":
    log=Path(sys.argv[1])
    print(json.dumps((capture if len(sys.argv)>2 and sys.argv[2]=="worker" else compare)(log),sort_keys=True))
