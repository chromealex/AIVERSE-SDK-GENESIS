"""Separate changes of numerical units from changes of indivisible cohort mass."""
from grid import read,save,trajectory,integrate,Stock,Rates,check,Flux
import sys


def transform(s, factor):
    return Stock(*(v*factor for v in s[:4]),s.carry)


def control(rows, scale, packet):
    ref = list(trajectory(rows,int(packet),16))
    entry,s = ref[0][:2]
    # Numerical carbon unit is 4/scale mmol C. Physical size remains 4 mmol C or continuous.
    unit = 4/scale
    p = Rates()
    param = p._replace(upkeep=p.upkeep*unit,overhead=p.overhead*unit,
                       stored=p.stored*unit,synthesis=p.synthesis*unit)
    largest = energy = 0.
    zero = -1
    state = transform(s,1/unit)
    for r,expected,g,*_ in ref[1:]:
        before = transform(state,unit)
        state,f = integrate(state,1.,r.work,r.wet,entry.available/unit,param,
                            quantum=scale if packet else 0.,steps=16)
        actual = transform(state,unit)
        flux = Flux(*(v*unit for v in f[:4]),*f[4:])
        check(before,actual,flux,r.work,p)
        if actual.live==0 and zero<0:
            zero = r.tick
        largest = max(largest,*(abs(a-b) for a,b in zip(actual[:4],expected[:4])))
        energy = max(energy,*(abs(a-b) for a,b in zip(f[4:],g[4:])))
    assert zero == next((r.tick for r,x,*_ in ref if not x.live),-1)
    assert largest < 1e-8 and energy < 1e-7
    return [int(packet)*4,scale,unit,zero,actual.live,largest,energy]


if __name__=="__main__":
    if not __debug__:
        raise SystemExit("Enable assertions")
    out = ["case fixed_packet_C scale unit_mmol first_zero final_live_C max_stock_error_C max_work_error_J".split()]
    for (name,seed,region),rows in read().items():
        if (seed,region)==(42,47):
            for packet in (False,True):
                for scale in (1,10,100,1000):
                    out.append([name,*control(rows,scale,packet)])
    save("units",out,"--write" in sys.argv)
