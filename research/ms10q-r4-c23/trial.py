"""Frozen post-snapshot subset. Never serialize assets or subject identities."""
import gzip
import itertools
import json
from pathlib import Path
import subprocess

from gates import CAPS, geometry, materials, detail, smooth, textures
import morphospace as m
from morphospace import events, relative, q1, r4
import morphospace_sections_s11 as s11


def cases():
    root = Path("research/ms10q-r2-c17")
    files = sorted((Path(m.__file__).parent/"references").glob("*.json"))
    assert {p.stem for p in files} == set(CAPS) and len(files) == 14
    vectors = list(map(m.read, files))
    pairs = list(itertools.combinations(range(len(files)), 2))
    t = events.TICKS//2
    with gzip.open(root/"audit.jsonl.gz") as f:
        audit = {(r["seed"], r["pair"], r["t14"]):r["sha256"]
                 for r in map(json.loads,f)}
    assert len(audit) == 12046
    with (root/"mid.jsonl").open() as f:
        modes = {(r["seed"], r["pair"], r["mode"]):r for r in map(json.loads,f)}
    assert len(modes) == 364
    for seed in (42,43):
        for i in range(2):
            v = vectors[i]
            body = m.plan(v,seed)
            assert q1.digest(body) == audit[seed,pairs.index((i,i+1)),0]
            yield v, seed, body, None, CAPS[files[i].stem]
        k = next(i for i in range(91) if modes[seed,i,0].get("sha256"))
        assert modes[seed,k,0]["sha256"] == modes[seed,k,1]["sha256"]
        i,j = pairs[k]
        a,b = vectors[i],vectors[j]
        row = relative.prepare(a,b,seed).at_tick(t)
        assert row == relative.prepare(b,a,seed).at_tick(t)
        assert q1.digest(row["plan"]) == audit[seed,k,t]
        yield row["vector"], seed, row["plan"], row["slots"], (
            CAPS[files[i].stem] + CAPS[files[j].stem])


def measure(v,seed,body,slots,cap):
    stats = {}
    original = q1.digest(body)
    try:
        data, a = r4.export_active(v,seed,body,slots=slots,stats=stats)
    except ValueError as exc:
        # Keep only known global diagnostics. Never emit a part ID.
        known = ("contact gap","contact unknown","sample budget",
                 "collapsed or folded dual triangle","R4 attribution: foreign contact",
                 "R4 attribution: swallowed source","R4 attribution: missing direct attachment",
                 "ambiguous mixed leaf","R4 max_nodes exceeded","R4 max_leaves exceeded",
                 "R4 depth exhausted","empty or coincident dual vertices",
                 "leaf budget exceeded","maximum depth","depth exhausted",
                 "node budget","leaf budget","depth limit","root contact")
        stats["reason"] = str(exc) if str(exc) in known else "other refusal"
        return stats
    finally:
        assert q1.digest(body) == original == stats["planSha256"]
    expected = materials.expectations(body,seed,textures.build)
    stats.update(sha256=a["sha256"],audit=q1.digest(a),cap=len(a["faceParts"])<=cap)
    for name, run in (
            ("geometry",lambda:geometry.validate(data)),
            ("materials",lambda:materials.validate(data,body,a,expected=expected)),
            ("detail",lambda:detail.validate(data,body,a)),
            ("smooth",lambda:smooth.validate(data,body,a)),
            ("s11",lambda:s11.validate(data,body,a)),
            ("joint",lambda:geometry.validate_q1(data,body,a,cap,expected=expected))):
        try:
            run()
            stats[name] = True
        except ValueError:
            stats[name] = False
    return stats


if __name__ == "__main__":
    path = Path(__file__).parent/"FREEZE.md"
    subprocess.run(["git","cat-file","-e","HEAD:"+str(path.relative_to(Path.cwd()))],check=True)
    jobs = list(cases())
    assert len(jobs)==6
    for job in jobs:
        print(json.dumps(measure(*job),sort_keys=True),flush=True)
