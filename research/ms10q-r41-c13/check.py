"""C13 independent R4.1 controls and source verification."""
import hashlib, json, math, sys, os, re, subprocess, types, itertools, tempfile
from pathlib import Path
BASE="804d1c000cb5558a358d952dff3ab2ce5443309e"
SDK="8558f9816f8e20aeef382d0cc75a3305467a0c5e"
CONTROL="35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
ENTRY="de882ba9f2a9c6991e022481ab760a46121b5694"
REG="6b7a801ac564ffe65ec90ff69ef4e0775548a0ef"
C="research/ms10q-r41-c23/"
R="research/ms10q-r4-c23/"
M="morphospace/r4/"
PATCHES={M+x+".py" for x in ("contacts","union","attribution","refine","extract")}
ROOT=Path(__file__).resolve().parents[2]


def need(value,msg):
    if not value:
        raise ValueError(msg)


def git(*args):
    return subprocess.check_output(["git",*args],cwd=ROOT,stderr=subprocess.PIPE)


def blob(rev,path):
    need(re.fullmatch("[0-9a-f]{40}",rev),"revision")
    return git("show",rev+":"+path)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def control():
    rows={}
    for line in blob(CONTROL,R+"FREEZE.md").decode().splitlines():
        if line.startswith("- "):
            _,path,pin,h=line.split()
            pin=ENTRY if pin=="C23" else pin
            need(path not in rows and sha(blob(pin,path))==h,"old binding")
            rows[path]=[pin,h]
    need(len(rows)==17,"old coverage")
    return rows


def preflight(pin):
    need(re.fullmatch("[0-9a-f]{40}",pin),"revision")
    git("merge-base","--is-ancestor",REG,pin)
    need(blob(REG,C+"PROTOCOL.md")==blob(pin,C+"PROTOCOL.md"),"protocol")
    paths=set(git("diff","--name-only",BASE,pin).decode().splitlines())
    need(all(f.startswith(C) or f=="docs/morphospace-q1.md" for f in paths),"scope")
    need(blob(pin,"docs/morphospace-q1.md")==blob(REG,"docs/morphospace-q1.md"),"Q1 changed")
    old=control()
    out=dict(registered=REG,control=len(old),pin=pin)
    if C+"FREEZE.md" not in paths:
        return dict(out,status="insufficient")
    first=git("log","--diff-filter=A","--format=%H",pin,"--",C+"FREEZE.md").decode().splitlines()
    need(len(first)==1,"freeze")
    rev=first[0]
    for f in ("FREEZE.md","pins.json","stage.py"):
        need(blob(rev,C+f)==blob(pin,C+f),"post-freeze edit")
    code="ec5ac98b4d31b9bdbfe4378d46efd68fd245f6f9"
    need(git("rev-parse",rev+"^").decode().strip()==code,"candidate pin")
    need(git("diff","--name-only",code,rev).decode().splitlines()==[C+"FREEZE.md"],"freeze only")
    document=blob(rev,C+"FREEZE.md").decode()
    need(all(k in document for k in (BASE,CONTROL,ENTRY,SDK,REG,code)),"registration")
    for f in ("probe.py","stage.py","synthetic.py","pins.json","run.sh"):
        need(C+f+" "+sha(blob(rev,C+f)) in document,"driver")
    patches=json.loads(blob(rev,C+"pins.json"))
    need(set(patches)==PATCHES,"patch roster")
    for path,(source,h) in patches.items():
        need(path+" "+source+" "+h in document and sha(blob(source,path))==h,"patch digest")
    return dict(out,status="pinned",freeze=rev,patches=patches)


def verify_witness(records,owners,r,distance):
    groups=[[x for x in records if x["owner"]==k] for k in owners]
    need(all(groups),"missing source")
    separated=all(any(max(p["lo"][i] for p in combo)>min(p["hi"][i] for p in combo)
                      for i in range(3)) for combo in itertools.product(*groups))
    kind=r["kind"]
    need(kind in ("gap","unknown","overlap") and (kind=="gap")==separated,"gap")
    if kind!="overlap":
        need(all(r[k] is None for k in ("point","indices","values")),"false data")
        return
    xyz=r["point"]
    need(len(xyz)==3 and all(math.isfinite(x) for x in xyz),"point")
    need(len(owners)==len(r["indices"])==len(r["values"]),"length")
    for owner,i,value in zip(owners,r["indices"],r["values"]):
        need(type(i)==int and 0<=i<len(records) and records[i]["owner"]==owner,"owner")
        p=records[i]
        need(all(a<x<b for a,x,b in zip(p["lo"],xyz,p["hi"])),"open support")
        need(math.isfinite(value) and value==distance(p,xyz)<0,"sign")


def verdict(r):
    return tuple(r[k] for k in ("kind","point","indices","values"))


def trace(records,owners,distance,previous,current):
    def measure(mod):
        calls=[]
        def logged(p,q):
            calls.append((p["owner"],tuple(q)))
            return distance(p,q)
        test=mod.prepare(records,logged)
        r=test(owners)
        verify_witness(records,owners,r,distance)
        return r,calls
    old,a=measure(previous)
    new,b=measure(current)
    need(b[:len(a)]==a,"old probe order")
    extra=b[len(a):]
    if old["kind"]!="unknown":
        need(verdict(new)==verdict(old) and not extra,"old witness lost")
    need(len(extra)<=4096*len(owners),"budget")
    if any("_data" in r for r in records):
        from order import verify
        verify(records,owners,extra)
    return old,new,len(extra)


def module(src):
    m=types.ModuleType("probe")
    exec(compile(src,"contacts.py","exec"),m.__dict__)
    return m


def refused(fn,*args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("corruption accepted")


def synthetic(pin=None):
    f=M+"contacts.py"
    previous=module(blob(control()[f][0],f))
    current=module(blob(pin,f)) if pin else previous
    a=dict(owner="a",lo=(0.,)*3,hi=(1.,)*3,radius=.1)
    b=dict(a,owner="b")
    owners=("a","b")
    def ball(p,xyz):
        return math.dist(xyz,(.5,.5,.5))-.125
    for target,radius in [(.5,.125),(.125,.01)]:
        def distance(p,xyz):
            return math.dist(xyz,(target,)*3)-radius
        old,new,_=trace([a,b],owners,distance,previous,current)
        need(new["kind"]==("overlap" if pin or target==.5 else "unknown"),"sphere")
    for lo,kind in ((1.,"unknown"),(2.,"gap")):
        _,r,n=trace([a,dict(b,lo=(lo,)*3,hi=(lo+1,)*3)],owners,ball,previous,current)
        need(r["kind"]==kind and not n,"grazing")
    _,r,n=trace([a,a.copy(),b,b.copy()],owners,lambda p,q:0.,previous,current)
    need(r["kind"]=="unknown","zero contact")
    r=previous.prepare([a,b],ball)(owners)
    for corruption in (dict(indices=(1,0)),dict(indices=(0,)),dict(values=(0.,-1.)),
                       dict(point=(0.,.5,.5)),dict(point=(math.nan,)*3),dict(kind="gap")):
        refused(verify_witness,[a,b],owners,dict(r,**corruption),ball)
    print("synthetic contacts verified, additional zero-field evaluations",n)


if __name__=="__main__":
    if sys.argv[1]=="preflight":
        print(json.dumps(preflight(sys.argv[2]),sort_keys=True,indent=2))
    elif sys.argv[1]=="synthetic":
        synthetic(*sys.argv[2:])
    else:
        raise SystemExit(2)
