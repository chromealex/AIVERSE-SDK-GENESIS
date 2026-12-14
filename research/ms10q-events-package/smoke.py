"""Packaged E1 transport and negative controls. Not reference acceptance."""
from copy import deepcopy
import sys
import morphospace as m
from morphospace import events as e, event_snapshot as wire
from morphospace.q1 import require
from audit import slots, measure
from schedule import pairs


def reject(fn):
    try:
        fn()
    except ValueError:
        return
    raise ValueError("missed rejection")


def main(mode):
    a,b=next(pairs())
    for bad in (True,-1,0.5,e.TICKS+1):
        reject(lambda:wire.snapshot(a,b,bad,42,mode))
    reject(lambda:wire.snapshot(a,b,0,-1,mode))
    reject(lambda:wire.decode(b"{}",b"{}"))
    for seed in (42,43):
        ticks=[0,e.TICKS]+list(map(e.tick,e.prepare(a,b,seed).events()))
        rows=list(wire.samples(a,b,ticks,seed,mode))
        require(rows==list(wire.samples(b,a,[e.TICKS-t for t in ticks],seed,mode)),"tie")
        for x,v in zip(rows[:2],(a,b)):
            require(x["plan"]==m.plan(v,seed),"endpoint")
            slots(x)
        row=deepcopy(rows[0])
        last=row["plan"]["parts"].pop()
        reject(lambda:slots(row))
        row["plan"]["parts"].append(last)
        last["parent"]=last["id"]
        reject(lambda:slots(row))
        row=deepcopy(rows[0])
        row["plan"]["parts"][0]["radii"][0]=[0.,0.]
        require(measure(row["plan"])[-1],"clamping")
        reject(lambda:m.preflight(row["plan"]))
    control={"version":"morphospace/1","plant":0,"head":0,"neck":0,"tail":0,"sensorSize":0}
    require(wire.generate(control,control,e.TICKS//2,42,mode)==m.generate_q1(control,42,mode),
            "unchanged synthetic export")


if __name__=="__main__":
    main(int(sys.argv[1]))
