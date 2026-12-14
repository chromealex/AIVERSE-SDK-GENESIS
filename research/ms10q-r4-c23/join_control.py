"""Supplementary synthetic overlapping pair, after freeze."""
from morphospace import traits, r4
from gates import CONTROL

v = traits.validate(CONTROL)
p = dict(id="x",parent=None,role="body",cover=v["cover"],color=[.2,.3,.4,1.],
         points=[[0.,0.,0.],[0.,0.,.72]],radii=[[.16,.16]]*2)
plan = dict(parts=[p,dict(p,id="y",parent="x",points=[[0.,0.,.48],[0.,0.,1.2]])])
s = {}
try:
    r4.export_active(v,42,plan,stats=s)
except ValueError as exc:
    assert s["stage"] == "attribution" and str(exc) == "R4 attribution: branching boundary"
    print("Reproduced branching boundary refusal")
else:
    raise AssertionError("frozen failure changed")
