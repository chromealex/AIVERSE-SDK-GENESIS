"""One abstract carbon compartment. No imports from the engine and no hidden forcing."""
from math import exp, expm1, floor, isfinite
from typing import NamedTuple


class Rates(NamedTuple):
    # Synthetic test values only. Years, mmol C, J. No fitted biological parameters.
    growth: float = .25
    loss: float = .1
    shortfall: float = .2
    recycle: float = .1
    burial: float = .01
    upkeep: float = 10.
    overhead: float = 0.
    synthesis: float = 200.
    stored: float = 100.

    def validate(self):
        if not all(isfinite(x) and x >= 0 for x in self) or not (
                self.synthesis >= self.stored > 0 and self.upkeep > 0 and self.loss > 0):
            raise ValueError("Invalid nonnegative rate or inconsistent energy")


class Stock(NamedTuple):
    available: float
    live: float
    debris: float
    buried: float = 0.
    carry: float = 0.  # residual expected number of packet losses, never a carbon stock


class Flux(NamedTuple):
    growth: float = 0.
    loss: float = 0.
    returned: float = 0.
    buried: float = 0.
    maintenance: float = 0.
    construction: float = 0.
    unused: float = 0.
    heat: float = 0.

    def __add__(self, other):
        return Flux(*(a+b for a, b in zip(self, other)))


def check(before, after, f, joules, p):
    b, a = before, after
    if not all(isfinite(x) and x >= 0 for x in (*b,*a,*f,joules)) or max(b.carry,a.carry) >= 1:
        raise ArithmeticError("Invalid pool, flux or residual")
    carbon = max(abs(a.live-b.live-f.growth+f.loss),
                 abs(a.available-b.available+f.growth-f.returned),
                 abs(a.debris-b.debris-f.loss+f.returned+f.buried),
                 abs(a.buried-b.buried-f.buried), abs(sum(a[:4])-sum(b[:4])))
    # Energy in debris and buried carbon remains in the domain.
    energy = max(abs(joules - f.unused - f.maintenance - f.construction),
                 abs(joules - f.unused - f.heat - p.stored*sum(a[i]-b[i] for i in (1,2,3))),
                 abs(f.construction-p.synthesis*f.growth))
    if carbon > 1e-8 or energy > 1e-7:
        raise ArithmeticError((carbon, energy))
    return carbon, energy


def capacity(s, power, wet, reference, p):
    """Instantaneous maintenance plus replacement support in mmol C, not a population cap."""
    if not wet:
        return 0.
    accessible = power * s.available/(s.available+reference)
    return accessible/(p.upkeep+p.overhead+p.loss*p.synthesis)


def advance(s, years, power, wet, reference, p=Rates(), quantum=0.):
    """First-order split, constant boundary power in J/yr. Supply is not banked."""
    p.validate()
    if not (years > 0 and power >= 0 and 0 <= wet <= 1 and reference > 0 and quantum >= 0
            and all(map(isfinite,(years,power,wet,reference,quantum,*s))) and min(s)>=0
            and s.carry < 1 and (quantum or not s.carry)):
        raise ValueError("Invalid boundary or stock")
    x,b,d,z,c = s
    if quantum and 0 < b < quantum:
        raise ValueError("Unfunded packet")
    supplied = power*years
    accessible = supplied*x/(x+reference) if wet else 0.
    need = b*(p.upkeep+p.overhead)*years
    paid = min(need, accessible)
    deficit = 1-paid/need if need else 0.
    growth = min(x, b*p.growth*wet*years, (accessible-paid)/p.synthesis)
    # Loss and decomposition refer only to opening pools. New material enters once.
    hazard = p.loss + p.shortfall*deficit
    fraction = -expm1(-hazard*years)
    if quantum:
        n = floor(b/quantum)
        expected = n*fraction + c
        lost = floor(expected)
        loss = lost*quantum
        c = expected-lost
        if lost >= n:
            # Unfinished material cannot found a new population by itself.
            loss = b+growth
            c = 0.
    else:
        loss = b*fraction
    rate = p.recycle+p.burial
    removed = d*(-expm1(-rate*years)) if wet else 0.
    returned = removed*(p.recycle/rate) if rate else 0.
    buried = removed-returned
    after = Stock(x-growth+returned, b+growth-loss, d-removed+loss, z+buried, c)
    used = growth*p.synthesis
    heat = paid + growth*(p.synthesis-p.stored) + returned*p.stored
    flux = Flux(growth, loss, returned, buried, paid, used, max(0.,supplied-paid-used), heat)
    check(s,after,flux,supplied,p)
    return after,flux


def integrate(s, years, joules, wet, reference, p=Rates(), quantum=0., steps=1):
    if not isinstance(steps,int) or steps < 1 or years <= 0:
        raise ValueError("Invalid time grid")
    state, total = s, Flux()
    for _ in range(steps):
        state,f = advance(state,years/steps,joules/years,wet,reference,p,quantum)
        total += f
    check(s,state,total,joules,p)
    return state,total


def adaptive(s, years, joules, wet, reference, p=Rates(), tol=1e-4, depth=16):
    """Step doubling within a single boundary interval. Continuous state only."""
    if not 0 < tol < 1:
        raise ValueError("Relative tolerance")
    def solve(x,h,w,level):
        coarse,g = integrate(x,h,w,wet,reference,p)
        fine,f = integrate(x,h,w,wet,reference,p,steps=2)
        err = max(abs(a-b)/(1+abs(b)) for a,b in zip((*coarse,*g),(*fine,*f)))
        if err <= tol:
            return fine,f,3
        if not level:
            raise ArithmeticError("Refinement budget exhausted")
        a,u,na = solve(x,h/2,w/2,level-1)
        b,v,nb = solve(a,h/2,w/2,level-1)
        return b,u+v,3+na+nb
    y,f,n = solve(s,years,joules,depth)
    check(s,y,f,joules,p)
    return y,f,n


def dry_span(s, years, p=Rates()):
    """Exact no-water propagator, no work input. Report log survival even after underflow."""
    p.validate()
    if not isfinite(years) or years <= 0 or s.carry or min(s)<0:
        raise ValueError("Continuous dry state required")
    log_ratio = -(p.loss+p.shortfall)*years
    live = s.live*exp(log_ratio)
    loss = s.live-live
    out = Stock(s.available,live,s.debris+loss,s.buried)
    check(s,out,Flux(loss=loss),0.,p)
    return out, log_ratio
