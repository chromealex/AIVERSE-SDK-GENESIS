"""Offline checker. Imports only pinned overlays for the frozen jobs."""
from check import *
from collections import Counter
import gzip

ADAPTER="bda7859106a0f020097fa3c33a6b0bb14e8e5abf"
J="research/ms10q-r41-c17/"


def stage(where,pin):
    info=preflight(pin)
    need(info["status"]=="pinned" and info["freeze"]==pin,"no freeze")
    old=control()
    sources={}
    (where/"r4").mkdir()
    for path,(rev,sig) in (old|info["patches"]).items():
        if path.startswith(M):
            dst=where/"r4"/Path(path).name
            sources[dst.name]=sig
        elif Path(path).name in ("morphospace_sections_s11.py","morphospace_boundary.py","trial.py"):
            dst=where/Path(path).name
        else:
            continue
        data=blob(rev,path)
        need(sha(data)==sig,"staged source")
        dst.write_bytes(data)
    need(len(sources)==11,"modules")
    for f in ("matrix.py","six.py"):
        (where/f).write_bytes(blob(ADAPTER,("research/ms10q-r4-c17/" if f=="matrix.py" else J)+f))
    file=where/"lock.json"
    file.write_text(json.dumps(dict(freeze=pin,sources=sources)))
    os.environ["R4_LOCK"]=str(file)
    need(not git("diff","--name-only",SDK,"HEAD","--","tests","src","research/ms10q-package",
                 "morphospace",":(exclude)morphospace/r4"),"SDK")
    sys.path[:0]=[str(where),str(ROOT),str(ROOT/"tests"),str(ROOT/"research/ms10q-package")]
    import morphospace as m
    m.__path__.insert(0,str(where))
    import matrix
    matrix.bind()


def verify_graph(plan,baseline):
    import six
    from morphospace.r4 import contacts,field,union
    from morphospace.q1 import digest
    ps=field.prepare(plan)
    fixed=control_contact
    direct=contacts.prepare(ps,field.distance)
    pairs=[(p["parent"],p["id"]) for p in plan["parts"] if p["parent"] is not None]
    reported=union.diagnose(plan,ps)
    need(len(reported)==len(pairs)==len(set(pairs)),"edge roster")
    changes=Counter()
    def entry(edge,item):
        return dict(edge=digest(edge),kind=item["kind"],witness=digest([item[k] for k in ("indices","point","values")]))
    all_edges=[]
    max_points=0
    for edge,row,logged in zip(pairs,reported,baseline,strict=True):
        old,new,n=trace(ps,edge,field.distance,fixed,contacts)
        need(n%2==0,"partial query")
        max_points=max(n//2,max_points)
        need(entry(edge,old)==logged,"baseline edge")
        need(tuple(row["owners"])==edge and verdict(direct(edge))==verdict(new)==verdict(row),"classifier")
        changes[old["kind"]+"_"+new["kind"]]+=1
        all_edges.append(entry(edge,new))
    need(all_edges==six.edges(plan),"C17 edge mismatch")
    return changes,all_edges,max_points,digest(reported)


def measure(pin,mode):
    from morphospace.q1 import digest
    import trial,six,matrix
    base=json.loads(blob(ADAPTER,J+"control.json"))
    need(base["counts"]==dict(overlap=92,unknown=17),"prior")
    schedule=list(trial.cases())
    need(len(schedule)==len(base["cases"])==6,"six")
    raw=blob(SDK,"research/ms10q-r2-c17/audit.jsonl.gz")
    grid={(x["seed"],x["pair"],x["t14"]):x["sha256"]
          for x in map(json.loads,gzip.decompress(raw).splitlines())}
    need(len(grid)==12046,"grid")
    pairs=list(itertools.combinations(range(14),2))
    changes,stops=Counter(),Counter()
    rows=[]
    high=0
    old_stats=[]
    journal=[]
    for jobplan,prior,case in zip(six.jobs(mode),base["cases"],schedule,strict=True):
        job,p=jobplan
        v,seed,body,slots,cap=case
        scope,i,s,n,t,h=job
        before=prior["result"]
        need([scope,i,s,t,h]==[before[k] for k in ("scope","index","seed","tick","plan")],"selection")
        need(before["reason"]=="contact unknown" and before["status"]=="rejected","R4 decision")
        old_stats.append(dict(before["stats"],reason=before["reason"]))
        need(s==seed and mode==n and h==digest(p)==digest(body),"input")
        need(grid[s,i if t else pairs.index((i,i+1)),t or 0]==h,"E2")
        delta,ledger,maximum,w=verify_graph(p,prior["links"])
        high=max(high,maximum)
        changes.update(delta)
        need(digest(p)==h,"plan mutation")
        result=matrix.check(job)
        need(result.pop("mode")==mode and result["plan"]==h==result["stats"]["planSha256"],"mode")
        stage_name=result["stats"]["stage"]
        if result["status"]=="rejected":
            need(result.get("reason") and "sha256" not in result,"refusal")
            stops[stage_name]+=1
            need(stage_name=="contacts" and result["reason"]=="contact unknown","C23 refusal")
            journal.append(dict(contacts=dict(delta),witnessDigest=w,refusal=result["reason"],
                                stats=result["stats"],entered=["preflight","covers","field","contacts"]))
        else:
            need(result["status"] in ("pass","failed") and result["sha256"] and result["mapping"],"export")
            need((result["status"]=="pass")==all(v=="pass" for v in result["checks"].values()),"gate")
        rows.append(dict(result=result,links=ledger))
    old=sha("".join(json.dumps(x,sort_keys=True)+"\n" for x in old_stats).encode())
    need(old in blob(BASE,R+"HANDOFF.md").decode(),"R4 replay hash")
    need(changes["overlap_overlap"]==92 and sum(changes.values())==109,"paired coverage")
    trial=sha("".join(json.dumps(x,sort_keys=True)+chr(10) for x in journal).encode())
    need(trial in blob("76d310e6da2db7ac3387cb7a40bd3809a6cf519e",C+"HANDOFF.md").decode(),"trial mismatch")
    return dict(trial=trial,freeze=pin,changes=changes,stages=stops,maxExtraPoints=high,
                exports=6-sum(stops.values()),passed=sum(x["result"]["status"]=="pass" for x in rows),
                prior=old,ledger=digest(rows),cases=rows)


if __name__=="__main__":
    pin=sys.argv[1]
    build=Path(os.environ["BUILD_ROOT"]).resolve()
    need(not build.is_relative_to(ROOT),"external")
    os.chdir(ROOT)
    control_contact=module(blob(control()[M+"contacts.py"][0],M+"contacts.py"))
    with tempfile.TemporaryDirectory(dir=build) as temp:
        stage(Path(temp),pin)
        print(json.dumps(measure(pin,int(sys.argv[2])),sort_keys=True,allow_nan=False))
