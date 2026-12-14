"""Independent short certificate checks using exact dyadic midpoint arithmetic."""
from fractions import Fraction
import hashlib
import json


def short(prim, pair, record, field, overlap):
    def as_hex(item):
        if type(item) is float:
            return item.hex()
        if type(item) in (tuple,list):
            return list(map(as_hex,item))
        return item

    events = [["owners",pair]]
    for i,p in enumerate(prim):
        events.append(["source",i,p["owner"],p["lo"],p["hi"],p["radius"],p["_data"]])
    lo = tuple(map(max,zip(*(p["lo"] for p in prim))))
    hi = tuple(map(min,zip(*(p["hi"] for p in prim))))
    if overlap:
        ids = [next(i for i,p in enumerate(prim) if p["owner"]==name) for name in pair]
        mid = tuple(float((Fraction(a)+Fraction(b))/2) for a,b in zip(lo,hi))
        values = [field.distance(prim[i],mid) for i in ids]
        if max(values)>=0 or not all(field.bounds(p,mid,mid)[1]<0 for p in prim):
            raise RuntimeError("analytic example")
        events.append(["scan",ids,mid,values,True])
        events.append(["end","overlap","scan",0,0,0])
    else:
        if all(a<=b for a,b in zip(lo,hi)):
            raise RuntimeError("support example")
        events.append(["end","gap","supports",0,0,0])
    stream = "".join(json.dumps(as_hex(e),separators=(",",":"))+"\n" for e in events)
    if hashlib.sha256(stream.encode("ascii")).hexdigest()!=record["proof"]["sha256"]:
        raise RuntimeError("transcript mismatch")


def test():
    from morphospace.r4 import contacts, field, union
    from replay import shape
    for offset in (.25,2.):
        body = shape(offset)
        prim = field.prepare(body)
        for pair in (("a","b"),("b","a")):
            record = contacts.prepare(prim)(pair)
            short(prim,pair,record,field,offset==.25)
            for forged in (dict(record,proof=dict(record["proof"],nodes=True)),
                           dict(record,proof=dict(record["proof"],depth=49)),
                           dict(record,kind="unknown"),dict(record,owners=pair[::-1])):
                try:
                    contacts.verify(prim,pair,forged)
                except ValueError:
                    continue
                raise RuntimeError("tamper")
    counts = {}
    for x,z in ((.25,0.),(2.,0.),(.5,0.),(0.,1.)):
        body = shape(x,z)
        rows = []
        try:
            union.checked(body,field.prepare(body),report=rows)
            admitted = True
        except ValueError:
            admitted = False
        if admitted != (x==.25) or len(rows)!=1 or admitted != (rows[0]["kind"]=="overlap"):
            raise RuntimeError("admission")
        counts[rows[0]["kind"]] = counts.get(rows[0]["kind"],0)+1
    print("short proofs 4, tamper 16, admission",counts,flush=True)


if __name__=="__main__":
    test()
