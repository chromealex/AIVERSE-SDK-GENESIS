"""Cross the two flux laws at fixed recorded boundaries, without fitting rates."""
from math import floor, expm1, fsum
import sys
from replay import inputs, first, save, eco, Stock, Rates, Flux, integrate, check, step

P = Rates()
Q = 4.


def start(a, funding):
    # A numerical residual is not SDK matter. Funding it is a separate intervention.
    b = a.live
    total = a.transferred
    if funding=="fundCarry":
        b += Q*a.carry_out/1000
    elif funding=="global":
        total = b+a.detritus
    elif funding=="admitted":
        b = Q*a.added
    else:
        assert funding=="founder"
    assert Q <= b <= total and a.founder==a.live
    return Stock(a.X,b,total-b)


def cross(s,r,ref,birth,death):
    """One ecological window. Return unsupported subcohort carbon to debris."""
    x,b,d,z,c=s
    n=floor(b/Q)
    w=r.potential_J
    wet=r.water/1000
    accessible=w*x/(x+ref) if wet else 0.
    need=P.upkeep*b
    service=min(need,accessible)
    proposed=step(n,r.K,r.growth,r.mortality)
    raw_birth=Q*proposed["births"]/1000 if birth=="E" else b*P.growth*wet
    gain=min(x,raw_birth,(accessible-service)/P.synthesis)
    if death=="E":
        loss=Q*proposed["deaths"]/1000
        pending=0.
    else:
        hazard=P.loss+P.shortfall*(1-service/need if need else 0.)
        event=c-n*expm1(-hazard)
        loss=Q*floor(event)
        pending=event-floor(event)
    assert loss<=b+1e-10
    live=b+gain-loss
    if birth==death=="E" and gain==raw_birth:
        # Exact SDK lattice when its birth request is affordable and the current
        # stock lies on that lattice. Prevent a binary roundoff crossing an integer.
        index=round(1000*b/Q)
        if abs(1000*b/Q-index)<1e-8:
            live=Q*(index+proposed["births"]-proposed["deaths"])/1000
    tail=0.
    if live<Q or (death=="C" and loss==n*Q):
        tail=live
        loss+=tail
        live=pending=0.
    rate=P.recycle+P.burial
    removed=-d*expm1(-rate) if wet else 0.
    returned=removed*(P.recycle/rate)
    buried=removed-returned
    out=Stock(x-gain+returned,live,d-removed+loss,z+buried,pending)
    cost=gain*P.synthesis
    heat=service+gain*(P.synthesis-P.stored)+returned*P.stored
    flux=Flux(gain,loss,returned,buried,service,cost,max(0.,w-service-cost),heat)
    check(s,out,flux,w,P)
    if birth==death=="C":
        original,f=integrate(s,1.,w,wet,ref,quantum=Q)
        assert out==original and flux==f
    return out,flux,raw_birth-gain,tail


