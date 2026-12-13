"""Read-only checks on core20/1 JSONL. No simulation or state writes."""
from hashlib import sha256
import json

BASE = dict(pairId="v19p00", variant="full", capacity=8, windows=1, step_s=900,
            solar_J=10240, chemical_J=960, trace=1)


def require(ok, label):
    if not ok:
        raise ValueError(label)


def canonical(obj):
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), allow_nan=False)


def natural(n):
    return type(n) is int and n >= 0


def parse(data):
    def unique(pairs):
        d = dict(pairs)
        require(len(d) == len(pairs), "duplicate-key")
        return d
    def reject(_):
        raise ValueError("nonfinite")
    return json.loads(data, object_pairs_hook=unique, parse_constant=reject)


def identity(c):
    return "C20-{pairId}-{variant}-{capacity}-{windows}-{step_s}-{solar_J}-{chemical_J}".format(**c)


def projection(r):
    # Shared fields with the historical M19 control. ID -1 denotes no owner.
    return [r["index"], r["solar_J"], r["chemical_J"], r["heat_J"], r["spill_J"],
            sorted([n["id"], n["parent"], n["depth"], n["energy_J"], n["sleep"]] for n in r["nodes"]),
            sorted([x["id"], x["pool"], x["owner"]] for x in r["lots"]),
            sorted([f["actor"], f["paid_J"], f["dead"]] for f in r["fees"]),
            sorted([b["id"], b["parent"], b["depth"]] for b in r["births"])]


def check(lines, c, golden=None):
    """Validate all rows, including any zero tail. Require exactly one final summary."""
    live = {0:(0,0), 1:(0,1)}
    seen = set(live)
    born = died = peak = together = 0
    solar, chemical = c["solar_J"], c["chemical_J"]
    heat = spill = 0
    signature, reference = sha256(), sha256()
    rows = iter(lines)
    for i in range(c["windows"]):
        r = parse(next(rows, b"{}"))
        require((r["schema"], r["type"], r["runId"]) == ("core20/1","step",identity(c)), "address")
        require(all(type(r[k]) is int and r[k] == x for k,x in
                    (("index",i),("begin_s",900*i),("end_s",900*(i+1)))), "time")
        require(all(canonical(r["config"][k]) == canonical(v) for k,v in c.items() if k != "trace"), "config")
        for group in ("fees","choices"):
            ids = [f["actor"] for f in r[group]]
            require(all(map(natural, ids)) and sorted(ids) == sorted(live), "actors")
        dead = r["deaths"]
        require(all(map(natural, dead)) and len(dead) == len(set(dead)) and set(dead) <= live.keys(), "death")
        require(all(type(f["dead"]) is bool and f["dead"] == (f["actor"] in dead)
                    and natural(f["paid_J"]) for f in r["fees"]), "fees")
        next_live = {k:v for k,v in live.items() if k not in dead}
        links = [(q["to"],q["actor"]) for q in r["claims"] if q["kind"] == "bind"]
        require(sorted(links) == sorted((b["id"],b["parent"]) for b in r["births"]), "bind")
        for b in r["births"]:
            k,p = b["id"], b["parent"]
            require(natural(k) and natural(p) and p in live and p not in dead and k not in seen, "parent")
            d,f = live[p]
            require(canonical([b["depth"], b["founder"], b["born"]]) == canonical([d+1,f,i]), "depth")
            seen.add(k)
            next_live[k] = (d+1,f)
            peak = max(peak,d+1)
        live = next_live
        born += len(links)
        died += len(dead)
        nodes = r["nodes"]
        require([n["id"] for n in nodes] == sorted(live) and all(
            all(natural(n[k]) for k in ("id","energy_J","depth","founder"))
            and type(n["sleep"]) is bool and (n["depth"],n["founder"]) == live[n["id"]]
            for n in nodes), "membership")
        level = max((d for d,_ in live.values()), default=-1)
        together += len({f for _,f in live.values()}) == 2
        require(canonical([r["maxDepth"],r["liveDepth"],r["coexist"]]) ==
                canonical([peak,level,together]), "metrics")
        lots = r["lots"]
        require([x["id"] for x in lots] == list(range(c["capacity"]))
                and all(natural(x["id"]) and type(x["owner"]) is int and x["pool"] in ("free","bound","waste")
                        and (x["pool"] == "bound" or x["owner"] == -1) for x in lots)
                and sorted(x["owner"] for x in lots if x["pool"] == "bound") == sorted(live), "mg")
        balances = [r[k] for k in ("solar_J","chemical_J","heat_J","spill_J")]
        require(all(map(natural, balances)) and balances[0] <= solar and balances[1] <= chemical
                and balances[2] >= heat and balances[3] >= spill, "source")
        solar, chemical, heat, spill = balances
        require(sum(balances)+sum(n["energy_J"] for n in nodes) == 100+c["solar_J"]+c["chemical_J"], "J")
        reference.update((canonical(projection(r))+"\n").encode())
        signature.update((canonical(r)+"\n").encode())
    summary = parse(next(rows, b"{}"))
    expected = dict(schema="core20/1",type="summary",runId=identity(c),windows=c["windows"],
                    alive=len(live),births=born,deaths=died,maxDepth=peak,liveDepth=level,
                    coexist=together,extinct=not live)
    require(all(canonical(summary[k]) == canonical(v) for k,v in expected.items()), "summary")
    require(next(rows, None) is None, "trailing")
    if golden:
        require(reference.hexdigest() == golden, "M19")
    signature.update(canonical(summary).encode())
    return dict(expected, sha256=signature.hexdigest(), projection=reference.hexdigest(),
                reached1000=peak >= 1000)
