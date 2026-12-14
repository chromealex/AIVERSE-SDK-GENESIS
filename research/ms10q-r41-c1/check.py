"""Only synthetic flat-ended cylinders. Lengths in metres."""
import hashlib
from pathlib import Path
from struct import pack
import legacy
import oldrule
from morphospace.r4 import tree, config, lattice, field, refine, extract

assert hashlib.sha256(Path(legacy.__file__).read_bytes()).hexdigest() == (
    "018a1ee8701fb2027750925d469c129a709c7fc0cb4bdf8c7821ccd01920bc8f")


def controls():
    cfg = dict(depth=1, origin=(0,0,0), step=1, max_nodes=9,
               max_leaves=8, max_samples=27)
    def run(rule, **changes):
        c = dict(cfg, **changes)
        stats, cache = {}, {}
        value = lattice(c, lambda p: (1., None), cache)
        try:
            cells = tree.build(c, value, rule, stats=stats)
        except ValueError as exc:
            assert stats["reason"] == str(exc)
            return stats, cache, None
        return stats, cache, cells

    def uniform(p,s,v):
        return "split" if s > 1 else "leaf"

    stats, cache, cells = run(uniform)
    assert (stats["nodes"], len(cells), cache["samples"]) == (9,8,27)
    assert tree.balance_report(cells,1)["pairs"] == 12
    assert run(lambda *a: "skip")[2] == []
    unique = set()
    for x,y,z,h in [(0,0,0,2)] + cells:
        unique.update((i,j,k) for i in (x,x+h) for j in (y,y+h) for k in (z,z+h))
        if len(unique) == 27:
            last_sample = x,y,z,h
            break
    for kw, stage, reason in [
            (dict(max_nodes=8),"nodes","R4 max_nodes exceeded"),
            (dict(max_samples=26),"sample","sample budget"),
            (dict(max_leaves=7),"leaves","R4 max_leaves exceeded")]:
        stats, cache, cells = run(uniform, **kw)
        assert cells is None and stats["cell"] == (last_sample if stage=="sample" else (1,1,1,1))
        assert (stats["stage"], stats["reason"]) == (stage,reason)
        assert cache["samples"] <= kw.get("max_samples",27)
    for k,n in (("depth",19),("max_nodes",1000001),("max_leaves",250001)):
        assert run(uniform, **{k:n})[0]["stage"] == "config"
    assert run(lambda *a:"split", depth=0)[0]["reason"] == "R4 depth exhausted"
    assert run(lambda *a:None)[0]["stage"] == "decide"

    def tip(p,s,v):
        return "split" if s>1 and all(x-s/2 <= 7 < x+s/2 for x in p) else "leaf"
    c = dict(cfg,depth=4,max_nodes=500,max_leaves=500)
    for build in (tree.build, tree.build_balanced):
        stats = {}
        cells = build(c,lambda *a:1.,tip,stats=stats)
        index = tree.Index(cells,4)
        ratios = []
        for a in cells:
            for i in range(3):
                expected = {b for b in cells if a[i]+a[3] == b[i] and all(
                    max(a[j],b[j]) < min(a[j]+a[3],b[j]+b[3]) for j in range(3) if j!=i)}
                assert set(index.neighbors(a,i,1)) == expected
                for b in expected:
                    assert a in index.neighbors(b,i,-1)
                    ratios.append(max(a[3],b[3])//min(a[3],b[3]))
        report = tree.balance_report(cells,4)
        assert report == tree.balance_report(reversed(cells),4)
        assert report["pairs"] == len(ratios) and report["max_ratio"] == max(ratios)
        assert report["violations"] == sum(x>2 for x in ratios)
        assert bool(report["first"]) == (build is tree.build)
        assert stats["leaves"] == len(cells)
        assert (len(cells),report["violations"]) == ((29,21) if build is tree.build else (92,0))


def cylinder(length,r):
    a,b = (0,0,0),(0,0,length)
    return dict(owner="axis", lo=(-r,-r,-r), hi=(r,r,length+r), radius=r,
                _data=(a,b,(0,0,1),(1,0,0),(0,1,0),0,(r,r),(r,r),length,None,None))


def probe(name,length,r,rule):
    p = cylinder(length,r)
    cfg = config([p])
    def sample(x):
        return field.distance(p,x), "axis"

    def trace(module):
        digest = hashlib.sha256()
        cache = {}
        lookup = lattice(cfg,sample,cache)
        def value(i,j,k):
            digest.update(pack("<III",i,j,k))
            return lookup(i,j,k)
        stats = {}
        decide = rule.prepare([p],cfg)
        cells = module.build(cfg,value,decide,**({"stats":stats} if module is tree else {}))
        return cells,digest.hexdigest(),lookup,stats,cache
    cells,sha,value,stats,cache = trace(tree)
    assert (cells,sha) == trace(legacy)[:2]
    assert stats["stage"]=="done" and stats["reason"] is None
    assert stats["nodes"] <= cfg["max_nodes"] and len(cells)==stats["leaves"]
    report = tree.balance_report(cells,18)
    index = tree.Index(cells,18)
    origin,step = cfg["origin"],cfg["step"]
    for i in range(1,16):
        for x in (0,r/2,-r/2):
            pos = x,0,length*i/16
            assert sample(pos)[0]<0
            c = index.locate(*(int((v-o)/step) for v,o in zip(pos,origin)))
            assert c and c[3]*step <= r/4
            if rule is refine:
                assert c[3]*step <= length/4
    mixed = 0
    for x,y,z,h in cells:
        corners = [value(x+h*(b&1),y+h*((b>>1)&1),z+h*(b>>2)) for b in range(8)]
        mixed += min(corners)<0<=max(corners)
    assert mixed > 0
    saved = cells.copy()
    try:
        raw = extract.extract(cells,cfg,value)
    except ValueError as exc:
        status = str(exc)
    else:
        status = len(raw["indices"])//3
        assert 0 < status <= cfg["max_triangles"]
    assert cells == saved
    print(name,rule.__name__,stats["nodes"],len(cells),mixed,report["max_ratio"],
          report["violations"],cache["samples"],status,sha,
          hashlib.sha256(repr(cells).encode()).hexdigest(),sep=",")


controls()
print("case,rule,nodes,leaves,mixed,max_ratio,violations,samples,triangles_or_error,requests_sha256,leaves_sha256")
for args in (("short",.0625,.125),("long",.5,.125),("thin",.5,.03125)):
    for rule in (oldrule,refine):
        probe(*args,rule)
