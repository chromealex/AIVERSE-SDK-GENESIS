"""Reproduce the published budget, measured-input variants and independent comparisons."""
import csv
from collections import defaultdict
from math import floor, fsum
from pathlib import Path
import sys
import io
from types import SimpleNamespace
from discrete.oracle import step

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent/"population-physics"),str(HERE.parents[1]/"src")]
from grid import Boundary, trajectory
from population.budget import Stock, Rates, Flux, integrate, check
from convergence.paired import paired


def save(name, table, write):
    stream = io.StringIO()
    w = csv.DictWriter(stream, list(table[0]), lineterminator="\n")
    w.writeheader()
    for r in table:
        assert r.keys()==table[0].keys()
        w.writerow({k: format(v,".13g") if isinstance(v,float) else v for k,v in r.items()})
    path = HERE/(name+".csv")
    if write:
        path.write_bytes(stream.getvalue().encode())
    assert path.read_bytes()==stream.getvalue().encode(), name
    print(name,len(table),flush=True)


def inputs():
    groups = defaultdict(list)
    with (HERE/"sdk.csv").open() as f:
        for record in csv.DictReader(f):
            r = SimpleNamespace(**{k:float(v) if k=="potential_J" else int(v) for k,v in record.items()})
            if r.tick>=r.entry:
                groups[r.seed,r.ice].append(r)
    assert set(groups)=={(s,i) for s in (42,1,4,7) for i in (0,1000)}
    for rows in groups.values():
        assert [x.tick for x in rows]==list(range(rows[0].entry,513))
        assert rows[0].founder==rows[0].live==4*rows[0].closing
    return groups


def first(rows,cond):
    return next((r.tick for r in rows if cond(r)),None)


def boundary(r):
    return Boundary(r.tick,r.closing,r.founder,r.transferred,r.X,r.water/1000,r.potential_J)


def history(rows,scale,m):
    a=rows[0]
    # The original iterator slices by absolute tick. It never uses pre-entry work.
    start=Boundary(0,0,0,0,0,0,0)
    return list(trajectory([start]*a.tick+[boundary(r) for r in rows],scale,m))


def local_detail(rows,states):
    a=rows[0]
    for i,(r,(_,s,f,k,dc,de,_,_)) in enumerate(zip(rows,states,strict=True)):
        old = states[i-1][1] if i else s
        n = floor(s.live/4)
        assert not 0<s.live<4
        yield dict(seed=r.seed,ice=r.ice,tick=r.tick,sdk_N=r.closing,sdk_live=r.live,
                   C2_open=old.live,C2_live=s.live,C2_N=n,incomplete_C=s.live-4*n,
                   X=s.available,D=s.debris,Z=s.buried,opening_loss_carry=old.carry,loss_carry=s.carry,
                   gain=f.growth,loss=f.loss,returned=f.returned,buried=f.buried,
                   input_J=r.potential_J if i else 0.,service_J=f.maintenance,growth_J=f.construction,
                   unused_J=f.unused,heat_J=f.heat,support_C=k,cum_C_error=dc,cum_J_error=de)


def eco(rows,scale=1,option="base"):
    a=rows[0]
    n,c = a.closing*scale,a.carry_out*scale
    if option=="noEntryCarry":
        c=0
    n,c=divmod(1000*n+c,1000)
    out=[(n,c)]
    for r in rows[1:]:
        g = r.no_photo_growth if option in ("noPhoto","noPhotoRate") else r.growth
        k = r.no_photo_K if option in ("noPhoto","noPhotoK") else r.K
        d=step(n,k*scale,g,r.mortality,c)
        n,c=d["closing"],d["carry_out"]
        if scale==1 and option=="base":
            assert (n,c)==(r.closing,r.carry_out)
        out.append((n,c))
    return out


