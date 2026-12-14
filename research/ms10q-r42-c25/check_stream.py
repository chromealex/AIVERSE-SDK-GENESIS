"""Synthetic C6/C12/C7 proof transcript and forgery controls."""
from controls import cylinder,make
from morphospace.r4 import contacts,field,union
from transcript import check
from proof import verify,need
from collections import Counter
import math


def test(prims):
    keys=("a","b")
    row=contacts.prepare(prims)(keys)
    check(prims,keys,row)
    verify(prims,keys,row,field.distance)
    for bad in (dict(row,kind="other"),dict(row,proof=dict(row["proof"],nodes=-1)),
                dict(row,proof=dict(row["proof"],sha256="0"*64))):
        try:
            check(prims,keys,bad)
        except ValueError:
            pass
        else:
            raise AssertionError("invalid proof accepted")
    return row


if __name__=="__main__":
    counts=Counter()
    for b,kind in ((cylinder("b",1.),"tangent"),(cylinder("b",z=(1.,2.)),"tangent"),
                   (cylinder("b",3.),"gap"),(cylinder("b",r=(.125,.0625)),"overlap"),
                   (cylinder("b",.25,tilt=.25),"overlap"),
                   (cylinder("b",1.-2**-30),"overlap")):
        a=cylinder("a")
        p=make(a,b)
        row=test(p)
        need(row["kind"]==kind,"status")
        report=union.diagnose(dict(parts=[a,b]),p)[0]
        check(p,("a","b"),report)
        counts[kind]+=1
    # Closed supports overlap but true solid cylinders are separated.
    b=cylinder("b",.75)
    for q in b["points"]:
        q[1]=.75
    p=make(cylinder("a"),b)
    row=test(p)
    need(row["kind"]=="gap" and row["proof"]["nodes"]>1,"cover")
    counts["subdivided gap"]+=1
    p.append(dict(p[0],owner="b"))
    need(test(p)["kind"]=="overlap","hidden pair")
    # Support overlap at a single ulp does not establish a tangent.
    p=make(cylinder("a"),cylinder("b",math.nextafter(1.,math.inf)))
    row=test(p)
    need(row["kind"] in ("unknown","gap"),"spurious tangent")
    counts["ulp_"+row["kind"]]+=1
    print(dict(counts))
