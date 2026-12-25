"""One universal interpreter. Check all R2 exports, preserving refusals."""
import json,platform,sys,subprocess
from pathlib import Path
import morphospace as m
from morphospace.q1 import digest,require

def capture(log):
    refs=sorted((Path(m.__file__).parent/"references").glob("*.json"))
    rows=list(map(json.loads,log.read_text().splitlines()))
    require(len(rows)==28,"reference coverage")
    for r in rows:
        if "sha256" not in r:
            continue
        v=m.read(refs[r["case"]])
        seed=r["seed"]
        a,b=[m.snapshot(v,seed,i) for i in (0,1)]
        require(a==b,"snapshot drift")
        plan=m.plan(a["vector"],seed)
        result=dict(arch=platform.machine(),seed=seed,case=r["case"],snapshot=digest(a),
                    plan=digest(plan),status=r["status"],archive=r["sha256"])
        try:
            raw,map_=m.q1.export_active(a["vector"],seed,plan)
            result["glb"]=map_["sha256"]
        except ValueError as exc:
            result["reason"]=str(exc)
        print(json.dumps(result),flush=True)

if __name__=="__main__":
    if len(sys.argv)>2:
        capture(Path(sys.argv[1]))
    else:
        def run(cpu):
            raw=subprocess.check_output(["arch","-"+cpu,sys.executable,"-B",__file__,sys.argv[1],"worker"])
            return list(map(json.loads,raw.splitlines()))
        a,b=map(run,("arm64","x86_64"))
        for x,y in zip(a,b,strict=True):
            require(x["arch"]!=y["arch"] and all(x[k]==y[k] for k in ("seed","case","snapshot","archive")),"pair")
        print(json.dumps(dict(samples=[dict(left=x,right=y,sameGLB="glb" in x and x["glb"]==y.get("glb"))
                                       for x,y in zip(a,b)],python=platform.python_version())))
