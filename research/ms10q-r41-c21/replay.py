"""Stage-one R4.1 independent contact and boundary replay."""
import hashlib
import itertools
import json
import math
import os
from pathlib import Path
import platform
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
STAGE = "e27263ed96281e7a17c1a10b70c6821d5be244c9"
PINS = "ec5ac98b4d31b9bdbfe4378d46efd68fd245f6f9"
AREA = "research/ms10q-r41-c23/"


def need(test, reason):
    if not test:
        raise RuntimeError(reason)


def encode(x):
    return json.dumps(x, separators=(",", ":"), allow_nan=False).encode()


def git(rev, path):
    return subprocess.check_output(["git","show",rev+":"+path],cwd=ROOT)


def stage(root):
    os.environ["BUILD_ROOT"] = str(root)
    (root/"stage.py").write_bytes(git(STAGE, AREA+"stage.py"))
    sys.path.insert(0,str(root))
    import stage as source
    source.stage(json.loads(git(PINS,AREA+"pins.json")))
    return source.ROOT


def verify(records, owners, result, distance):
    kind = result["kind"]
    if kind != "overlap":
        need(kind in ("gap","unknown") and all(result[k] is None
             for k in ("point","indices","values")), "invalid negative")
        return
    point = result["point"]
    need(len(point)==3 and all(map(math.isfinite,point)), "point")
    for owner,i,value in zip(owners,result["indices"],result["values"],strict=True):
        need(type(i) is int and 0 <= i < len(records), "index")
        p = records[i]
        need(p["owner"] == owner and all(a<x<b for a,x,b in
             zip(p["lo"],point,p["hi"],strict=True)), "support")
        need(math.isfinite(value) and value == distance(p,point) < 0, "witness")


def contacts_test():
    from morphospace.r4 import contacts
    import control_contacts

    def ball(owner, x, r=.1, bound=1.):
        return dict(owner=owner, lo=(x-bound,-bound,-bound), hi=(x+bound,bound,bound),
                    radius=r, center=(x,0.,0.))

    def distance(record, p):
        return math.dist(record["center"],p)-record["radius"]

    def query(module, records, owners):
        calls = []
        def trace(record,p):
            calls.append((record["owner"],p))
            return distance(record,p)
        result = module.prepare(records,trace)(owners)
        verify(records,owners,result,distance)
        return result,calls

    cases = [
        ([ball("a",0.),ball("b",3.)], "gap"),
        ([ball("a",0.,1.),ball("b",2.,1.)], "unknown"),
        ([ball("a",0.),ball("b",.2)], "unknown"),
        ([ball("a",0.),ball("b",.1)], "overlap"),
        ([dict(ball(k,0.,.04),center=(.25,)*3) for k in "ab"], "overlap"),
        ([ball("a",-2.),ball("a",2.),ball("b",2.),ball("b",-2.)], "overlap"),
    ]
    # A query with two intersecting tuples must alternate, even on exhaustion.
    cases.append(([ball("a",0.),ball("a",.4),ball("b",.2)], "unknown"))
    outputs = []
    for records,expected in cases:
        both = []
        for owners in (("a","b"),("b","a")):
            old, prefix = query(control_contacts,records,owners)
            new, calls = query(contacts,records,owners)
            need(calls[:len(prefix)] == prefix, "R4 scan changed")
            need(len(calls)-len(prefix) <= 4096*len(owners), "probe budget")
            if expected == "unknown" and prefix:
                extra = calls[len(prefix)::2]
                need(len(extra)==4096, "exhaustion")
                if len(records)==3:
                    need([p for k,p in extra[:4]] == [( .09999999999999998,0.,0.),
                          (.3,0.,0.),(-.35000000000000003,-.5,-.5),(-.15,-.5,-.5)], "round robin")
            if old["kind"] != "unknown":
                need(encode(old) == encode(new), "changed certificate")
            if expected:
                need(new["kind"] == expected, "analytic class")
            both.append((new,hashlib.sha256(encode(calls)).hexdigest(),len(calls)))
        need(both[0][0]["kind"] == both[1][0]["kind"], "side-dependent class")
        outputs.append(both)
    from morphospace.r4 import field, union
    plan = dict(parts=[dict(id=k,parent=parent,color=[1.,1.,1.,1.],
                           points=[[0.,0.,z],[0.,0.,z+1]],radii=[[.2,.2]]*2)
                       for k,parent,z in (("a",None,0.),("b","a",.8))])
    prim = field.prepare(plan)
    row, = union.diagnose(plan,prim)
    verify(prim,("a","b"),row,field.distance)
    need(row["kind"]=="overlap", "C7 certificate")
    # Six intersecting tuples get 682 complete rounds and four extra probes.
    # Only the last A and the first B meet at centre 683 (depth 4, code 97).
    code = 682 - (1+8+64+512)
    target = tuple(-1+(2*sum(((code>>(3*i+j))&1)<<i for i in range(4))+1)/16
                   for j in range(3))
    records = [dict(ball(k,0.,.001),center=c)
               for k,c in zip("aaabb",[(-.8,)*3,(-.7,)*3,target,target,(.8,)*3])]
    limit = [query(contacts,records,pair)[0]["kind"] for pair in (("a","b"),("b","a"))]
    return outputs,limit


