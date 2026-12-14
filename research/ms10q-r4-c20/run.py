"""R4 synthetic-only pre-attribution audit. No real inputs or image output."""
import json
from hashlib import sha256
from pathlib import Path
import sys
from morphospace import q1, r4
from morphospace.r4 import tree, refine, field, extract, union
from check import check, compare, need
from cases import fixtures, across


def resolution(cell,cfg,prims):
    side = cell[-1]*cfg["step"]
    lo = [a+b*cfg["step"] for a,b in zip(cfg["origin"],cell[:3])]
    for p in prims:
        if all(x<=hi and x+side>=low for x,low,hi in zip(lo,p["lo"],p["hi"])):
            need(4*side<=p["radius"],"underresolved support")


def attempt(case):
    name,plan,probes,components = case
    before = q1.digest(plan)
    row = dict(case=name,stage="q1")
    try:
        row["D"] = q1.preflight(plan)
        row["stage"] = "field"
        prims = field.prepare(plan)
        cfg = r4.config(prims)
        sample = union.prepare(prims)
        value = r4.lattice(cfg,sample,row)
        choose = refine.prepare(prims,cfg)
        n = 1<<cfg["depth"]
        root = tuple(value(n*(i&1),n*((i>>1)&1),n*(i>>2)) for i in range(8))
        need(min(root)>0,"root not clear")
        centre = tuple(x+cfg["step"]*n/2 for x in cfg["origin"])
        need(choose(centre,n*cfg["step"],root)=="split","lost all-positive root")
        for p in plan["parts"]:
            need(sample(tuple((a+b)/2 for a,b in zip(*p["points"])))[0]<0,"lost core")
        if name in ("apart","narrow","overlap"):
            x = plan["parts"][1]["points"][0][0]
            gap = sample(((x+.002)/2,.0337,0.))[0]
            row["gap_field_m"] = gap
            need((gap>0)==(components==2),"wrong analytic gap sign")
        row["stage"] = "tree"
        leaves = tree.build(cfg,value,choose)
        row["leaves"] = len(leaves)
        row["levels"] = sorted({c[3] for c in leaves})
        for cell in leaves:
            resolution(cell,cfg,prims)
        row["stage"] = "extract"
        surface = extract.extract(leaves,cfg,value)
        row["triangles"] = len(surface["indices"])//3
        row["hash"] = sha256(json.dumps(surface,allow_nan=False,separators=(",",":")).encode()).hexdigest()
        row["stage"] = "independent"
        row.update(check(surface,probes,components))
        row["stage"] = "pass"
    except ValueError as exc:
        row["reason"] = str(exc)
    need(q1.digest(plan)==before,"input mutation")
    print(row,flush=True)
    return row


def negative():
    def reject(f,*args):
        try:
            f(*args)
        except ValueError:
            return
        raise AssertionError("corruption accepted")
    reject(compare,[],across(.003))
    reject(compare,[-.01,.0261],[(-.01,.01),(.01,.01),(.0101,.008),(.0261,.008)])
    reject(compare,[-.01,.01],across(.003))
    reject(resolution,(0,0,0,1),dict(origin=[0]*3,step=.001),
           [dict(lo=[0]*3,hi=[1]*3,radius=.003)])


if __name__=="__main__":
    negative()
    rows = [attempt(case) for case in fixtures()]
    repeat = attempt(next(fixtures()))
    need(repeat==rows[0],"repeat drift")
    Path(sys.argv[1]).write_text(json.dumps(rows,indent=2,sort_keys=True)+"\n")
    sys.exit(int(any(r["stage"]!="pass" for r in rows)))
