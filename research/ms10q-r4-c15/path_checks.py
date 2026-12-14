"""Exercise the pinned authoring route and the independent Q1 readers."""
from math import hypot, nan
from unittest.mock import patch

import morphospace_geometry as geometry
import morphospace_smooth as smooth
from morphospace import mesh, q1
from morphospace.q1 import require
from controls import thin, gap, sphere
from owners import package, extract


def pipeline(rejected):
    plan = thin()
    stats = {}
    out = package.build(plan, stats=stats)
    require(set(out["faceParts"]) == {"a0"} and stats["stage"] == "surface",
            "lost thin segment")
    require(q1.digest(out) == q1.digest(package.build(thin())), "repeat")
    print("C23 thin welded twice", stats["vertices"], stats["triangles"])
    rejected("missing direct attachment", package.build, gap())

    # Fault injection after sampling. Keep the left component closed, compact
    # indices so a dangling vertex cannot explain the expected attribution error.
    original = extract.extract

    def drop(*args):
        raw = original(*args)
        points = raw["positions"]
        keep = {i:j for j,i in enumerate(i for i,p in enumerate(points) if p[0]<0)}
        require(0 < len(keep) < len(points), "fault not injected")
        return dict(positions=[points[i] for i in keep],
                    indices=[keep[i] for i in raw["indices"] if i in keep])

    with patch.object(extract, "extract", drop):
        rejected("swallowed source", package.build, gap())
    print("C23 refused disconnected attachment and lost owner separately")


def transition(rejected):
    raw = extract.extract(*sphere())
    p, idx = raw["positions"], raw["indices"]
    n = list(mesh.angle_normals(p, idx))
    f = list(zip(*[iter(idx)]*3))
    labels = range(len(f))
    require(geometry.surface(p,n,f,labels) == 1, "sphere")
    report = smooth.measure(p,n,f)
    require(not report["bad_normals"] and not report["bad_lengths"], "baseline")
    at = next(i for i,t in enumerate(f) if min(p[v][0] for v in t)<0<max(p[v][0] for v in t))
    rejected("open edge", geometry.surface, p,n,f[:at]+f[at+1:],labels)
    inv = [(c,b,a) for a,b,c in f]
    inward = mesh.angle_normals(p,[v for t in inv for v in t])
    rejected("inward or flat shell", geometry.surface, p,inward,inv,labels)
    i = f[at][0]

    def change(vec):
        return n[:i]+[vec]+n[i+1:]

    rejected("invalid xyz", smooth.measure,p,change((nan,0.,0.)),f)
    zero = smooth.measure(p,change((0.,)*3),f)
    require(not zero["ok"] and zero["bad_lengths"] == 1 and
            "normal_length" in zero["errors"], "zero length")
    rejected("vertex normal",geometry.surface,p,change(tuple(-x for x in n[i])),f,labels)
    x,y,z = n[i]
    tilted = (x-.25*y,y+.25*x,z) if abs(z)<.8 else (x,y-.25*z,z+.25*y)
    tilted = tuple(a/hypot(*tilted) for a in tilted)
    errors = set(smooth.measure(p,change(tilted),f)["errors"])
    require(errors-set(report["errors"]) == {"fan_normal"}, "angle guard")
    errors = set(smooth.measure(p,change(tuple(2*a for a in n[i])),f)["errors"])
    require(errors-set(report["errors"]) == {"normal_length"}, "length guard")
    print("2:1 sphere",len(p),len(f),"initial smoothness",report["errors"],
          "crack, inversion, 5 normal faults detected")


def serialized(rejected):
    from struct import unpack_from
    vector = dict(version="morphospace/1",plant=0,cover="smooth")
    raw, audit = package.export_active(vector,0,thin())
    geometry.validate(raw)
    require(set(audit["faceParts"]) == {"a0"}, "export attribution")
    doc, _ = geometry.decode(raw)
    index = doc["meshes"][0]["primitives"][0]["attributes"]["NORMAL"]
    accessor = doc["accessors"][index]
    view = doc["bufferViews"][accessor["bufferView"]]
    require(accessor["componentType"] == 5126 and accessor["type"] == "VEC3",
            "expected three floats")
    start = 28 + unpack_from("<I",raw,12)[0]
    offset = start + view.get("byteOffset",0) + accessor.get("byteOffset",0)
    broken = raw[:offset] + bytes(12) + raw[offset+12:]
    rejected("normal length",geometry.validate,broken)
    print("C23 synthetic GLB",len(raw),"bytes, geometry valid, zero normal refused")
