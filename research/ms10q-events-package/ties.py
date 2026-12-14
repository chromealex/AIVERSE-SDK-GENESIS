"""C19's additive observer against C20 and admitted E1 ties. No generation changes."""
import gzip
import json
from pathlib import Path
import subprocess
import types
from morphospace import events, event_snapshot, plant_events, animal_events, mesh
from morphospace.q1 import require, digest
from schedule import pairs

REV="2e8c61a5ab4a4a749287568f76d8de7b1d77ab58"
source=subprocess.check_output(["git","show",REV+":morphospace/animal_events.py"])
import ast
def tree(raw):
    return ast.dump(ast.parse(raw))
head,mark,extra=source.partition(b"def dependencies(")
require(mark and tree(head)==tree(Path(animal_events.__file__).read_bytes()),"C19 changed endpoint")
observer=types.ModuleType("morphospace.c19")
observer.__package__="morphospace"
exec(compile(mark+extra,"animal_events.py","exec"),observer.__dict__)


def main():
    with gzip.open(Path(__file__).with_name("audit.jsonl.gz")) as f:
        hashes={(r["seed"],r["pair"],r["t14"]):r["sha256"] for r in map(json.loads,f)}
    count=changes=rejections=0
    for seed in (42,43):
        for i,(a,b) in enumerate(pairs()):
            path=events.prepare(a,b,seed)
            ticks=[events.tick(t)+d for t in path.events() for d in (-events.GUARD,0,events.GUARD)]
            rows=event_snapshot.samples(a,b,ticks,seed)
            for k,t in enumerate(ticks):
                row=next(rows)
                plan=row["plan"]
                require(digest(plan)==hashes[seed,i,t],"plan")
                slots=row["slots"]
                current=[owner.dependencies(plan["parts"],slots) for owner in (observer,plant_events)]
                x,y=current
                require(not x.keys()&y.keys() and x.keys()|y.keys()==set(slots.values()),"coverage")
                if k%3==0:
                    before=current
                elif k%3==1:
                    tie=current
                    # A stale slot must be rejected before section creation.
                    try:
                        mesh.sweeps(plan,slots={**slots,"orphan":"orphan"})
                    except ValueError as exc:
                        if str(exc)=="invalid active slots":
                            rejections+=1
                        elif not str(exc).startswith("thickness "):
                            raise
                    else:
                        raise ValueError("accepted stale slot")
                else:
                    require(tie==(before if path.reverse else current),"tie")
                    for owner,old,new in zip((observer,plant_events),before,current):
                        delta=owner.changes(old,new)
                        changes+=len(delta["add"])+len(delta["drop"])
                    count+=1
    require(count==878,"event coverage")
    print(json.dumps(dict(events=count,changes=changes,staleRejected=rejections,
                          priorThicknessFailure=count-rejections)))


if __name__=="__main__":
    main()
