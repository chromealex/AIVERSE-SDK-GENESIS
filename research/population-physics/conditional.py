"""Event mixing only inside the first dry gap, then propagate each funded branch."""
import math
import sys
from grid import read, trajectory, save
from population.budget import Rates, Stock, Flux, integrate, check


def branches(state, n, k):
    # Assign all carbon (including any incomplete packet) equally to the n carriers.
    # No carbon is created if only part of the cohort returns.
    if not 0 <= k <= n or n < 1:
        raise ValueError("Invalid cohort")
    live = state.live*k/n if k<n else state.live
    loss = state.live-live
    out = Stock(state.available,live,state.debris+loss,state.buried)
    check(state,out,Flux(loss=loss),0.,Rates())
    return out


def mixture(rows,scale,steps):
    first = next(r for r in rows if r.founders)
    dry = next(r.tick for r in rows[first.tick:] if not r.wet)
    wet = next(r.tick for r in rows[dry:] if r.wet)
    assert all(r.work==0 for r in rows[dry:wet])
    q = 4/scale
    before = list(trajectory(rows[:dry],scale,steps))[-1][1]
    n = math.floor(before.live/q)
    assert n>0
    # Conditional finite-population law, one synthetic year per boundary.
    p = math.exp(-(Rates().loss+Rates().shortfall)*(wet-dry))
    log_p0 = n*math.log1p(-p)
    prob = math.exp(log_p0)
    active = -math.expm1(log_p0)
    weight = prob
    survival = live = returned = 0.
    k = 0
    while k<n:
        k += 1
        prob *= (n-k+1)*p/(k*(1-p))
        weight += prob
        # The packet-loss accumulator has no meaning in the stochastic gap.
        s = start = branches(before,n,k)
        tally = Flux()
        joules = 0.
        for r in rows[wet:]:
            s,f = integrate(s,1.,r.work,r.wet,first.available,quantum=q,steps=steps)
            tally += f
            joules += r.work
        check(start,s,tally,joules,Rates())
        survival += prob*(s.live>0)
        live += prob*s.live
        returned += prob*tally.returned
        # Remaining binomial weights bounded by a geometric series.
        ratio = (n-k)*p/((k+1)*(1-p))
        if ratio<1 and prob*ratio/(1-ratio) <= 1e-13*active:
            break
    assert abs(weight-1) < 1e-12 and survival <= active+1e-12
    return [scale,steps,dry,wet,before.live,n,p,active,k,survival,live,returned]


def phases(days, work, opening=Stock(8.,4.,0.)):
    s = opening
    f = Flux()
    for wet,j in zip(days,work,strict=True):
        s,g = integrate(s,1/365,j,wet,opening.available)
        f += g
    check(opening,s,f,sum(work),Rates())
    return [s.live,s.available,s.debris,s.buried,f.maintenance,f.construction,f.unused,f.heat]


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Enable assertions")
    write = "--write" in sys.argv
    table = ["case scale steps dry wet before_C packets p_one p_any_at_return last_k p_active512 expected_live512_C positive_branches_returned_C".split()]
    for (name,seed,region),rows in read().items():
        if (seed,region)==(42,47):
            for scale in [1,10,100,1000]:
                for steps in [1,4,16]:
                    table.append([name,*mixture(rows,scale,steps)])
    save("mixture",table,write)
    season = ["case live_C available_C debris_C buried_C maintenance_J construction_J unused_J heat_J".split()]
    water = [1]*180+[0]*185
    work = [1]*180+[0]*185
    for name,w,j in [("aligned",water,work),("shifted",water,work[::-1]),
                     ("mean",[180/365]*365,[180/365]*365)]:
        season.append([name,*phases(w,j)])
    assert season[1][1] > season[2][1] and season[2][-2]==180
    save("season",season,write)
