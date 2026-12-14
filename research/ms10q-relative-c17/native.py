"""E2 targeted controls through packaged binaries."""
import sys
import morphospace as m
from morphospace import event_snapshot as original, relative_snapshot as wire, events, relative
from morphospace.q1 import require
from schedule import pairs

mode=int(sys.argv[1])
a,b=next(pairs())
for invalid in (-1,10**14+1,False,0.5):
    try:
        wire.snapshot(a,b,invalid,42,mode)
    except ValueError:
        continue
    raise ValueError("invalid tick admitted")
for seed in (42,43):
    p=relative.prepare(a,b,seed)
    t=[0,events.TICKS]+list(map(events.tick,p.events()))
    rows=list(wire.samples(a,b,t,seed,mode))
    require(rows==list(wire.samples(b,a,[events.TICKS-k for k in t],seed,mode)),"tie")
    require(rows[:2]==list(original.samples(a,b,t[:2],seed,mode)),"endpoint")
    for item in rows:
        m.preflight(item["plan"])
v={"version":"morphospace/1","plant":0,"head":0,"neck":0,"tail":0,"sensorSize":0}
for seed in (0,2**32-1):
    require(wire.generate(v,v,events.TICKS//2,seed,mode)==m.generate_q1(v,seed,mode),"constant export")
