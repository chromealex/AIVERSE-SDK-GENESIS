"""Synthetic straight and three-arm junction. No reference inputs."""
import adapter
from morphospace import traits, q1

v=traits.validate({k:s["default"] for k,s in traits.FIELDS.items()})
def part(name,parent,a,b):
    return dict(id=name,parent=parent,role="body",cover=v["cover"],color=[.5]*3+[1.],
                points=[a,b],radii=[[.173,.173]]*2)

p=[0.,0.,0.]
base=part("p",None,[0.,-1.,0.],p)
for parts in ([base],[base,part("q","p",p,[1.,0.,0.]),part("r","p",p,[0.,1.,0.])]):
    plan=dict(parts=parts)
    sig=q1.digest(plan)
    stats={}
    try:
        raw,audit,result=adapter.export_active(v,42,plan,stats=stats)
    except ValueError as exc:
        print(len(parts),"refusal",stats.get("stage"),str(exc)[:65])
    else:
        print(len(parts),"exported",result["accepted"],result["scheduled"],len(result["planes"]),
              result.get("error","pass"))
        assert result==adapter.inspect(raw,plan,audit)
    assert q1.digest(plan)==sig
