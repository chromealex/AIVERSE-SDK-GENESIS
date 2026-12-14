"""Bounded deterministic stress tests on synthetic contacts only."""
from controls import cylinder,sample
from morphospace.r4 import field,contacts,union
from proof import verify,interior,need
import control_contacts as old
import math


def count(module,prim):
    visits=[]
    def outside(p,x):
        visits.append(x)
        return 1.
    result=module.prepare(prim,outside)(("a","b"))
    need(result["kind"]=="unknown" and visits[::2]==visits[1::2],"visits")
    return visits[::2]


def main():
    a,b=cylinder("a"),cylinder("b",.25)
    for p in (a,b):
        p["points"].append([p["points"][0][0],0.,2.])
        p["radii"].append([.5,.5])
    many=field.prepare(dict(parts=[a,b]))
    before=count(old,many)
    after=count(contacts,many)
    need(after[:len(before)]==before and len(after)-len(before)==4096,"budget")
    need(count(contacts,many)==after,"schedule")
    # Crossed axes and anisotropy, including planes with nonzero twist.
    checked=0
    for slope in (0.,.125,.75,-.5):
        for radius in (.015625,.125,.25):
            for x in (0.,.125,.375,.5,.75):
                a=cylinder("a",r=(.375,radius),tilt=slope)
                b=cylinder("b",x,r=(.25,radius),tilt=-slope,up=(1.,1.,0.))
                b["parent"]="a"
                plan=dict(parts=[a,b])
                prim,owners,r=sample(a,b)
                c7=union.diagnose(plan,prim)[0]
                need(all(c7[k]==r[k] for k in r),"C7 mismatch")
                verify(prim,owners,c7,field.distance)
                checked+=1
    print("extra",len(after)-len(before),"skew cases",checked)


if __name__=="__main__":
    main()
