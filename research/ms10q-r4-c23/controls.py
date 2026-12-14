"""Only analytic and synthetic inputs. No reference roster required."""
from math import nextafter, inf, isclose
import json

from gates import CONTROL, geometry, materials, textures
from morphospace import traits, q1
from morphospace.r4 import (config, lattice, field, union, _start,
                            export_active, refine, attribution)


def refuse(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("missing refusal")


v = traits.validate(CONTROL)


def cylinder(r=.16):
    return dict(parts=[dict(id="x", parent=None, role="body", cover=v["cover"],
                            color=[.2,.3,.4,1.], points=[[0.,0.,0.],[0.,0.,.72]],
                            radii=[[r,r],[r,r]])])


for bad in ({}, {"parts":[]}, cylinder(float("nan")), cylinder(nextafter(1e-5,0))):
    refuse(_start, bad, None, {})
for good in (1e-5,nextafter(1e-5,inf)):
    _start(cylinder(good), {"x":"one"}, {})
plan = cylinder()
refuse(_start, plan, {"y":"one"}, {})
prims = field.prepare(plan)
cfg = config(prims)
sample = union.prepare(prims)
for x, d in ((0,-.16),(.16,0),(.20,.04)):
    actual, owner = sample((x,0.,.36))
    assert owner == "x" and isclose(actual,d,abs_tol=1e-15)
stats = {}
value = lattice(dict(cfg,max_samples=1), sample, stats)
assert value(0,0,0) == value(0,0,0) > 0 and stats["samples"] == 1
refuse(value, 1,0,0)
refuse(value, -1,0,0)
refuse(lattice(cfg,lambda p:(-1,"x"),{}),0,0,0)
small = field.prepare(cylinder(.004))
decision = refine.prepare(prims+small,cfg)
assert decision((0.,0.,.36),.002,(1.,)*8) == "split"
assert decision((.09,0.,.36),.002,(-1.,)*8) == "leaf"
assert decision((0.,0.,.36),.001,(-1.,)*8) == "split"  # outward padding reduces the curvature bound
assert decision((0.,0.,.36),.0005,(-1.,)*8) == "leaf"
refuse(attribution.assign, plan, dict(positions=[[0,0,0],[1,0,0],[0,1,0]],
                                     indices=[0,1,2]), sample)
before = q1.digest(plan)
stats = {}
raw, audit = export_active(v,42,plan,stats=stats)
assert q1.digest(plan) == before == audit["planSha256"]
assert set(audit["faceParts"]) == {"x"} and raw[:4] == b"glTF"
geometry.validate(raw)
materials.validate(raw,plan,audit,expected=materials.expectations(plan,42,textures.build))
print(json.dumps(dict(stats=stats,sha256=audit["sha256"],audit=q1.digest(audit)),sort_keys=True))
joined = cylinder()
child = dict(joined["parts"][0], id="y", parent="x",
             points=[[0.,0.,.48],[0.,0.,1.2]])
joined["parts"].append(child)
union.checked(joined, field.prepare(joined))
child["points"] = [[0.,0.,.95],[0.,0.,1.67]]
refuse(union.checked, joined, field.prepare(joined))
