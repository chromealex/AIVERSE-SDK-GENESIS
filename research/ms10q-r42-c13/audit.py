"""Stage 1 only. No real candidate imports in the preflight or synthetic oracle."""
from pathlib import Path
from fractions import Fraction as Q
import hashlib, json, os, re, subprocess, sys, itertools, math
from collections import Counter
ROOT=Path(__file__).resolve().parents[2]
BASE="76d310e6da2db7ac3387cb7a40bd3809a6cf519e"
SDK="8558f9816f8e20aeef382d0cc75a3305467a0c5e"
C13="4cb2994d780297323c3ecfdbea103c7935d64c53"
C17="c0f62cec5463f6cbbe661114768d9366fdad02d9"
R4="35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
R41="25818cdad49175161173401d4ef7d0563a60438e"
REG="7c3a60329d424ff3d750e6d21baeb5900441642d"
C="research/ms10q-r42-c23/"
D="research/ms10q-r41-c17/"
M="morphospace/r4/"


def need(t,why):
    if not t:
        raise ValueError(why)


def git(*args):
    return subprocess.check_output(["git",*args],cwd=ROOT,stderr=subprocess.PIPE)


def blob(rev,path):
    need(re.fullmatch("[a-f0-9]{40}",rev),"full pin")
    return git("show",rev+":"+path)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def digest(x):
    return sha(json.dumps(x,allow_nan=False,sort_keys=True,separators=(",",":")).encode())


def sources():
    path="research/ms10q-r4-c23/FREEZE.md"
    old={}
    for line in blob(R4,path).decode().splitlines():
        if line.startswith("- "):
            _,f,rev,h=line.split()
            rev="de882ba9f2a9c6991e022481ab760a46121b5694" if rev=="C23" else rev
            need(sha(blob(rev,f))==h and f not in old,"R4 source")
            old[f]=(rev,h)
    need(len(old)==17,"R4 pins")
    prefix="research/ms10q-r41-c23/"
    lock=blob(R41,prefix+"FREEZE.md").decode()
    patches=json.loads(blob(R41,prefix+"pins.json"))
    need(set(patches)=={M+k+".py" for k in ("contacts","union","attribution","refine","extract")},"R4.1 set")
    for f,(rev,h) in patches.items():
        need(f+" "+rev+" "+h in lock and sha(blob(rev,f))==h,"R4.1 source")
    return old|patches


def baseline():
    return json.loads(blob(C17,D+"candidate.json"))["cases"]


def archive(rows):
    need(len(rows)==6 and len({r["result"]["plan"] for r in rows})==6,"plan roster")
    counts=Counter()
    for r in rows:
        result,links=r["result"],r["links"]
        need(result["status"]=="rejected" and result["reason"]=="contact unknown","R4.1 refusal")
        need(len(links)==len({x["edge"] for x in links}),"duplicate link")
        counts.update(x["kind"] for x in links)
    need(counts=={"overlap":100,"unknown":9},"counts")
    earlier=json.loads(blob(C13,"research/ms10q-r41-c13/result.json"))
    need(digest(rows)==earlier["ledger"],"R4.1 mismatch")
    need(earlier["trial"] in blob(BASE,"research/ms10q-r41-c23/HANDOFF.md").decode(),"trial")
    return dict(control=digest(rows),connections=counts,plans=len(rows))


def freeze(pin):
    need(re.fullmatch("[0-9a-f]{40}",pin),"revision")
    git("merge-base","--is-ancestor",REG,pin)
    need(blob(REG,C+"PROTOCOL.md")==blob(pin,C+"PROTOCOL.md"),"protocol")
    paths=set(git("diff","--name-only",BASE,pin).decode().splitlines())
    need(all(p.startswith(C) or p=="docs/morphospace-q1.md" for p in paths),"scope")
    need(blob(REG,"docs/morphospace-q1.md")==blob(pin,"docs/morphospace-q1.md"),"thresholds")
    out=dict(registered=REG,pin=pin)
    if C+"FREEZE.md" not in paths:
        return dict(out,status="insufficient")
    revs=git("log","--diff-filter=A","--format=%H",pin,"--",C+"FREEZE.md").decode().splitlines()
    need(len(revs)==1,"freeze count")
    rev=revs[0]
    need(blob(pin,C+"FREEZE.md")==blob(rev,C+"FREEZE.md"),"freeze changed")
    code="c4a231fd6f940b8644b3bbc8493716ec40d8b611"
    need(git("rev-parse",rev+"^").decode().strip()==code,"candidate pin")
    need(git("diff","--name-only",code,rev).decode().splitlines()==[C+"FREEZE.md"],"not separate")
    doc=blob(rev,C+"FREEZE.md").decode()
    need(all(s in doc for s in (code,REG,BASE,R4,R41,SDK)),"source")
    for f in ("analytic.py","assemble.py","compare.py","measure.py","pins.json","run.sh"):
        need(C+f+" "+sha(blob(rev,C+f)) in doc,"driver")
    old=sources()
    patches=json.loads(blob(rev,C+"pins.json"))
    need(set(patches)=={M+n+".py" for n in ("field","union","contacts")},"R4.2 modules")
    for f,(s,h) in patches.items():
        need(f+" "+s+" "+h in doc and f in old and sha(blob(s,f))==h,"source drift")
    return dict(out,status="frozen",freeze=rev,patches=patches)


def decide(parts,total):
    need(len(parts)==total and total>0,"partial proof")
    need(set(parts)<={"gap","tangent","overlap","unknown"},"unsupported")
    return next(x for x in ("overlap","unknown","tangent","gap") if x in parts)


def cylinder(a,b):
    # Exact parallel circular cylinders: x, y, z_low, z_high, radius.
    x,y,z,t,r=map(Q,a)
    u,v,w,h,s=map(Q,b)
    need(z<t and w<h and min(r,s)>0,"cylinder")
    axial=min(t,h)-max(z,w)
    radial=(r+s)**2-(u-x)**2-(v-y)**2
    sign=min(axial,radial)
    return "overlap" if sign>0 else "tangent" if sign==0 else "gap"


def admit(kind):
    return kind=="overlap"


def rejected(fn,*args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("corruption accepted")


def synthetic():
    a=(0,0,0,1,.5)
    for offset,want in [(math.nextafter(1.,0.),"overlap"),(1.,"tangent"),(math.nextafter(1.,2.),"gap")]:
        for other in ((offset,0,0,1,.5),(0,0,offset,2,.5)):
            need(cylinder(a,other)==want,"exact boundary")
    for kinds,want in [(("gap","gap"),"gap"),(("tangent","gap"),"tangent"),
                       (("unknown","gap"),"unknown"),(("unknown","tangent"),"unknown"),
                       (("overlap","unknown"),"overlap")]:
        need(decide(kinds,2)==want and admit(want)==("overlap" in kinds),"logic")
    rejected(decide,["gap"],2)
    rejected(decide,["zero"],1)
    for change in ("plan","duplicate","missing","witness"):
        rows=baseline()
        links=rows[0]["links"]
        if change=="plan":
            rows[0]["result"]["plan"]="0"*64
        elif change=="duplicate":
            links.append(links[0])
        elif change=="missing":
            links.pop()
        else:
            links[0]["witness"]="0"*64
        rejected(archive,rows)
    return dict(analytic=6,logic=5,corruptions=6)


if __name__=="__main__":
    print(json.dumps({"synthetic":synthetic,"control":lambda:archive(baseline()),"freeze":freeze}[sys.argv[1]](*sys.argv[2:]),
                     sort_keys=True,indent=2))
