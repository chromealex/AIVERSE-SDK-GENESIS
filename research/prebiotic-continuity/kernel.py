"""Two-region offline split-step audit, no SDK updates.
GPU-TWIN: exempt — bounded offline verification of 8–64 cells, no engine kernel.
"""
from math import cos, sin, tau, fsum, isfinite, sqrt
from statistics import mean
from random import Random
import csv
import io
import sys
import runpy

import baseline
import model

ROOT = baseline.ROOT
SEEDS = model.SEEDS
OLD = baseline.BASE


def read(path):
    with path.open(newline="") as src:
        return list(csv.DictReader(src))


def save(name, rows, write):
    out = io.StringIO()
    table = csv.DictWriter(out, list(rows[0]), lineterminator="\n")
    table.writeheader()
    for r in rows:
        table.writerow({k: format(v, ".12g") if isinstance(v, float) else v for k,v in r.items()})
    path = baseline.HERE / name
    body = out.getvalue().encode()
    if write:
        path.write_bytes(body)
    elif path.read_bytes() != body:
        raise ValueError("replay mismatch " + name)
    print(name, len(rows), flush=True)


WATER = [r for r in
        read(ROOT / "research/planetary/ice-albedo/history.csv")
        if r['feedbackPermille'] == '0' and int(r['tick']) < 64]
assert [int(r["tick"]) for r in WATER] == list(range(64))
MASK = [int(r["region47Liquid"]) > 0 for r in WATER]
DAYS = int(next(r['liquidDays'] for r in read(ROOT / "docs/seasonal-comparison.csv")
                if r['case'] == 'baseline' and r['region'] == '33'))
DIM = {key: 1-events[0]['dimmingPermille']/1000 for key, _, events in
       runpy.run_path(str(ROOT / "examples/pulse_trials.py"))['cases']()
       if key in ('aerosol', 'impact')}


def correlation(a, b):
    x, y = sum(a)/len(a), sum(b)/len(b)
    da, db = [v-x for v in a], [v-y for v in b]
    aa, bb = sum(v*v for v in da), sum(v*v for v in db)
    if min(aa,bb) <= 1e-24*len(a):
        return None
    return sum(u*v for u,v in zip(da,db))/sqrt(aa*bb)


def project(values, shift):
    # Cell i spans [i+shift,i+1+shift) in cell widths, periodic wrap.
    k = len(values)//8
    return [(sum(values[i:i+k])+shift*(values[i-1]-values[i+k-1]))/k
            for i in range(0,len(values),k)]


def measure(rows, shift):
    bound = [sum(r[1:]) for r in rows]
    bins = project(bound, shift)
    n = len(rows)
    def contrast(j):
        values = [abs(2*(r[1]+r[j])-s)/s for r,s in zip(rows,bound) if s]
        return sum(values)/len(values) if values else None
    return dict(bound=sum(bound)/n, contrast=contrast(2), local=(bins[0]+bins[1])/2,
                signed=sum(r[1]+r[2]-r[3]-r[4] for r in rows)/n,
                alt02=contrast(3), alt03=contrast(4),
                **{f"bin{i}":v for i,v in enumerate(bins)})


def drive(case, t):
    if case in ("sweep64", "sweep128"):
        half = int(case[5:])
        return 0.8-0.6*max(0, 1-abs(t/half-1))
    if case == "dip" and 8 <= t < 16:
        return 0.2
    if t >= 32:
        u = t-32
        if case == "season":
            return 0.8*(1+0.5*sin(tau*u/8))
        if case == "trend":
            return 0.8*(1-0.8*u/64)
        if case == "cut" or (case == "ice" and u < 32):
            return 0.
        if case in DIM and u < 4:
            return 0.8*DIM[case]
        if case == "liquid":
            return 0.8*MASK[int(u)]
        if case == "days":
            return 0.8*int(u%8 < 8*DAYS/365)
    return 0.8