def run(rows, funding, birth, death, m=1, boundary="post", reference=None):
    a=rows[0]
    initial=s=start(a,funding)
    ref=a.X
    states=[initial]
    full=Flux()
    first_limit=zero=changed=None
    current_work=tail_total=short=0.
    maxc=maxj=0.
    clips=0
    sdk=eco(rows,option="base" if funding=="fundCarry" else "noEntryCarry")
    detail=[]
    for i,r in enumerate(rows[1:],1):
        before=s
        work=r.potential_J
        if boundary=="preMembrane":
            work=r.local_J-r.copy_J
        if m==1:
            assert boundary=="post"
            s,f,clip,tail=cross(s,r,ref,birth,death)
            if clip>1e-10:
                clips+=1
                first_limit=first_limit or r.tick
            tail_total+=tail
            if birth==death=="E" and not clips and funding!="admitted":
                n,residue=sdk[i]
                assert floor(s.live/Q)==n
                if n:
                    assert abs(s.live-Q*(n+residue/1000))<1e-8
        else:
            assert birth==death=="C"
            s,f=integrate(s,1.,work,r.water/1000,ref,quantum=Q,steps=m)
        states.append(s)
        if s.live==0 and zero is None:
            zero=r.tick
        assert before.live or not s.live
        full+=f
        current_work+=work
        dc,de=check(initial,s,full,current_work,P)
        maxc,maxj=max(maxc,dc),max(maxj,de)
        if m==1:
            short+=max(0.,P.upkeep*before.live-f.maintenance)
            detail.append(dict(seed=r.seed,ice=r.ice,tick=r.tick,start=funding,law=birth+death,
                        open_C=before.live,close_C=s.live,n=floor(s.live/Q),X=s.available,D=s.debris,Z=s.buried,
                        gain_C=f.growth,loss_C=f.loss,tail_in_loss_C=tail,unfunded_growth_C=clip,
                        carry_loss=s.carry,work_J=work,service_J=f.maintenance,construction_J=f.construction,
                        heat_J=f.heat,unused_J=f.unused,return_C=f.returned,burial_C=f.buried))
    if reference:
        changed=next((r.tick for r,u,v in zip(rows,states,reference,strict=True) if abs(u.live-v.live)>1e-8),None)
    result=dict(seed=a.seed,ice=a.ice,start=funding,law=birth+death,steps=m,boundary=boundary,
                X0=initial.available,B0=initial.live,D0=initial.debris,changed_from_CC=changed,
                first_zero=zero,final_live=s.live,min_live=min(x.live for x in states),
                first_growth_limit=first_limit if m==1 else "",limited_windows=clips if m==1 else "",
                returned_tail_C=tail_total if m==1 else "",short_service_J=short if m==1 else "",
                growth_C=full.growth,loss_C=full.loss,service_J=full.maintenance,build_J=full.construction,
                max_C_error=maxc,max_J_error=maxj)
    return states,result,detail


def compare(write):
    summary,all_steps,probes=[],[],[]
    for pair,rows in inputs().items():
        a=rows[0]
        for m in [1,16]:
            baseline=run(rows,"founder","C","C",m)[0]
            tests=[("founder","post"),("fundCarry","post"),("global","post"),("admitted","post")]
            if m==16:
                tests.append(("founder","preMembrane"))
            for funding,boundary in tests:
                for law in (("CC","CE","EC","EE") if m==1 else ("CC",)):
                    states,result,detail=run(rows,funding,*law,m,boundary,baseline)
                    summary.append(result)
                    if m==1 and funding in ("founder","fundCarry"):
                        all_steps.extend(detail)
        # One-window reset for each *observed* opening. Charge neither past work nor an
        # unobserved lifetime. Actual label can fall short of the count-based quota.
        for prev,r in zip(rows,rows[1:]):
            if not prev.closing:
                continue
            for match in ("quota","fundCarry"):
                b=Q*prev.closing+(Q*prev.carry_out/1000 if match=="fundCarry" else 0)
                # Same total in all four operators. X is the last observed local
                # remainder, detritus is the recorded global pool in a stress test.
                d=prev.detritus+prev.live-b
                assert d>=0
                stock=Stock(prev.X,b,d)
                for law in ("CC","CE","EC","EE"):
                    y,f,clip,tail=cross(stock,r,a.X,*law)
                    if match=="fundCarry" and law=="EE" and clip<1e-10:
                        assert floor(y.live/Q)==r.closing
                    probes.append(dict(seed=r.seed,ice=r.ice,tick=r.tick,match=match,law=law,
                        sdk_open_live=prev.live,sdk_closing=r.closing,sdk_carry=r.carry_out,
                        open_C=b,open_X=prev.X,open_D=d,work_J=r.potential_J,
                        maintenance_J=f.maintenance,build_J=f.construction,loss_C=f.loss,
                        growth_C=f.growth,unpaid_growth_C=clip,tail_C=tail,end_C=y.live,
                        end_N=floor(y.live/Q)))
    for name,records in [("cross",summary),("cross_steps",all_steps),("reset",probes)]:
        save(name,records,write)


if __name__=="__main__":
    if not __debug__:
        raise SystemExit("Enable assertions")
    compare("--write" in sys.argv)
