"""Run one packaged plugin per stream. Verify rows with pinned C13 and compare bytes."""
import csv
import gzip
import hashlib
import json
import subprocess
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent/"readers"))
from audit import check

HERE=Path(__file__).resolve().parent
BASE=json.loads((HERE.parents[1]/"docs/core21/input.json").read_text())
ARMS="baseline metabolism competition reproduction lifecycle environment joint".split()

def need(value, message):
    if not value:
        raise ValueError(message)

def requests(long):
    for arm in (["baseline","joint"] if long else ARMS):
        for i in range(4):
            w=16384 if long else 2048
            yield dict(BASE,pairId=f"v19p{i:02}",variant=arm,windows=w,solar_J=40*w)

def capture(source,c,out=None):
    raw=hashlib.sha256()
    final={}
    def lines():
        nonlocal final
        for i in range(c["windows"]+1):
            line=source.readline()
            need(line,("missing",c["variant"],c["pairId"],i))
            if out is not None:
                out.write(line)
            raw.update(line)
            if i==c["windows"]:
                final=json.loads(line)
            yield line
    row=check(lines(),c["pairId"],c["variant"],c["windows"])
    need(row["audit"]=="pass" and row["sha256"]==raw.hexdigest(),"audit")
    need(final["massResidual_mg"]==final["energyResidual_J"]==0 and
         final["firstExtinct"]==(row["emptyAt"] or 0) and
         final["chemicalRemaining_J"]==row["chemicalRemaining_J"] and
         final["solarRemaining_J"]==0,"final")
    row["coexist"]=row.pop("coexist")
    return row

def run(b,mode,archive,long,reference=None):
    result=[]
    for c in requests(long):
        with subprocess.Popen([b/f"core21_{mode}","-"],stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as proc:
            proc.stdin.write((json.dumps(c)+"\n").encode())
            proc.stdin.close()
            try:
                if reference is None:
                    r=capture(proc.stdout,c,archive)
                else:
                    # Second numeric build must match the complete verified byte stream.
                    r=reference[len(result)]
                    h=hashlib.sha256()
                    for i in range(c["windows"]+1):
                        line=proc.stdout.readline()
                        need(line,("replay",i))
                        h.update(line)
                    need(h.hexdigest()==r["sha256"],"numeric mismatch")
                need(not proc.stdout.readline() and proc.wait()==0,"plugin exit")
            except BaseException:
                proc.terminate()
                raise
            result.append(r)
        if len(result)%4==0:
            print("verified",mode,c["variant"],c["windows"],flush=True)
    return result

def helpers(b):
    def one(mode,**args):
        return subprocess.check_output([b/f"core21_{mode}","-"],
            input=(json.dumps(dict(BASE,windows=96)|args)+"\n").encode())
    def normal(raw):
        for line in raw.splitlines():
            r=json.loads(line)
            del r["runId"],r["step_s"]
            yield r
    for m in (0,1):
        need(one(m,windows=16)==(HERE/"results/first.jsonl").read_bytes(),"early")
        for arm in ARMS:
            a=one(m,variant=arm)
            need(a==one(m,variant=arm),"repeat")
            need(list(normal(a))==list(normal(one(m,variant=arm,step_s=450))),"partition")
        zero=list(normal(one(m,solar_J=0,chemical_J=0)))
        need(zero[-1]["firstExtinct"]>0 and all(not x["closing"]
             for x in zero[zero[-1]["firstExtinct"]-1:-1]),"unfunded")
        full=list(normal(one(m,capacity=2,variant="baseline",windows=1)))
        need(full[-1]["births"]==0,"occupied")
        print("replay, split, empty, occupied",m,zero[-1]["firstExtinct"],flush=True)

def main(b,kind,read):
    long=kind=="long"
    name="long" if long else "journal"
    target=name+".jsonl.gz"
    if read:
        with gzip.open(HERE/"results"/target,"rb") as f:
            rows=[capture(f,c) for c in requests(long)]
            need(not f.readline(),"trailing rows")
    else:
        if not long:
            helpers(b)
        with (b/target).open("wb") as file, gzip.GzipFile(
                filename="",fileobj=file,mode="wb",mtime=0,compresslevel=5) as out:
            rows=run(b,0,out,long)
        run(b,1,None,long,rows)
    with (b/(name+".csv")).open("w") as f:
        writer=csv.DictWriter(f,fieldnames=rows[0],lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    print("verified",name,len(rows),sum(r["windows"] for r in rows),"windows",flush=True)

if __name__=="__main__":
    main(Path(sys.argv[1]),sys.argv[2],"--readback" in sys.argv)