def report(write):
    grids,local,pairs,summary,demography=[],[],[],[],[]
    for (seed,ice),rows in inputs().items():
        a = rows[0]
        zero=first(rows,lambda r:not r.closing)
        loss=next(x for x in rows if x.tick==zero)
        limits = dict(seed=seed,ice=ice)
        for option in ("base","noEntryCarry","noPhoto","noPhotoK","noPhotoRate"):
            for scale in ((1,10,100,1000) if option=="base" else (1,)):
                trace=eco(rows,scale,option)
                demography.append(dict(**limits,rule=option,scale=scale,
                    changed=next((x.tick for x,v in zip(rows,trace)
                                  if 1000*v[0]+v[1]!=scale*(1000*x.closing+x.carry_out)),None),
                    first_zero=next((x.tick for x,v in zip(rows,trace) if v[0]==0),None),
                    count512=trace[-1][0],carry512=trace[-1][1]))
        for scale in (0,1,10,100,1000):
            for m in ((1,4,16,64) if seed==42 else (1,4,16)):
                trace=history(rows,scale,m)
                final=trace[-1][1]
                grids.append(dict(**limits,scale=scale,cohort=4/scale if scale else 0.,steps=m,
                    entry=a.tick,sdk_zero=zero,
                    zero=next((b.tick for b,s,*_ in trace if not s.live),None),
                    at_sdk_zero=trace[zero-a.tick][1].live,
                    minimum=min(x[1].live for x in trace),final=final.live,
                    used_J=fsum(x[2].maintenance+x[2].construction for x in trace),
                    max_C_error=max(x[4] for x in trace),max_J_error=max(x[5] for x in trace)))
                if scale==1 and m==16:
                    details=list(local_detail(rows,trace))
                    local.extend(details)
                    z=details[zero-a.tick]
                    summary.append(dict(**limits,entry=a.tick,photo=first(rows,lambda r:r.photo47>0),
                        dry=first(rows,lambda r:r.water==0),end_paths=first(rows,lambda r:not r.paths),
                        end_supplied=first(rows,lambda r:not r.supplied_paths),
                        underfunded=first(rows,lambda r:r.shortfall>0),
                        last_one=next(r.tick for r in reversed(rows) if r.closing>1)+1
                                 if any(r.closing>1 for r in rows) else a.tick,
                        first_zero=zero,live_zero=first(rows,lambda r:not r.live),
                        reentry=first(rows,lambda r:r.tick>zero and r.closing>0),
                        water=loss.water,K=loss.K,carry_in=loss.carry_in,births=loss.births,
                        deaths=loss.deaths,carry_out=loss.carry_out,global_N=loss.global_N,
                        other47=loss.photo47,work_J=loss.potential_J,live_at_zero=z["C2_live"],
                        C2_zero=grids[-1]["zero"],C2_final=final.live,
                        first_mass_gap=next((d["tick"] for d in details if abs(d["sdk_live"]-d["C2_live"])>1e-8),None),
                        first_count_gap=next((d["tick"] for d in details if d["sdk_N"]!=d["C2_N"]),None)))
        windows=[(r.tick,1.,r.potential_J,r.water/1000) for r in rows[1:]]
        for x in paired(Stock(a.X,a.live,a.transferred-a.live),windows,a.X,4.,16,packet_pair=False):
            pairs.append(dict(**limits,**x))
    for name,data in [("summary",summary),("local",local),("grid",grids),("paired",pairs),
                       ("demography",demography)]:
        save(name,data,write)


def published(path):
    with (HERE/"grid.csv").open() as f:
        ours = {(r["ice"],float(r["cohort"]),r["steps"]):r for r in csv.DictReader(f)
                if r["seed"]=="42" and int(r["scale"]) and int(r["steps"]) in (16,64)}
    with path.open() as f:
        ref=[r for r in csv.DictReader(f) if r["cold"]=="1"]
    assert len(ours)==len(ref)==16
    for r in ref:
        x=ours.pop((r["ice"],float(r["cohort_mmolC"]),r["substeps"]))
        assert (r["founders"],r["sdkFirstZero"],r["budgetFirstZero"])==(x["entry"],x["sdk_zero"],x["zero"])
        assert abs(float(r["finalLive_mmolC"])-float(x["final"]))<1e-8
    print("16 full cold rows agree with published reference")


if __name__=="__main__":
    if not __debug__:
        raise SystemExit("Enable assertions")
    report("--write" in sys.argv)
    if "--published" in sys.argv:
        import os
        published(Path(os.environ["COLD_ROOT"])/"docs/cold-cohorts.csv")