def simulate(case, seed, n=16, rate=8, end=128, shift=0, boundary=0, order="RD",
             flat=False, reverse=False, reference=False, exact=False):
    """Emit immutable integer-time snapshots and cumulative balances."""
    h, m = 1/rate, n//2
    assert 2*0.0015*n*n*h <= 1
    x = [[1.,0.,0.,0.,0.] for _ in range(n)]
    if case in ("initA","initB"):
        for r in x:
            r[0] = 0.8
            r[1 if case == "initA" else 3] = 0.2
    owner = case if case in ("off","linear","random","porous","uniform","gradient","constant",
                             "pulseA","pulseB") else "open"
    template = model.Dynamics(model.start(owner,seed))
    graph = () if case in ("linearA","linearB") else template.graph
    # Integrate the piecewise-constant regional bias over each shifted cell.
    bias, profile = [], []
    for i in range(n):
        k = (i-round(n*boundary)) % n
        first = (1-shift)*int(k<m) + shift*int((k+1)%n<m)
        bias.append([first*a+(1-first)*b for a,b in zip(template.bias[0],template.bias[-1])])
        profile.append(1 if flat or owner in ("uniform","constant","pulseA","pulseB")
                       else 1+0.8*cos(tau*(i+0.5+shift)/n))
    if exact:
        profile = [1+(p-1)*sin(tau/(2*n))/(tau/(2*n)) for p in profile]
    if reference:
        old = model.start("open", seed, n, rate)
        original = model.Dynamics(old)
    # Ledger totals and Kahan corrections for input, dissipation, creation,
    # destruction, net import to first half and absolute cross-boundary movement.
    total, comp = [0.]*6, [0.]*6
    naive = 0.
    peak = dict(mass=0., energy=0., stock=0., regional=0., naive=0., reference=0. if reference else None)
    initial = sum(r[0] for r in x)/n
    e0 = 1-initial
    last = []
    for step in range(rate*end+1):
        if step % rate == 0:
            last.append(tuple(tuple(r) for r in x))
            if len(last) > 33:
                last.pop(0)
            drift = max(abs(a-b) for u,v in zip(last[0],last[-1]) for a,b in zip(u,v))
            yield step//rate, last[-1], tuple(total), dict(peak), drift
        if step == rate*end:
            break
        t = (step+0.5)*h
        power = drive(case,t)
        decay = 0.16
        if 32 <= t < 36:
            decay += {"impact":1, "temperature":0.16}.get(case,0)
        pulse = case in ("A","B","pulseA","pulseB","linearA","linearB","resetA","resetB") and t < 8
        opening = sum(sum(r[1:]) for r in x[:m])
        transfer = gross = work = heat = formed = lost = net_first = 0.
        for op in order:
            if op == "D":
                z = [r.copy() for r in x]
                b = ([0.]*n if case in ("off","porous") else
                     [model.barrier(sum(r[1:])) for r in x])
                for i in (reversed(range(n)) if reverse else range(n)):
                    factor = 0.0015*n*n*h*(1-0.45*(b[i-1]+b[i]))
                    for j in range(5):
                        d = factor*(x[i][j]-x[i-1][j])
                        z[i][j] -= d
                        z[i-1][j] += d
                        if j and i in (0,m):
                            transfer += d if i == m else -d
                            gross += abs(d)
                x = z
                continue
            for i, row in enumerate(x):
                f = row[0]
                s = sum(row[1:])
                w = bias[i].copy()
                if pulse:
                    j = 0 if case.endswith("A") else 2
                    w[j] *= 2
                    w[j+1] *= 2
                for a,b in graph:
                    w[b] += 4*row[1+a]**2
                W = power*profile[i]*h
                if case == "dry" and 32 <= t < 40 and i<m:
                    W = 0
                if case == "local" and 32 <= t < 36 and i<n//4:
                    W *= 2
                weight = sum(w)
                g = min(f,W/2,W*f*weight)
                d = h*(decay+(0 if case == "off" else 0.04*model.barrier(s)))
                row[0] = f-g+d*s
                factor = g/weight
                for j in range(4):
                    row[j+1] = row[j+1]*(1-d)+w[j]*factor
                work += W
                heat += W-g+d*s
                formed += g
                lost += d*s
                if i < m:
                    net_first += g-d*s
                naive += W/n
        if step+1 == 32*rate:
            if case in ("reset","resetA","resetB","dry"):
                for i,r in enumerate(x[:m if case=="dry" else n]):
                    s = sum(r[1:])
                    heat += s
                    lost += s
                    if i < m:
                        net_first -= s
                    r[:] = [sum(r),0.,0.,0.,0.]
            if case == "move":
                before = sum(sum(r[1:]) for r in x[:m])
                x = x[-n//4:]+x[:-n//4]
                delta = sum(sum(r[1:]) for r in x[:m])-before
                transfer += delta
                gross += sum(sum(r[1:]) for i,r in enumerate(x) if i % m < n//4)
        for k,value in enumerate((work,heat,formed,lost,transfer,gross)):
            v = value/n-comp[k]
            nxt = total[k]+v
            comp[k] = (nxt-total[k])-v
            total[k] = nxt
        if any(min(r)<0 or not isfinite(sum(r)) for r in x):
            raise ArithmeticError("bad stock")
        closing = sum(sum(r[1:]) for r in x[:m])
        S = fsum(sum(r[1:]) for r in x)/n
        err = (max(abs(sum(r)-1) for r in x),abs(S+total[1]-total[0]-e0),
               abs(S+total[3]-total[2]-e0),abs(closing-opening-net_first-transfer)/n)
        for key,val in zip(("mass","energy","stock","regional"),err):
            peak[key] = max(peak[key],val)
        peak["naive"] = max(peak["naive"],abs(naive-total[0]))
        if reference and step < 64*rate:
            original.advance(old)
            peak["reference"] = max(peak["reference"],max(abs(a-b) for r,s in zip(old.cells,x)
                                                         for a,b in zip(r,s)))
        if max(*err,peak["reference"] or 0.) > 1e-10:
            raise ArithmeticError((case,seed,n,step,peak))
