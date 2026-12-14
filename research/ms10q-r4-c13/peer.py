"""Check the frozen six E2 plans independently, including C17's two-mode adapter."""
from candidate import *
from freeze_check import PIN,CODE
import itertools,types

ADAPTER="945800ad573bef43d9f0d39a76610192efeb2977"


def module(rev,path):
    out=types.ModuleType("reader")
    exec(compile(blob(rev,path),Path(path).name,"exec"),out.__dict__)
    return out


def run():
    os.chdir(ROOT)
    sys.path.insert(0,str(ROOT/"research/ms10q-package"))
    lock=locked(PIN)
    need(lock["status"]=="bound","pending")
    manifest=json.loads(Path(__file__).with_name("frozen.json").read_text())
    with stage(lock["pins"]) as r4:
        trial=module(CODE,C+"trial.py")
        adapter=module(ADAPTER,"research/ms10q-r4-c17/matrix.py")
        path=Path(r4.__file__).parent.parent/"lock.json"
        path.write_text(json.dumps(dict(freeze=PIN,sources={k+".py":x["sha256"] for k,x in manifest["modules"].items()})))
        need(json.loads(path.read_text())==json.loads(blob("f95931b2de879e71b462c0718fb3d484288db756",
             "research/ms10q-r4-c17/lock.json")),"C17 lock")
        os.environ["R4_LOCK"]=str(path)
        old=lines(R+"mid.jsonl")
        references=sorted((ROOT/"morphospace/references").glob("*.json"))
        expected=list(trial.cases())
        need(len(expected)==6,"sample count")
        for j,(v,seed,p,slots,cap) in enumerate(expected):
            i=j%3
            scope="reference" if i<2 else "midpoint"
            tick=None
            if scope=="midpoint":
                i=min(x["pair"] for x in old if x["seed"]==seed and "sha256" in x)
                tick=50000000000000
            h=m.q1.digest(p)
            prior=trial.measure(v,seed,p,slots,cap)
            need(prior["planSha256"]==h,"C23 plan")
            a,b=[adapter.check((scope,i,seed,n,tick,h)) for n in (0,1)]
            need(a.pop("mode")==0 and b.pop("mode")==1 and a==b,"C17 mode drift")
            need(a["plan"]==h==a["stats"]["planSha256"],"C17 plan")
            if "sha256" in prior:
                need((a["sha256"],a["mapping"])==(prior["sha256"],prior["audit"]),"artifact")
            else:
                need(a["status"]=="rejected" and a["reason"]==prior["reason"],"reason")
            need(all(a["stats"][k]==prior[k] for k in a["stats"]),"counters")
            yield dict(scope=scope,index=i,seed=seed,stats=prior)


if __name__=="__main__":
    for row in run():
        print(json.dumps(row,sort_keys=True),flush=True)
