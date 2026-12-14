from budget import observed
from morphospace.r4 import contacts, field


def segment(owner, x, minor):
    return dict(id=owner,parent=None if owner=="a" else "a",role="body",
                points=[[x,0.,0.],[x,0.,1.]], radii=[[.125,minor]]*2)


assert __debug__
for x,minor,kind in ((.1,.125,"overlap"),(2.,.125,"gap"),(.25,.125,"tangent"),
                     (.25,.0625,"unknown")):
    p = field.prepare(dict(parts=[segment("a",0.,minor),segment("b",x,minor)]))
    pair = ("a","b")
    row = dict(contacts.prepare(p)(pair), owners=pair)
    result = observed(p,row)
    print(result, flush=True)
    assert result["kind"] == kind
    assert result["admitted"] == (kind=="overlap")
    if kind=="unknown":
        assert result["reason"]=="budget" and result["cell"]==16384
