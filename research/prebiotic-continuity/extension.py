"""Post-registration a92b3fb. No change to the original decision criterion."""
import cmath
import math
import sys
from kernel import simulate, save, project, model
from series import ledger


def fixed(broken):
    # A and B pair totals. S=A+B, D=A-B. Solve only the upper broken branch.
    def rhs(s):
        decay = 0.16 + 0.04*model.barrier(s)
        if broken:
            return 1.6*s*(1-s)-decay
        return 0.8*(1-s)*(0.14+s*s)-decay*s
    lo, hi = 0.5, 1.
    assert rhs(lo)>0>rhs(hi)
    for _ in range(60):
        mid = (lo+hi)/2
        if rhs(mid)>0:
            lo=mid
        else:
            hi=mid
    s=(lo+hi)/2
    d=broken*math.sqrt(s*s-0.14)
    f=1-s
    z=0.14+s*s+d*d
    assert f*z<0.5
    k=0.16+0.04*model.barrier(s)
    kp=0.04*0.32*s/(0.16+s*s)**2
    a=0.8*(2*s*f-z)-k-s*kp
    b=1.6*f*d
    c=(1.6*(1-2*s)-kp)*d
    e=1.6*f*s-k
    root=cmath.sqrt((a-e)**2+4*b*c)
    radii=[abs(1+(a+e+v*root)/16) for v in (1,-1)]
    radii.extend(abs(1-(k+1.6*f*(s+v*d))/8) for v in (1,-1))
    residual=max(abs(0.8*f*z-k*s),abs(e*d))
    assert residual<1e-12
    return dict(branch=broken,S=s,D=d,residual=residual,radius=max(radii),
                within_A=radii[2],within_B=radii[3])


def main(write):
    bins, budgets, gaps, cache = [], [], [], {}
    for mode in ("centre","average"):
        for n in (8,16,32,64):
            hist=[]
            for frame in simulate("open",5,n,32,512,exact=mode=="average"):
                t,x,_,_,drift=frame
                s=project([sum(r[1:]) for r in x],0)
                d=project([r[1]+r[2]-r[3]-r[4] for r in x],0)
                hist.append((sum(s)/8,s,d))
                if t<=256 or t in (384,512):
                    for i,(v,u) in enumerate(zip(s,d)):
                        bins.append(dict(mode=mode,n=n,time=t,bin=i,bound=v,signed=u,
                                         share_A=(1+u/v)/2 if v else None))
            budgets.append(ledger(dict(mode=mode,n=n),frame))
            cache[mode,n]=hist
            refs = [(mode,n//2)] if n>8 else []
            if mode=="average":
                refs.append(("centre",n))
            for source,coarse in refs:
                alt=cache[source,coarse]
                def worst(t):
                    delta=[abs(a-b) for a,b in zip(hist[t][1],alt[t][1])]
                    return delta.index(max(delta)),max(delta)
                for end in (64,128,512):
                    diffs=[abs(x[0]-y[0]) for x,y in zip(hist[:end+1],alt)]
                    peak=diffs.index(max(diffs))
                    gaps.append(dict(source=source,mode=mode,n0=coarse,n=n,end=end,
                                     max_bound=max(diffs),at=peak,peak_bin=worst(peak)[0],
                                     local=worst(peak)[1],final=diffs[-1],end_bin=worst(end)[0],
                                     end_local=worst(end)[1],opposite=sum(a*b<0 for a,b in
                                     zip(hist[end][2],alt[end][2]))))
    save("bins.csv",bins,write)
    save("extended.csv",gaps,write)
    save("long_budget.csv",budgets,write)
    save("stability.csv",[fixed(v) for v in (0,1,-1)],write)


if __name__=="__main__":
    main("--write" in sys.argv)
