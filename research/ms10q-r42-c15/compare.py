"""Isolated paired runs. Individual records stay in process memory."""
from collections import Counter
from math import isfinite
import os
import multiprocessing as mp
import sys

from morphospace import q1
from morphospace.q1 import require
from pinned import control, install, load, overlay

REV = "a671a602201e57dca8bfc03adfbf071d0acd683f"
ROOT = "research/ms10q-r42-c23/"


def candidate(data):
    require(REV is not None, "no candidate freeze")
    replacements = overlay(REV,ROOT)
    require(set(replacements)=={"morphospace/r4/"+s+".py" for s in
                               ("contacts","field","union")},"replacement roster")
    return data | replacements


def trial_module(data):
    for name in ("morphospace_boundary","morphospace_sections_s11","trial"):
        path, = [k for k in data if k.endswith("/"+name+".py")]
        mod = load(name,path,data[path])
    return mod


def child(current):
    data = control()
    if current:
        data = candidate(data)
    r = install(data)
    trial = trial_module(data)
    jobs = list(trial.cases())
    require(len(jobs)==6,"job count")
    rows,stops = [],[]
    for job in jobs:
        body = job[2]
        prim = r.field.prepare(body)
        pairs = [(p["parent"],p["id"]) for p in body["parts"] if p["parent"] is not None]
        records = r.union.diagnose(body,prim)
        for pair,row in zip(pairs,records,strict=True):
            require(pair==tuple(row["owners"]),"missing pair")
            kind = row["kind"]
            require(kind in ("gap","tangent","overlap","unknown"),"invalid certificate")
            if current:
                proof = row["proof"]
                require(0<=proof["nodes"]<=16384 and 0<=proof["depth"]<=48,
                        "budget outside contract")
            if kind=="overlap":
                for expected,i,d in zip(pair,row["indices"],row["values"],strict=True):
                    p = row["point"]
                    require(type(i) is int and 0<=i<len(prim) and prim[i]["owner"]==expected
                            and isfinite(d) and d==r.field.distance(prim[i],p)<0,"point")
                    if current:
                        w = r.field.witness(prim[i],p)
                        require(w["kind"]=="inside" and w["upper"]<0,"uncertified sign")
            else:
                require(all(row[k] is None for k in ("point","indices","values")),
                        "spurious witness")
        rows.append((q1.digest((body,pairs)),records))
    for job,(_,records) in zip(jobs,rows,strict=True):
        result = trial.measure(*job)
        first = next((rec["kind"] for rec in records if rec["kind"]!="overlap"),None)
        if first:
            require(result["stage"]=="contacts" and
                    result["reason"]==("other refusal" if first=="tangent" else "contact "+first),
                    "wrong first stop")
        stops.append(result)
    return rows,stops


def isolated(sender,current,rev):
    global REV
    REV = rev
    try:
        sender.send(child(current))
    finally:
        sender.close()


def replay():
    if sys.version_info[:3]!=(3,10,22) or not __debug__:
        raise RuntimeError("requires Python 3.10.22 with assertions")
    def run(mode,seed):
        os.environ["PYTHONHASHSEED"] = seed
        ctx = mp.get_context("spawn")
        rx,tx = ctx.Pipe(duplex=False)
        worker = ctx.Process(target=isolated,args=(tx,mode=="candidate",REV))
        worker.start()
        tx.close()
        try:
            records = rx.recv()
        finally:
            rx.close()
            worker.join()
        require(worker.exitcode==0,"worker failed")
        print(mode,seed,"checked",flush=True)
        return records
    old = run("control","1")
    new = run("candidate","1")
    require(old==run("control","2"),"control replay differs")
    require(new==run("candidate","2"),"replay differs")
    kinds,changes,reasons = Counter(),Counter(),Counter()
    prior_unknown = Counter()
    for (a,prior),(b,now) in zip(old[0],new[0],strict=True):
        require(a==b,"changed inputs")
        for before,after in zip(prior,now,strict=True):
            require(before["owners"]==after["owners"],"pair order")
            kinds[before["kind"]] += 1
            changes[before["kind"],after["kind"]] += 1
            reasons[after["proof"]["reason"]] += 1
            if before["kind"]=="unknown":
                prior_unknown[after["kind"],after["proof"]["reason"]] += 1
    require(kinds=={"overlap":100,"unknown":9},"control mismatch")
    print("R4.1 to R4.2",dict(changes),"proofs",dict(reasons))
    print("prior unknown",dict(prior_unknown))
    for label,(_,stops) in (("R4.1",old),("R4.2",new)):
        print(label,"stops",dict(Counter((s["stage"],s.get("reason","")) for s in stops)),
              "strict",sum(all(s.get(k) is True for k in
                  ("cap","geometry","materials","detail","smooth","s11","joint"))
                   for s in stops))
    print("exact replay matched, prior positives lost",100-changes["overlap","overlap"])


if __name__=="__main__":
    require(REV is not None,"no freeze")
    replay()
