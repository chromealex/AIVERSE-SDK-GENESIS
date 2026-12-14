"""Compile and fingerprint endpoint-only schedules. Never construct intermediate plans."""
import hashlib
import itertools
import json
from pathlib import Path
import morphospace as m
from morphospace import events, transitions


def pairs():
    refs = [m.read(p) for p in sorted(Path("morphospace/references").glob("*.json"))]
    assert len(refs)==14
    return itertools.combinations(refs,2)


def compile_schedule(seed):
    rows = []
    old = new = changes = 0
    clocks = set()
    for a,b in pairs():
        path = events.prepare(a,b,seed)
        rev = events.prepare(b,a,seed)
        times = list(map(events.tick,path.samples()))
        ev = list(map(events.tick,path.events()))
        legacy = set(map(events.tick,transitions.samples(a,b)))
        assert times == sorted(set(times)) and legacy <= set(times)
        assert [events.TICKS-events.tick(t) for t in reversed(rev.samples())]==times
        assert [events.TICKS-events.tick(t) for t in reversed(rev.events())]==ev
        guards = {e+d for e in ev for d in (-events.GUARD,0,events.GUARD)
                  if 0<=e+d<=events.TICKS}
        assert set(times)==legacy|guards
        rows.append([ev,times])
        old += len(legacy)
        new += len(times)-len(legacy)
        changes += len(ev)
        clocks.update(ev)
    assert len(rows)==91 and old==5455
    payload=json.dumps(rows,separators=(",",":")).encode()
    return dict(pairs=len(rows),original=old,added=new,events=changes,total=old+new,
                clocks=len(clocks),sha256=hashlib.sha256(payload).hexdigest())


if __name__=="__main__":
    assert __debug__
    print(json.dumps([compile_schedule(seed) for seed in (42,43)],sort_keys=True,indent=2))
