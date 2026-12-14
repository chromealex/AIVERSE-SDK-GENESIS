"""Offline C13 evidence binding. No candidate execution in this file."""
from pathlib import Path
import gzip, hashlib, itertools, json, os, re, subprocess, sys
BASE="8558f9816f8e20aeef382d0cc75a3305467a0c5e"
REG="462913bb27defbcab4a37680e11c94de65cb3a5e"
API="b8dfa9c59e340b9f83cf07418d48de37f3808f03"
S11="c447e308e51bc03855e5ff85c622729d30e8c68c"
E2="641b3118db33c9d6ef857d6044f8b5905276d420"
C="research/ms10q-r4-c23/"
S="research/ms10q-sections-c17/"
R="research/ms10q-r2-c17/"
ROOT=Path(__file__).resolve().parents[2]
CAPS=(120000,140000,160000,150000,160000,900000,80000,120000,120000,160000,100000,80000,300000,450000)
BUDGET=dict(depth=18,samples_per_radius=4,max_nodes=1000000,max_leaves=250000,
            max_samples=1500000,max_triangles=900000)


def need(test,msg):
    if not test:
        raise ValueError(msg)


def git(*args):
    return subprocess.check_output(["git",*args],cwd=ROOT,stderr=subprocess.PIPE)


def blob(rev,f):
    need(re.fullmatch("[a-f0-9]{40}",rev),"full pin")
    return git("show",rev+":"+f)


def lines(f,rev=BASE):
    return list(map(json.loads,blob(rev,f).splitlines()))


def digest(s):
    return isinstance(s,str) and re.fullmatch("[a-f0-9]{64}",s)


def index(rows,field,n):
    out={}
    for x in rows:
        k=x["seed"],x[field]
        need(all(type(i)==int for i in k) and k not in out,"duplicate")
        out[k]=x
    need(set(out)==set(itertools.product((42,43),range(n))),"coverage")
    return out


def grid():
    raw=blob(BASE,R+"audit.jsonl.gz")
    need(raw==blob(BASE,"research/ms10q-relative-c17/audit.jsonl.gz"),"E2 drift")
    rows=list(map(json.loads,gzip.decompress(raw).splitlines()))
    # SHA-256 of sorted independent C13 schedule items from 817e8dad.
    original=list(map(json.loads,gzip.decompress(blob(BASE,"research/ms10q-events-package/audit.jsonl.gz")).splitlines()))
    expected={(x["seed"],x["pair"],x["t14"]):x["original"] for x in original}
    need(len(original)==12046 and hashlib.sha256(json.dumps(sorted(expected.items())).encode()).hexdigest()
         =="3abedcb623f185a964df7742ab7abb5ce2170979d7fde7ff7614c7b996467235","independent schedule")
    need(len(expected)==len(rows)==12046,"grid")
    mid={}
    for x in rows:
        key=x["seed"],x["pair"],x["t14"]
        need(key in expected and x["original"]==expected.pop(key),"schedule")
        need(not x["error"] and x["h"]>=x["limit"]==max(.00002,.00002*x["D"]) and digest(x["sha256"]),"limit")
        if key[-1]==50000000000000:
            mid[key[:2]]=x["sha256"]
    need(len(mid)==182,"midpoint")
    return mid


def bind(x,y,scope,plan=None):
    need(y["scope"]==scope and x["status"]==y["upstream"],"upstream")
    if x["status"]=="rejected":
        need(x["reason"]==y["reason"] and x["reason"] and "sha256" not in x and
             not set(y).intersection(("sha256","plan","mapping","s1","boundary")),"refusal")
        return False
    need(digest(x["sha256"]) and x["sha256"]==y["sha256"] and digest(y["plan"]) and digest(y["mapping"]),"hash")
    if scope=="reference":
        need(x["status"] in ("failed","pass") and x["audit"]==y["mapping"] and
             x["limit"]==CAPS[x["case"]] and (x["status"]=="pass")== (y["combined"]=="pass"),"map or cap")
        checks={k:x["issues"].get(k,"pass") for k in ("geometry","smooth","materials","detail")}
    else:
        need(x["status"]=="exported" and y["plan"]==plan,"midpoint binding")
        checks=x["checks"]
    for k in ("geometry","smooth","materials","detail"):
        need(checks[k] and y["legacy" if k=="detail" else k]==checks[k],"gate")
    need(y["boundary"] and y["s1"] and (y["boundary"]=="pass" or y["s1"]!="pass"),"seam")
    return True


def archive():
    mid=grid()
    modes=[]
    out={"grid":12046,"base":BASE}
    raw=lines(R+"mid.jsonl")
    need(len(raw)==364,"modes")
    for mode in (0,1):
        m={}
        for scope,field,n in (("reference","case",14),("midpoint","pair",91)):
            xs=lines(R+f"references-{mode}.jsonl") if field=="case" else [x for x in raw if x["mode"]==mode]
            src=index(xs,field,n)
            dst=index(lines(S+scope+f"-{mode}.jsonl"),"index",n)
            exported=sum(bind(x,dst[k],scope,mid.get(k)) for k,x in src.items())
            m[scope]=({k:{a:b for a,b in v.items() if a!="mode"} for k,v in src.items()},dst)
            out[scope]=dict(rows=len(dst),exported=exported,rejected=len(dst)-exported,
                    boundary=sum(x.get("boundary")=="pass" for x in dst.values()),
                    s1=sum(x.get("s1")=="pass" for x in dst.values()))
        modes.append(m)
    need(modes[0]==modes[1],"mode mismatch")
    out.update(modesIdentical=True,qualification="not accepted")
    return out


def freeze(pin):
    need(re.fullmatch("[0-9a-f]{40}",pin),"pin")
    git("merge-base","--is-ancestor",REG,pin)
    need(blob(pin,C+"PROTOCOL.md")==blob(REG,C+"PROTOCOL.md"),"protocol")
    paths=set(git("diff","--name-only",BASE,pin).decode().splitlines())
    need(not any(f.startswith(("src/","tests/","morphospace/",R,S)) and
                 not f.startswith("morphospace/r4/") for f in paths),"protected")
    need(blob(pin,"docs/morphospace-q1.md")==blob(REG,"docs/morphospace-q1.md"),"thresholds")
    if C+"FREEZE.md" not in paths:
        return dict(pin=pin,status="insufficient",reason="missing freeze")
    first=git("log","--diff-filter=A","--format=%H",pin,"--",C+"FREEZE.md").decode().splitlines()
    need(len(first)==1 and blob(first[0],C+"FREEZE.md")==blob(pin,C+"FREEZE.md"),"freeze drift")
    need(not git("diff","--name-only",first[0],pin,"--","morphospace/r4"),"late edits")
    return dict(pin=pin,status="review required",freeze=first[0])


if __name__=="__main__":
    result={"archive":archive,"freeze":freeze}[sys.argv[1]](*sys.argv[2:])
    print(json.dumps(result,indent=2,sort_keys=True))
