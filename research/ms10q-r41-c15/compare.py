"""Independent edge-by-edge comparison with the registered C23 trial driver."""
from collections import Counter
import hashlib
import json
from pathlib import Path
import runpy

from morphospace.q1 import require

ROOT = "research/ms10q-r41-c23/"


def overlay(f, r, rev):
    manifest = f.read(ROOT+"FREEZE.md",rev).decode()
    data = f.read(ROOT+"pins.json",rev)
    require(hashlib.sha256(data).hexdigest() in manifest,"candidate pins")
    pins = json.loads(data)
    names = ("contacts","union","refine","extract","attribution")
    require(len(pins)==len(names),"patch count")
    for name in names:
        path = "morphospace/r4/"+name+".py"
        owner, sha = pins[path]
        data = f.read(path,owner)
        require(hashlib.sha256(data).hexdigest()==sha,"owner digest")
        setattr(r,name,f.load("morphospace.r4."+name,compile(data,path,"exec")))


def compare(f,r,control):
    tests = runpy.run_path(str(Path(__file__).with_name("check.py")))
    pins = json.loads(f.read(f.ROOT+"pins.json"))
    for name in ("morphospace_boundary","morphospace_sections_s11"):
        path = next(p for p in pins if p.endswith("/"+name+".py"))
        f.load(name,f.source(path,pins[path][0]))
    trial = f.load("trial",f.source(f.ROOT+"trial.py"))
    jobs = list(trial.cases())
    require(len(jobs)==6,"job count")
    edges, stops = Counter(), Counter()
    evidence = []
    for job in jobs:
        body = job[2]
        prim = r.field.prepare(body)
        old = control.prepare(prim,r.field.distance)
        new = r.contacts.prepare(prim,r.field.distance)
        pairs = [(p["parent"],p["id"]) for p in body["parts"] if p["parent"] is not None]
        records = r.union.diagnose(body,prim)
        for pair,row in zip(pairs,records,strict=True):
            before, after = old(pair), new(pair)
            require(tuple(row["owners"])==pair and all(row[k]==after[k] for k in after),
                    "contact wiring")
            edges[before["kind"],after["kind"]] += 1
            if before["kind"]=="overlap":
                require(before==after,"lost or replaced witness")
            if after["kind"]=="overlap":
                tests["witness"](r,prim,pair,after)
            else:
                require(after["kind"]=="unknown" and all(after[k] is None
                        for k in ("values","indices","point")),"negative evidence")
        result = trial.measure(*job)
        stops[result["stage"],result.get("reason","")] += 1
        evidence.append((records,result))
    require(sum(edges.values())==109 and edges["overlap","overlap"]==92 and
            sum(n for (k,_),n in edges.items() if k=="unknown")==17,"R4 edge roster")
    # Only the parent process receives the replay digest.
    print(json.dumps({"edges":sorted(edges.items()),"stages":sorted(stops.items()),
                      "accepted":sum(all(row.get(k) is True for k in
                          ("cap","geometry","materials","detail","smooth","s11","joint"))
                          for _,row in evidence),"digest":f.m.q1.digest(evidence)}))
