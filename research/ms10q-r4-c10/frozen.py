"""C23 frozen panel only, run from SDK root. No candidate selection by outcome."""
from collections import Counter
import gzip
import hashlib
import itertools
import json
from pathlib import Path
import subprocess
import sys

from probe import Source, observe, require
import morphospace as m
from morphospace import q1, relative

FREEZE = "research/ms10q-r4-c23/FREEZE.md"


def _panel():
    refs = [m.read(p) for p in sorted(Path("morphospace/references").glob("*.json"))]
    require(len(refs)==14, "reference inventory")
    pairs = list(itertools.combinations(refs,2))
    base = Path("research/ms10q-r2-c17")
    rows = list(map(json.loads,(base/"mid.jsonl").read_text().splitlines()))
    with gzip.open(base/"audit.jsonl.gz") as stream:
        samples = list(map(json.loads,stream))
    require(len(samples)==12046, "grid")
    for seed in (42,43):
        for i,v in enumerate(refs[:2]):
            body = m.plan(v,seed)
            k = pairs.index((v,refs[i+1]))
            prior, = (r for r in samples if (r["pair"],r["seed"],r["t14"])==(k,seed,0))
            require(q1.digest(body)==prior["sha256"],"endpoint drift")
            yield v,seed,body,None
        emitted = {r["pair"] for r in rows if r["seed"]==seed and r["mode"]==0 and r.get("sha256")}
        i = min(emitted)
        hashes = [r["sha256"] for r in rows if (r["seed"],r["pair"])==(seed,i)]
        require(len(hashes)==2 and len(set(hashes))==1,"paired replay")
        a,b = pairs[i]
        t = 5*10**13
        row = relative.prepare(a,b,seed).at_tick(t)
        require(row==relative.prepare(b,a,seed).at_tick(t),"reflection")
        prior, = (r for r in samples if (r["pair"],r["seed"],r["t14"])==(i,seed,t))
        require(q1.digest(row["plan"])==prior["sha256"],"midpoint plan")
        yield row["vector"],seed,row["plan"],row["slots"]


def run():
    pins = verify_lock()
    sys.meta_path.insert(0,Source(pins))
    counts = Counter()
    for v,seed,body,slots in _panel():
        before = q1.digest(body)
        stats = {}
        counts["requests"] += 1
        try:
            result = observe(v,seed,body,slots,stats)
        except ValueError as exc:
            counts["refusal_"+stats.get("stage","unknown")] += 1
            if str(exc) in ("contact gap","contact unknown","sample budget",
                            "collapsed or folded dual triangle","ambiguous mixed leaf",
                            "R4 max_nodes exceeded","R4 max_leaves exceeded",
                            "empty or coincident dual vertices","leaf budget exceeded"):
                counts[str(exc)] += 1
        else:
            counts.update(result)
            counts["verified"] += 1
        require(before == q1.digest(body),"changed plan")
    print(json.dumps(counts,sort_keys=True))
    return counts["verified"]==6


def verify_lock():
    revision = "35cca8e9a265993a49dbd00c06dfd8561cc1a9f1"
    def get(rev, path):
        return subprocess.check_output(["git","show",rev+":"+path])
    text = get(revision,FREEZE).decode()
    def checked(rev,path):
        blob = get(rev,path)
        require(hashlib.sha256(blob).hexdigest() in text,"unfrozen module")
        return blob
    manifest = json.loads(checked(revision,"research/ms10q-r4-c23/pins.json"))
    checked(revision,"morphospace/r4/__init__.py")
    pins = {"__init__":revision}
    for path,(rev,sha) in manifest.items():
        require(hashlib.sha256(checked(rev,path)).hexdigest()==sha,"digest mismatch")
        if path.startswith("morphospace/r4/"):
            pins[Path(path).stem] = rev
    return pins


if __name__=="__main__":
    sys.exit(0 if run() else 1)
