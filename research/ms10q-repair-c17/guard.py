"""Paired opt-in C12 admission before group cutting, through E1 ECS."""
from collections import Counter
import json
from pathlib import Path
import subprocess
import morphospace as m
from morphospace import junctions, mesh, contacts, event_snapshot
from morphospace.q1 import require,digest

source="54ec843128a4cc10cbfdf69f91d7ac17a653c862:research/ms10q-events-contacts/v2.jsonl"
counts=Counter()
for row in map(json.loads,subprocess.check_output(["git","show",source]).splitlines()):
    if "build" not in row:
        continue
    a,b=[m.read(Path("morphospace/references")/(n+".json")) for n in row["pair"]]
    entry=next(event_snapshot.samples(a,b,[row["tick"]],row["seed"]))
    plan=entry["plan"]
    require(digest(plan)==row["plan"],"plan drift")
    for guard in (None,contacts.guard):
        surface=mesh.sweeps(plan,slots=entry["slots"])
        require(digest(surface["positions"]+[surface["indices"],surface["face_parts"]])==
                row["surface"],"source drift")
        try:
            junctions.stitch(plan,surface,contact_guard=guard)
        except ValueError as exc:
            label="guard" if guard else "default"
            counts[label+" "+str(exc).split(" contact")[0]]+=1
            if guard:
                require(str(exc).startswith("indirect contact "),"wrong rejection")
        else:
            raise ValueError("unexpected seam")
        require(digest(plan)==row["plan"],"plan changed")
require(sum(counts.values())==4,"coverage")
print(json.dumps(counts,sort_keys=True))
