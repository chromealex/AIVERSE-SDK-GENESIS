import sys
import json
from budget import observed
from trial import cases
from morphospace import q1
from morphospace.r4 import field, union

assert __debug__ and sys.argv[1] in ("r41","r42")
for _,_,body,_,_ in cases():
    p = field.prepare(body)
    pairs = [(r["parent"],r["id"]) for r in body["parts"] if r["parent"] is not None]
    edges = []
    for pair,row in zip(pairs,union.diagnose(body,p),strict=True):
        assert tuple(row["owners"]) == pair
        item = dict(kind=row["kind"], pair=q1.digest(pair))
        if row["kind"]=="overlap":
            item["witness"] = q1.digest([row["point"],row["indices"],row["values"]])
        if sys.argv[1]=="r42":
            item.update(cost=observed(p,row),proof=row["proof"])
        edges.append(item)
    print(json.dumps(dict(plan=q1.digest(body),edges=edges),sort_keys=True))
