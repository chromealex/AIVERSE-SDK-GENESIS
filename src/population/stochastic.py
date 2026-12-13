"""Small abstract linear birth–death benchmark. Time is dimensionless."""
from dataclasses import dataclass
from math import exp, expm1, floor, isfinite, log, log1p
from random import Random


@dataclass(frozen=True)
class Process:
    birth: float
    death: float
    duration: float

    def __post_init__(self):
        if not (0 <= self.birth <= 1 and 0 <= self.death <= 1 and 0 <= self.duration <= 64):
            raise ValueError("Rates in [0,1] and duration in [0,64] required")

    def _exposure(self):
        diff = self.birth - self.death
        return -expm1(-diff*self.duration)/diff if diff else self.duration

    def moments(self, n: int):
        """E[N], Var[N] and P[N=0] at the stated horizon."""
        count(n)
        factor = exp((self.birth-self.death)*self.duration)
        x = self._exposure()
        u = self.death*x
        p0 = 1.0 if n == 0 else (0.0 if u == 0 else exp(-n*log1p(1/u)))
        return n*factor, n*(self.birth+self.death)*factor**2*x, p0

    def discrete(self, n: int, steps: int):
        """One competing event per individual per substep, exact branching recurrence."""
        count(n)
        count(steps)
        if not steps:
            raise ValueError("Positive step count required")
        total = self.birth + self.death
        if total == 0:
            return float(n), float(n == 0)
        changed = -expm1(-total * self.duration / steps)
        birth = changed * self.birth / total
        death = changed * self.death / total
        q = 0.0
        for _ in range(steps):
            q = death + (1-changed)*q + birth*q*q
        return n*(1+birth-death)**steps, q**n

    def sample(self, n: int, rng: Random, switch: int | None = None):
        """Exact direct method, optionally preceded by deterministic decline to switch."""
        count(n)
        t = self.duration
        if switch is not None:
            count(switch)
            if switch == 0:
                raise ValueError("Positive switch required")
            if n > switch:
                decay = self.death - self.birth
                if decay <= 0 or t <= log(n/switch)/decay:
                    return n*exp(-decay*t)
                t -= log(n/switch)/decay
                n = switch
        rate = self.birth+self.death
        if rate*n*t*exp(max(0.0, self.birth-self.death)*t) > 1e6:
            raise ValueError("Outside small-ensemble event budget")
        while n and rate and t > 0:
            t -= rng.expovariate(n*rate)
            if t < 0:
                break
            n += 1 if rng.random() < self.birth/rate else -1
        return n

    def hybrid_p0(self, n: int, switch: int):
        count(n)
        count(switch)
        if switch == 0:
            raise ValueError("Positive switch required")
        if n <= switch:
            return self.moments(n)[2]
        if self.birth >= self.death:
            return 0.0
        remaining = max(0.0, self.duration - log(n/switch)/(self.death-self.birth))
        return Process(self.birth, self.death, remaining).moments(switch)[2]


def count(n):
    if type(n) is not int or n < 0:
        raise ValueError("A nonnegative integer count is required")


def project(amount: float, scale: int):
    """Floor in grid units and probability of rounding up. A single terminal readout."""
    count(scale)
    if not scale or not isfinite(amount) or amount < 0:
        raise ValueError("Invalid scale or amount")
    x = amount*scale
    lower = floor(x)
    return lower, x-lower


def rounded(amount: float, scale: int, rng: Random):
    lower, up = project(amount, scale)
    return (lower + (rng.random() < up))/scale


@dataclass(frozen=True)
class Census:
    """Endpoint labels. A residue is never permitted to seed a lineage."""
    active: int = 0
    paused: int = 0
    residue: float = 0.0

    def __post_init__(self):
        count(self.active)
        count(self.paused)
        if not 0 <= self.residue < 1:
            raise ValueError("Expected a subunit residue")

    @property
    def status(self):
        if self.active:
            return "active"
        if self.paused:
            return "paused"
        return "extinct" if not self.residue else "zero_with_residue"

    def resume(self):
        return Census(self.active + self.paused, 0, self.residue)

    def external(self, incoming: int):
        count(incoming)
        return Census(self.active + incoming, self.paused, self.residue)
