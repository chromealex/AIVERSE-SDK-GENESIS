"""Reproduce the finite-box experiment from the paired simulated boundaries."""
import csv
import io
import sys
from pathlib import Path
from collections import defaultdict
from math import floor, log, isfinite
from typing import NamedTuple
HERE = Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parents[1]/"src"))
from population.budget import Rates, Stock, Flux, integrate, check, capacity, adaptive, dry_span


class Boundary(NamedTuple):
    tick: int
    original: int
    founders: int
    transfer: int
    available: int
    wet: float
    work: float


def read():
    groups = defaultdict(list)
    with (HERE/"forcing.csv").open() as f:
        for r in csv.DictReader(f):
            key = r["case"],int(r["seed"]),int(r["region"])
            groups[key].append(Boundary(*(int(r[k]) for k in
                ("tick","local","founders_C","transfer_C","remaining_C")),
                int(r["water"])/1000, float(r["potential_J"])))
    assert len(groups) == 27
    assert all([x.tick for x in rows] == list(range(513)) for rows in groups.values())
    return groups


def save(name, table, write):
    stream = io.StringIO()
    w = csv.writer(stream,lineterminator="\n")
    for row in table:
        assert len(row) == len(table[0])
        assert all(isfinite(x) for x in row if isinstance(x,float))
        w.writerow([f"{x:.11g}" if isinstance(x,float) else x for x in row])
    path = HERE/(name+".csv")
    if write:
        path.write_bytes(stream.getvalue().encode())
    assert path.read_bytes() == stream.getvalue().encode(), name
    print(name,len(table)-1,flush=True)


def trajectory(rows, scale, steps, duration=1., p=Rates(), fixed=False):
    # First update begins AFTER the observed founder transfer, never charges that interval twice.
    entry = next(r for r in rows if r.founders)
    q = 4/scale if scale else 0.
    s = initial = Stock(entry.available,entry.founders,entry.transfer-entry.founders)
    reference = initial.available
    yield entry,s,Flux(),0.,0.,0.,0,0.
    cumulative = Flux()
    power_in = 0.
    for r in rows[entry.tick+1:]:
        before = s
        support = capacity(before,r.work/duration,r.wet,reference,p)
        # Negative control: freeze ONLY the accessibility factor at its initial value.
        # Equivalently set the half-stock equal to X, still enforce actual inventory.
        half = before.available if fixed and before.available else reference
        if steps:
            s,f = integrate(s,duration,r.work,r.wet,half,p,q,steps)
            calls = steps
        else:
            assert not scale
            s,f,calls = adaptive(s,duration,r.work,r.wet,half,p,tol=1e-4)
        assert f.growth <= before.available+f.returned+1e-8
        cumulative += f
        power_in += r.work
        dc,de = check(initial,s,cumulative,power_in,p)
        assert not (before.live == 0 and s.live)
        yield r,s,f,support,dc,de,calls,power_in


def run(write):
    summary = ["case seed region entry legacy_zero scale steps years overhead start_C first_zero min_live_C final_live_C peak_C gross_C returned_C buried_C used_J heat_J max_C_error max_J_error evaluations max_gap_C".split()]
    journal = ["case scale tick original wet available live debris buried carry growth loss returned burial maintenance_J construction_J unused_J heat_J power_budget_J support_C cum_C_error cum_J_error".split()]
    controls = ["case seed region entry legacy_zero legacy_final transfer_C funded_C post_entry_dry water_again".split()]
    sensitivity = ["case action duration_yr entry_live_C final_live_C growth_C returned_C buried_C work_J max_gap_vs_reference_C".split()]
    spans = ["case consecutive_dry intervals_yr log_live_fraction half_life_yr reference_calls exact_calls".split()]
    for key,rows in read().items():
        focus = key[1:] == (42,47)
        entry = next((r for r in rows if r.founders), None)
        if not entry:
            assert not any(r.original or r.transfer for r in rows)
            controls.append([*key,-1,-1,0,0,0,-1,-1])
            continue
        zero = next((r.tick for r in rows[entry.tick:] if not r.original),-1)
        dry = next((r.tick for r in rows[entry.tick:] if not r.wet),-1)
        back = next((r.tick for r in rows[dry:] if r.wet),-1) if dry>=0 else -1
        controls.append([*key,entry.tick,zero,rows[-1].original,entry.transfer,entry.founders,dry,back])
        if focus:
            assert zero == dict(base=64,iceOff=106,exchangeOff=57)[key[0]]
            for yr in (1.,4540e6/512):
                length = (back-dry)*yr
                _,ratio = dry_span(Stock(1,1,0),length)
                spans.append([key[0],back-dry,length,ratio,log(2)/.3,back-dry,1])
        for scale in [0,1,10,100,1000]:
            reference = list(trajectory(rows,scale,64 if focus else 16))
            grids = [1,4,16,64] if focus else [1,4,16]
            if focus and not scale:
                grids.append(0)
            for steps in grids:
                t = reference if steps == max(grids) else list(trajectory(rows,scale,steps))
                gap = max(abs(a[1].live-b[1].live) for a,b in zip(t,reference,strict=True))
                first = next((r.tick for r,s,*_ in t if s.live==0),-1)
                states = [x[1].live for x in t]
                flux = [x[2] for x in t]
                summary.append([*key,entry.tick,zero,scale,steps,1.,0.,entry.founders,first,
                                min(states),states[-1],max(states),sum(f.growth for f in flux),
                                sum(f.returned for f in flux),t[-1][1].buried,
                                sum(f.maintenance+f.construction for f in flux),sum(f.heat for f in flux),
                                max(x[4] for x in t),max(x[5] for x in t),sum(x[6] for x in t),gap])
                if focus and steps==16:
                    for r,s,f,k,dc,de,_,_ in t:
                        journal.append([key[0],scale,r.tick,r.original,r.wet,*s,*f,
                                        r.work if r.tick>entry.tick else 0.,k,dc,de])
        if focus:
            standard = list(trajectory(rows,0,16))
            for action,dt,p in [("standard",1.,Rates()),("short",.25,Rates()),
                    ("long",4.,Rates()),("overhead",1.,Rates(overhead=10.)),
                    ("noReturn",1.,Rates(recycle=0.)),("fixedAccess",1.,Rates()),
                    ("doubleCost",1.,Rates(synthesis=400.)),("halfLoss",1.,Rates(loss=.05))]:
                t = list(trajectory(rows,0,16,dt,p,action=="fixedAccess"))
                gap = max(abs(a[1].live-b[1].live) for a,b in zip(t,standard,strict=True))
                sensitivity.append([key[0],action,dt,entry.founders,t[-1][1].live,
                    sum(x[2].growth for x in t),sum(x[2].returned for x in t),t[-1][1].buried,
                    sum(x[2].maintenance+x[2].construction for x in t),gap])
    assert len(controls)==28 and sum(c[3]!=-1 for c in controls[1:])==17
    for name,table in zip(("controls","grid","balance","sensitivity","dry"),
                          (controls,summary,journal,sensitivity,spans)):
        save(name,table,write)


if __name__=="__main__":
    if not __debug__:
        raise SystemExit("Enable assertions")
    run("--write" in sys.argv)
