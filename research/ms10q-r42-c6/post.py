"""Two isolated interpreters for the control and candidate, aggregated only."""
from collections import Counter
import json
from pathlib import Path
import sys
import proof
from trial import cases
from morphospace import q1
from morphospace.r4 import field, union, contacts


def collect(candidate):
    rows = []
    summary = Counter()
    for _,_,body,_,_ in cases():
        prim = field.prepare(body)
        pairs = [(p["parent"],p["id"]) for p in body["parts"] if p["parent"] is not None]
        records = union.diagnose(body,prim)
        assert len(records)==len(pairs)
        result = []
        for owners,r in zip(pairs,records,strict=True):
            assert tuple(r["owners"])==owners
            if candidate:
                if r["kind"]=="invalid":
                    summary["invalid"] += 1
                    result.append(("invalid",None))
                    continue
                assert contacts.verify(prim,owners,r)
                try:
                    assert proof.verify(prim,owners,r,field.distance)
                except ValueError:
                    summary["independent_refusal_"+r["kind"]] += 1
                summary["nodes"] += r["proof"]["nodes"]
                summary["max_depth"] = max(summary["max_depth"],r["proof"]["depth"])
                summary[r["kind"]+"_"+r["proof"]["reason"]] += 1
                if r["kind"]=="overlap":
                    for i,value in zip(r["indices"],r["values"],strict=True):
                        w = field.witness(prim[i],r["point"])
                        assert w["kind"]=="inside" and w["value"]==value
                        summary["min_margin_m"] = min(w["margin"],summary.get("min_margin_m",w["margin"]))
            result.append((r["kind"],q1.digest({k:r[k] for k in ("indices","point","values")})))
        rows.append((q1.digest(body),result,q1.digest(records)))
    assert len(rows)==6 and sum(len(r[1]) for r in rows)==109
    return rows,summary


if __name__=="__main__":
    assert __debug__
    tmp = Path(sys.argv[2])
    if sys.argv[1]=="control":
        assert not hasattr(field,"bounds")
        rows,_ = collect(False)
        assert Counter(k for _,rr,_ in rows for k,h in rr)=={"overlap":100,"unknown":9}
        tmp.write_text(json.dumps(rows))
    else:
        assert sys.argv[1]=="candidate"
        rows,counts = collect(True)
        both = Counter()
        for (pa,old,_),(pb,new,_) in zip(json.loads(tmp.read_text()),rows,strict=True):
            assert pa==pb
            for (a,x),(b,y) in zip(old,new,strict=True):
                both[a+"_to_"+b] += 1
                if a==b=="overlap" and x!=y:
                    counts["changed_witness"] += 1
        Path(sys.argv[3]).write_text(json.dumps(rows))
        print(json.dumps(dict(jobs=len(rows),edges=sum(both.values()),transitions=both,
                              certificates=counts),sort_keys=True,indent=2))
