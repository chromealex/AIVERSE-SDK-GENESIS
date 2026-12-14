"""Cross-check only plan decisions. No export or generator edits."""
import json
from pathlib import Path
import subprocess
import types
import sys
from morphospace import relative, sections, events
from morphospace_sections_s11 import schedule
from schedule import pairs

def load(rev):
    source=subprocess.check_output(["git","show",rev+":morphospace/junctions.py"])
    mod=types.ModuleType("morphospace.probe")
    mod.__package__="morphospace"
    exec(compile(source,"junctions.py","exec"),mod.__dict__)
    return mod

def compare(plan):
    parts={p["id"]:p for p in plan["parts"]}
    expected={k:sections.sample(parts[k[0]],v["segment"],v["fraction"])
              for k,v in schedule(plan).items()}
    actual=peer.section_planes(plan)
    return len(expected),len(actual),int(actual!=expected)

peer=load(sys.argv[1])
plan=dict(parts=[dict(id=str(j),parent=str(j-1) if j else None,points=points,
                      radii=[[.1,.1]]*2) for j,points in enumerate((
    [[-1,0,0],[1,0,0]],[[0,0,0],[0,1,0]],[[0,0,0],[0,0,1]]))])
print("incoming + one outgoing (expected, observed, mismatch)",compare(plan))
rows=list(map(json.loads,Path("research/ms10q-r2-c17/mid.jsonl").read_text().splitlines()))
grid=list(pairs())
for status in ("exported","rejected"):
    cases=[compare(relative.prepare(*grid[r["pair"]],r["seed"]).at_tick(events.TICKS//2)["plan"])
           for r in rows if r["mode"]==0 and r["status"]==status]
    print(status,len(cases),tuple(map(sum,zip(*cases))))
