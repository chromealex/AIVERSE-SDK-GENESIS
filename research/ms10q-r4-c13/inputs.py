"""Check both native input modes, independent of R4."""
from audit import *
import platform
sys.path.insert(0,str(ROOT))
import morphospace as m
from morphospace import relative_snapshot as wire


def jobs(scope):
    files=sorted((ROOT/"morphospace/references").glob("*.json"))
    vectors=[m.read(p) for p in files]
    need(len(vectors)==14,"roster")
    refs=scope=="reference"
    n=14 if refs else 91
    table=index(lines(S+scope+"-0.jsonl"),"index",n)
    mid=grid()
    pairs=list(itertools.combinations(range(14),2))
    for seed in (42,43):
        for i in range(n):
            previous=table[seed,i]
            if refs:
                left,right=[m.snapshot(vectors[i],seed,mode) for mode in (0,1)]
                need(left==right,"endpoint modes")
                v=left["vector"]
                plan=m.plan(v,seed)
                slots=None
                cap=CAPS[i]
            else:
                a,b=pairs[i]
                records=[next(wire.samples(vectors[u],vectors[w],[50000000000000],seed,mode))
                         for u,w in ((a,b),(b,a)) for mode in (0,1)]
                need(all(x==records[0] for x in records),"direction or mode")
                v,plan,slots=[records[0][f] for f in ("vector","plan","slots")]
                need(m.q1.digest(plan)==mid[seed,i],"E2 plan")
                cap=CAPS[a]+CAPS[b]
            h=m.q1.digest(plan)
            need(h==previous.get("plan",h),"archived plan")
            pts=[q for p in plan["parts"] for q in p["points"]]
            r=[q for p in plan["parts"] for q in p["radii"]]
            D=max(*(max(x)-min(x) for x in zip(*pts)),2*max(map(max,r)))
            need(D==m.preflight(plan) and 2*min(map(min,r))>=max(.00002,.00002*D),"thickness")
            yield (seed,i),v,plan,slots,cap,previous


if __name__=="__main__":
    scope=sys.argv[1]
    records=[(key,m.q1.digest(p),"sha256" in prev) for key,v,p,sl,cap,prev in jobs(scope)]
    print(json.dumps(dict(scope=scope,arch=platform.machine(),plans=len(records),
                          archiveMatches=sum(x[-1] for x in records),sha256=m.q1.digest(records)),sort_keys=True))