def boundaries():
    from morphospace.r4 import attribution
    plan = dict(parts=[dict(id=k,parent=parent,color=[1.,1.,1.,1.])
                       for k,parent in (("a",None),("b","a"))])
    xyz = [(1,0,0),(0,1,0),(-1,0,0),(0,-1,0),(0,0,1),(0,0,-1)]
    faces = [(4,i,(i+1)%4) for i in range(4)] + [(5,(i+1)%4,i) for i in range(4)]
    outputs = []
    for branch in (False,True):
        def sample(point):
            x,y,z = point
            return -.1, "b" if z>0 and (not branch or x*y>0) else "a"
        sample.witness = lambda p: (*sample(p),int(sample(p)[1]=="b"),.25)
        for reverse in (False,True):
            results = []
            for order in (faces,faces[::-1],faces[3:]+faces[:3]):
                ids = [i for face in order for i in (face[::-1] if reverse else face)]
                try:
                    raw = attribution.assign(plan,dict(positions=xyz,indices=ids),sample)
                except ValueError as exc:
                    need(branch and "branching" in str(exc), "cycle failure")
                    results.append(str(exc))
                else:
                    need(not branch and raw["indices"] == ids, "branch or changed ids")
                    loops = raw["attachments"]
                    need(len(loops)==1 and loops[0]["boundary"] ==
                         ([0,3,2,1] if reverse else [0,1,2,3]), "orientation")
                    results.append(loops)
            need(len(set(map(encode,results)))==1, "face order")
            outputs.append(results[0])
    return outputs


def worker(folder, arch, mode):
    need(sys.version_info[:3]==(3,12,0) and platform.machine()==arch,"interpreter")
    import morphospace as m
    snaps = [m.snapshot(dict(version=m.traits.VERSION,plant=0),seed,mode) for seed in (42,43)]
    for name, result in (("snapshots",snaps),("contacts",contacts_test()),("cycles",boundaries())):
        (folder/name).write_bytes(encode(result))


def same(a,b):
    return hashlib.sha256(a).digest()==hashlib.sha256(b).digest() and a==b


def matrix(root, src, script=__file__):
    env = dict(os.environ,PYTHONPATH=os.pathsep.join(map(str,(src,src/"tests"))))
    runs = {}
    for code in itertools.product(range(2),repeat=3):
        a, mode, rep = code
        arch = ("arm64","x86_64")[a]
        folder = root/str(len(runs))
        folder.mkdir()
        subprocess.run(["arch","-"+arch,sys.executable,"-B",script,str(folder),arch,str(mode)],
                       cwd=ROOT,env=dict(env,PYTHONHASHSEED=str(rep+1)),check=True,timeout=300)
        runs[code] = folder
    for axis,name in enumerate(("architecture","mode","process")):
        pairs = [(d,runs[k[:axis]+(1,)+k[axis+1:]]) for k,d in runs.items() if not k[axis]]
        for left,right in pairs:
            names = {p.name for d in (left,right) for p in d.iterdir()}
            need(all(same((left/n).read_bytes(),(right/n).read_bytes()) for n in names),name)
        print(name,len(pairs))
    if script!=__file__:
        return
    first = runs[0,0,0]
    both,limit = json.loads((first/"contacts").read_bytes())
    print("six-tuple budget",limit)
    print("different first points",sum(x[0]["point"]!=y[0]["point"] for x,y in both))
    print("small intersection",both[4][0][0]["kind"],"tangent calls",both[2][0][2])
    print("branch",json.loads((first/"cycles").read_bytes())[2])


if __name__ == "__main__":
    try:
        if len(sys.argv)==4:
            worker(Path(sys.argv[1]),sys.argv[2],int(sys.argv[3]))
        else:
            base = Path(os.environ["BUILD_ROOT"]).resolve()
            need(ROOT not in (base,*base.parents),"external build")
            with tempfile.TemporaryDirectory(dir=base) as tmp:
                matrix(Path(tmp),stage(Path(tmp)))
    except Exception as exc:
        import traceback
        print(type(exc).__name__,[(t.name,t.lineno) for t in traceback.extract_tb(exc.__traceback__)],
              str(exc) if type(exc) is RuntimeError else "stopped")
        sys.exit(1)
