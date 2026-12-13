"""Prespecified matrices. All comparisons retain failed and undefined cases."""
import math
import sys
from random import Random
from kernel import SEEDS, correlation, simulate, measure, save, model


def ledger(metadata, final):
    t, _, values, peak, drift = final
    return dict(**metadata, end=t, input=values[0], heat=values[1], formed=values[2],
                lost=values[3], net_to_first=values[4], gross=values[5], **peak, drift32=drift)


def grid(write):
    rows, ledgers, trials = [], [], {}
    for seed in SEEDS:
        for n in (8,16,32):
            trials[seed,n,32,0,0,"RD"] = 256 if seed==5 else 128
    for n in (8,16,32,64):
        for rate, shift, boundary, order in [(32,0,0,"RD"), (16,0,0,"RD"), (64,0,0,"RD"),
                                              (32,0.5,0,"RD"), (32,0,0.125,"RD"), (32,0,0,"DR")]:
            trials[5,n,rate,shift,boundary,order] = 256
    trials[5,16,32,0,0,"reverse"] = 256
    for (seed,n,rate,shift,boundary,order),end in trials.items():
        key = dict(seed=seed,n=n,rate=rate,shift=shift,boundary=boundary,order=order)
        ref = order=="RD" and n<=32 and rate==32 and not shift and not boundary
        for frame in simulate("open",seed,n,rate,end,shift,boundary,
                              "DR" if order=="DR" else "RD",reverse=order=="reverse",reference=ref):
            rows.append(dict(**key,time=frame[0],**measure(frame[1],shift),drift32=frame[4]))
        ledgers.append(ledger(key,frame))
    save("convergence.csv",rows,write)
    save("grid_budget.csv",ledgers,write)
    groups = {}
    for r in rows:
        k = tuple(r[name] for name in ("seed","n","rate","shift","boundary","order"))
        groups.setdefault(k,[]).append(r)
    diffs = []
    for key, series in groups.items():
        seed,n,rate,shift,boundary,order = key
        a = (seed,n,32,0,0,"RD")
        if key == a:
            if n==8:
                continue
            a = (seed,n//2,32,0,0,"RD")
        other = groups[a]
        for end in (64,128,256):
            if end>=len(series):
                continue
            def gap(field):
                return max(abs(x[field]-y[field])
                           for x,y in zip(series[1:end+1],other[1:end+1]))
            peak = gap("bound")
            diffs.append(dict(seed=seed,n0=a[1],n=n,rate=rate,shift=shift,boundary=boundary,
                              order=order,end=end,max_bound=peak,within=int(peak<=0.01),
                              final=series[end]["bound"]-other[end]["bound"],local=gap("local"),
                              bin_max=max(gap("bin"+str(i)) for i in range(8)),
                              contrast=gap("contrast"),alt02=gap("alt02"),alt03=gap("alt03"),
                              sign_change=int(series[end]["signed"]*other[end]["signed"]<0)))
    save("comparisons.csv",diffs,write)


def memory(write):
    rows, ledgers = [], []
    cases = "A B constant linearA linearB resetA resetB initA initB pulseA pulseB uniform sweep64 sweep128 dip cut"
    for seed in SEEDS:
        for case in cases.split():
            key = dict(seed=seed,case=case)
            recent = []
            for frame in simulate(case,seed,flat=True,end=256):
                t,x,values,_,drift = frame
                obs = measure(x,0)
                S = [sum(r[1:]) for r in x]
                recent.append(obs['signed'])
                recent = recent[-33:]
                rows.append(dict(**key,time=t,signed=obs["signed"],bound=obs["bound"],
                                 contrast=obs["contrast"],drift32=drift,
                                 space=correlation(S,S[1:]+S[:1]),
                                 lag=correlation(recent[:-1],recent[1:]) if t>=32 else None,
                                 work=values[0],heat=values[1]))
            ledgers.append(ledger(key,frame))
    save("memory.csv",rows,write)
    save("memory_budget.csv",ledgers,write)
    pairs = {(r['seed'],r['case'],r['time']):r["signed"] for r in rows}
    tests = []
    for t in (8,32,64,128,256):
        d = [pairs[i,"A",t]-pairs[i,"B",t] for i in SEEDS]
        plus,minus = sum(x>0 for x in d), sum(x<0 for x in d)
        n = plus+minus
        p = min(1.,2*sum(math.comb(n,k) for k in range(min(plus,minus)+1))/2**n)
        tests.append(dict(time=t,plus=plus,minus=minus,ties=len(d)-n,p=p))
    adj = 0
    for i,r in enumerate(sorted(tests,key=lambda x:x["p"])):
        adj = min(1.,max(adj,r["p"]*(len(tests)-i)))
        r["holm"] = adj
    save("sign.csv",tests,write)


def spatial(write):
    rows=[]
    for seed in SEEDS:
        for case in "open gradient uniform off linear porous random constant".split():
            state=model.start(case,seed)
            system=model.Dynamics(state)
            for _ in range(512):
                system.advance(state)
            s=[sum(r[1:]) for r in state.cells]
            spread=math.sqrt(sum((v-sum(s)/16)**2 for v in s)/16)
            corr=correlation(s,system.gradient)
            lag=correlation(s,s[1:]+s[:1])
            rng=Random(1000+seed)
            extreme=None
            if lag is not None:
                count=0
                for _ in range(199):
                    rng.shuffle(s)
                    count+=correlation(s,s[1:]+s[:1])>=lag
                extreme=(count+1)/200
            rows.append(dict(case=case,seed=seed,spread=spread,neighbor=lag,
                             corr_power=corr,residual=spread*math.sqrt(max(0,1-(corr or 0)**2)),
                             permutation_tail=extreme))
    save("order.csv",rows,write)


def disturbances(write):
    rows, ledgers = [], []
    cases = "open season trend temperature dry move ice local aerosol impact reset liquid days"
    for seed in SEEDS:
        for case in cases.split():
            history = list(simulate(case,seed,end=96))
            if case=="open":
                control = history
            def composition(frame):
                return [sum(r[j] for r in frame[1])/16 for j in range(1,5)]
            before=composition(control[32])
            affected = [composition(f) for f in history[32:]]
            distances = [sum(abs(a-b) for a,b in zip(v,composition(c)))/2
                         for v,c in zip(affected,control[32:])]
            last=affected[-1]
            loss=[i for i,v in enumerate(affected) if not sum(v)]
            count=sum(sum(v)>=0.35 for v in affected)
            rows.append(dict(seed=seed,case=case,min_bound=min(map(sum,affected)),final=sum(last),
                             occupied=count/65,peak_dist=max(distances),final_dist=distances[-1],
                             zero_frames=len(loss),returned=int(any(sum(x)>0 for x in affected[loss[-1]+1:])) if loss else None,
                             signed=sum(last[:2])-sum(last[2:]),
                             similarity=1-sum(abs(a/sum(before)-b/sum(last)) for a,b in zip(before,last))/2 if sum(last) else None,
                             continuity="unknown" if not loss else "broken"))
            ledgers.append(ledger(dict(seed=seed,case=case),history[-1]))
    save("disturbances.csv",rows,write)
    save("disturbance_budget.csv",ledgers,write)


if __name__=="__main__":
    for job in (grid,memory,spatial,disturbances):
        if job.__name__ in sys.argv or not any(a.isalpha() for a in sys.argv[1:]):
            job("--write" in sys.argv)
