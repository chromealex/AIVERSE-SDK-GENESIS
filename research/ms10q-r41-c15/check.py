"""Independent R4.1 controls, all lengths in metres."""
from itertools import combinations, product
from math import hypot, isfinite
from morphospace.q1 import require


def part(i, x, z, length=.25, radius=.125):
    return dict(id=f"a{i}", parent="a0" if i else None,
                points=[[x,-length/2,z],[x,length/2,z]],
                radii=[[radius,radius]]*2, color=[.45,.55,.65,1.],
                role="neck" if i else "body", sharpEdges=[], cover="smooth")


def reject(call, reason):
    try:
        call()
    except ValueError as exc:
        require(reason in str(exc), "unrelated refusal "+str(exc))
        return
    raise AssertionError("missed "+reason)


def witness(r, primitives, owners, result):
    point = result["point"]
    require(len(point)==3 and all(map(isfinite,point)), "point")
    indices = result["indices"]
    require(len(indices)==len(result["values"])==len(owners), "arity")
    for owner,i,value in zip(owners,indices,result["values"]):
        require(type(i) is int and 0<=i<len(primitives), "index")
        p = primitives[i]
        require(p["owner"]==owner and all(a<x<b for a,x,b in
                zip(p["lo"],point,p["hi"])), "support")
        require(isfinite(value) and value==r.field.distance(p,point)<0, "distance")


def contact(r):
    for x,z,kind in ((.5,0.,"gap"),(.21875,.21875,"unknown"),
                     (.25,0.,"unknown"),(.1875,0.,"overlap")):
        plan = dict(parts=[part(0,0.,0.),part(1,x,z)])
        primitives = r.field.prepare(plan)
        classify = r.contacts.prepare(primitives)
        for owners in (("a0","a1"),("a1","a0")):
            proof = classify(owners)
            require(proof["kind"]==kind and proof==classify(owners),"pair")
            if kind=="overlap":
                witness(r,primitives,owners,proof)
            else:
                require(all(proof[k] is None for k in ("point","indices","values")),
                        "spurious witness")
        if kind!="overlap":
            stats = {}
            reject(lambda:r.build(plan,stats=stats),"contact "+kind)
            require(stats["stage"]=="contacts","late refusal")
        else:
            r.union.checked(plan,primitives)

    # Equal radius 32/256. Half base 30/256, height 52/256.
    # Acute triangle, every side below 64/256, circumradius above 32/256.
    a,h = 30/256,52/256
    require(hypot(a,h)<.25 and (a*a+h*h)/(2*h)>.125, "fixture")
    parts = [part(0,-a,0.),part(1,a,0.),part(2,0.,h)]
    primitives = r.field.prepare(dict(parts=parts))
    classify = r.contacts.prepare(primitives)
    owners = tuple(p["id"] for p in parts)
    for pair in combinations(owners,2):
        proof = classify(pair)
        require(proof["kind"]=="overlap","pairwise positive")
        witness(r,primitives,pair,proof)
    require(classify(owners)["kind"]=="unknown","fabricated triple")
    print("contact: 4 pairs in both directions, 3 pairwise overlaps, no triple")


def short(r):
    p = part(0,0.,0.,length=1/16,radius=1/32)
    plan = dict(parts=[p])
    primitives = r.field.prepare(plan)
    sample = r.union.prepare(primitives)
    values = tuple(sample(x)[0] for x in product((-.5,.5),repeat=3))
    require(min(values)>0>sample((0.,)*3)[0],"short fixture")
    rule = r.refine.prepare(primitives,r.config(primitives))
    require(rule((0.,)*3,1.,values)=="split","short pruning")
    out = r.build(plan)
    require(set(out["faceParts"])=={"a0"},"short owner")
    print("short retained",len(out["faceParts"]),"faces")


def boundary(r):
    # Closed oriented octahedron. Alternating quadrants meet at both poles.
    points = [(1,0,0),(0,1,0),(-1,0,0),(0,-1,0),(0,0,1),(0,0,-1)]
    faces = [(4,i,(i+1)%4) for i in range(4)]+[(5,(i+1)%4,i) for i in range(4)]
    plan = dict(parts=[part(0,0.,0.),part(1,0.,0.,length=1/16,radius=1/32)])
    for order in (faces,faces[::-1]):
        raw = dict(positions=points,indices=[x for f in order for x in f])
        def assign(test):
            return r.attribution.assign(plan,raw,lambda p:(0.,"a1" if test(*p) else "a0"))
        ok = assign(lambda x,y,z:z>0)
        require(len(ok["attachments"])==1 and
                len(ok["attachments"][0]["boundary"])==4,"simple loop")
        reject(lambda:assign(lambda x,y,z:x*y>0),"branching boundary")
        reject(lambda:assign(lambda x,y,z:False),"swallowed source")
    print("closed shell: simple loop, branch, missing short owner in two orders")


def run(r4):
    contact(r4)
    short(r4)
    boundary(r4)
