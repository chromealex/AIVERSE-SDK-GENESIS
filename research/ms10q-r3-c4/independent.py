"""Check C15 point cases with C24 exact signed plane distances."""
from probes import cases, variants, P, FRAME
from cuts import diagnose
from morphospace_sections_s11 import _contour

checked=isolated=0
for name,tris,valid in cases():
    if not valid and name!="point":
        continue
    for sample in variants(tris):
        points=sorted(set(p for tri in sample for p in tri))
        faces=[tuple(points.index(p) for p in tri) for tri in sample]
        row=diagnose(points,faces,["owner"]*len(faces),"owner",P,FRAME)
        assert not row["signChanges"] and not row["segmentChanges"]
        assert row["owner"]["components"]=={"around":1}
        count=len(row["owner"]["isolated"])
        assert count==int(not valid)
        try:
            _contour(sample,P,FRAME)
        except ValueError as exc:
            assert count==1 and str(exc)=="isolated plane contact"
        else:
            assert count==0
        checked+=1
        isolated+=count
assert (checked,isolated)==(126,72)
print("exact contact cross-check",checked,isolated)
