"""Synthetic closed junction only. Run against pinned peer modules."""
from copy import deepcopy
from math import isfinite
from morphospace import glb, materials, mesh, rig as base
from morphospace.r4 import attribution, rig, uv
from morphospace_geometry import decode


def part(name, parent, x, end):
    return dict(id=name, parent=parent, points=[(x,0,0),(end,0,0)],
                radii=[(.3,.3)]*2, color=[1,1,1,1])


def refuse(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("accepted invalid input")


def fixture():
    # Closed octahedron. The second chain extends near the left pole,
    # closer than its actual owner. Centroid classification is analytic.
    plan = dict(parts=[part("a", None, -.7, .4), part("b", "a", -.95, .9)])
    points = [(0,1,0),(0,0,1),(0,-1,0),(0,0,-1),(-1,0,0),(1,0,0)]
    ids = []
    for i in range(4):
        j = (i+1)%4
        ids.extend((4,j,i,5,i,j))
    raw = attribution.assign(plan, dict(positions=points, indices=ids),
                             lambda p: (0., "a" if p[0]<0 else "b"))
    return plan, uv.build(plan, mesh.finish(plan, raw))


def inspect(data, surface, skin):
    doc, read = decode(data)
    attrs = doc["meshes"][0]["primitives"][0]["attributes"]
    pos = read(attrs["POSITION"], "VEC3")
    js = read(attrs["JOINTS_0"], "VEC4", (5123,))
    ws = read(attrs["WEIGHTS_0"], "VEC4")
    palette = doc["skins"][0]
    matrices = read(palette["inverseBindMatrices"], "MAT4")
    nodes = doc["nodes"]
    parents = {c:i for i,n in enumerate(nodes) for c in n.get("children", [])}
    world = {}
    for i, node in enumerate(palette["joints"]):
        parent = parents.get(node)
        origin = world[parent] if parent is not None else (0.,)*3
        world[node] = base._f32([x+y for x,y in zip(origin,base._f32(nodes[node]["translation"]))])
        assert matrices[i] == tuple(skin["bones"][i]["inverseBind"])
    error = 0.
    owners = {}
    for corner, index in enumerate(surface["indices"]):
        source = surface["source_indices"][index]
        owners.setdefault(source,set()).add(surface["faceParts"][corner//3])
    moved = []
    for i, (p, j, w, source) in enumerate(zip(pos, js, ws, surface["source_indices"], strict=True)):
        assert j == js[source] == tuple(skin["joints"][i])
        assert w == ws[source] == tuple(skin["weights"][i])
        assert all(0 <= k < len(matrices) for k in j)
        assert sum(w) == 1 and all(isfinite(x) and x >= 0 for x in w)
        active = [k for k,x in zip(j,w) if x]
        assert len(set(active)) == len(active)
        share = sum(x for k,x in zip(j,w) if k >= 2)
        assert share == (float("b" in owners[source])/len(owners[source]))
        for axis in range(3):
            value = sum(x*(p[axis]+matrices[k][12+axis]+world[palette["joints"][k]][axis])
                        for k,x in zip(j,w))
            error = max(error, abs(value-p[axis]))
        moved.append(p[0]+sum(k*x/16 for k,x in zip(j,w)))
        assert moved[i] == moved[source]
    assert error <= 2e-6
    return error


def main():
    if not __debug__:
        raise RuntimeError("enable assertions")
    plan, s = fixture()
    before = deepcopy((plan,s))
    skin = rig.build(plan,s)
    assert before == (plan,s) and skin == rig.build(plan,s)
    assert skin["bones"] == base._skeleton(plan["parts"])[0]
    copies = uv.check_skin(s,skin)
    assert copies > 0
    rev = list(reversed(s["faceParts"]))
    ids = [v for i in reversed(range(len(rev))) for v in s["indices"][3*i:3*i+3]]
    assert rig.build(plan,dict(s, faceParts=rev, face_parts=rev, indices=ids)) == skin
    pbr = dict(materials=[materials._material("smooth", 1, True)], faceMaterials=[0]*8)
    data = glb.export(s,skin,pbr)
    assert data == glb.export(s,rig.build(plan,s),pbr)
    error = inspect(data,s,skin)
    for field, value in (("source_indices",1),("indices",-1),("indices",False),
                         ("faceParts","unknown"),("positions",(float("nan"),0,0))):
        bad = deepcopy(s)
        bad[field][0] = value
        refuse(rig.build,plan,bad)
    bad = deepcopy(s)
    bad["joins"][0]["loop"].reverse()
    refuse(rig.build,plan,bad)
    refuse(rig.build,plan,dict(s,joins=[]))
    by = {}
    base._skeleton([part(str(i),None,-1,1) for i in range(5)],by)
    trees = list(map(base._tree,by.values()))
    for n in (3,4):
        j,w = rig._junction((0,0,0),trees[:n])
        assert j[:n] == list(range(1,2*n+1,2)) and sum(w) == 1 and min(w[:n]) > 0
    refuse(rig._junction,(0,0,0),trees)
    print("vertices",len(s["positions"]),"copies",copies,"boundary",4,
          "bind_max_m",error,"refusals",8,"bytes",len(data))


if __name__ == "__main__":
    main()
    from morphospace import r4
    plan = dict(parts=[part("a", None, -.7, 0), part("b", "a", 0, .7)])
    stats = {}
    try:
        r4.build(plan, stats=stats)
    except ValueError as exc:
        assert stats["stage"] == "extract" and str(exc) == "empty or coincident dual vertices"
        print("axial SDF refused at extraction:", str(exc))
    else:
        raise AssertionError("pinned extraction outcome changed")

    # Separate diagnostic added after the axial refusal. Keep that failure.
    plan = dict(parts=[part("a", None, -.7, 0), part("b", "a", 0, .7)])
    plan["parts"][1]["points"][1] = (.7,.21,.17)
    plan["parts"][1]["radii"] = [(.24,.24)]*2
    welded = r4.build(plan, stats=stats)
    s = uv.build(plan, welded)
    skin = rig.build(plan, s)
    copies = uv.check_skin(s, skin)
    boundary = sum(len(link["loop"]) for link in welded["joins"])
    assert boundary and copies
    pbr = dict(materials=[materials._material("smooth", 1, True)],
               faceMaterials=[0]*len(s["faceParts"]))
    data = glb.export(s, skin, pbr)
    print("SDF",stats["vertices"],stats["triangles"],"copies",copies,
          "boundary",boundary,"bind_max_m",inspect(data,s,skin),"bytes",len(data))
