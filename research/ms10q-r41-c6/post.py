"""Post-freeze observation without replacing the staged field or contact rule."""
from collections import Counter
import importlib.util
import json
from pathlib import Path
import control_contacts
import proof
from trial import cases
from morphospace.r4 import field, contacts


def run():
    spec = importlib.util.spec_from_file_location("morphospace.r4.observer",
        Path(__file__).resolve().parents[2]/"morphospace/r4/field.py")
    obs = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(obs)
    assert Path(spec.origin).read_bytes().startswith(Path(field.__file__).read_bytes())
    totals = Counter()
    for _,_,plan,_,_ in cases():
        totals["jobs"] += 1
        prim = field.prepare(plan)
        assert obs.prepare(plan)==prim
        original = control_contacts.prepare(prim,field.distance)
        candidate = contacts.prepare(prim,field.distance)
        for part in plan["parts"]:
            if part["parent"] is None:
                continue
            owners = part["parent"],part["id"]
            old,new = original(owners),candidate(owners)
            totals["edges"] += 1
            totals[old["kind"]+"_"+new["kind"]] += 1
            if old["kind"]=="overlap":
                assert old==new
            assert proof.verify(prim,owners,new,field.distance)
            if new["kind"]=="overlap":
                records = [obs.witness(prim[i],new["point"]) for i in new["indices"]]
                assert [r["value"] for r in records]==list(new["values"])
                if all(r["kind"]=="inside" for r in records):
                    totals["certified"] += 1
                    margin = min(r["margin"] for r in records)
                    totals["min_margin_m"] = min(totals.get("min_margin_m",margin),margin)
                else:
                    totals["uncertain"] += 1
    assert totals["jobs"]==6 and totals["edges"]==109 and totals["overlap_overlap"]==92
    print(json.dumps(totals,sort_keys=True,indent=2))


if __name__=="__main__":
    assert __debug__
    run()
