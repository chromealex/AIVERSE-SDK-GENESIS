"""Read-only microenvironment snapshots. No climate, phase or reaction solver."""
import csv
import sys
from dataclasses import dataclass
from enum import Enum
from math import isfinite
from pathlib import Path
from typing import Optional, Tuple


class Site(str, Enum):
    WATER = 'open_water'
    SEDIMENT = 'sediment'
    MINERAL = 'mineral_surface'
    VOID = 'geological_cavity'
    INTERFACE = 'phase_interface'
    THERMAL = 'geothermal'
    POOL = 'isolated_pool'
    ICE = 'ice'
    BRINE = 'brine'


def natural(n):
    if type(n) is not int or n < 0:
        raise ValueError("expected nonnegative integer")
    return n


@dataclass(frozen=True)
class Interval:
    low: float
    high: float

    def __post_init__(self):
        if not (isfinite(self.high) and 0 <= self.low <= self.high):
            raise ValueError("invalid physical interval")


@dataclass(frozen=True)
class Boundary:
    source: str
    tick: int
    k: Optional[int] = None  # None when no SDK region correspondence exists
    temperature_k: Optional[Interval] = None
    pressure_pa: Optional[Interval] = None
    oxygen_ppm: Optional[int] = None
    liquid: Optional[int] = None  # water availability index, never a mass
    ice_mg: Optional[int] = None
    ammonia: Optional[int] = None
    methane: Optional[int] = None
    dissolved_p_mmol: Optional[int] = None
    work_uj: Optional[int] = None  # explicit grant, never inferred from incident heat

    def __post_init__(self):
        natural(self.tick)
        if not self.source or (self.k is not None and natural(self.k) >= 64):
            raise ValueError("invalid source or region")
        for interval in self.temperature_k, self.pressure_pa:
            if interval is not None and not isinstance(interval, Interval):
                raise ValueError("expected an interval")
        if self.temperature_k is not None and self.temperature_k.low <= 0:
            raise ValueError("invalid temperature")
        if self.oxygen_ppm is not None and natural(self.oxygen_ppm) > 10**6:
            raise ValueError("invalid mole fraction")
        for index in (self.liquid, self.ammonia, self.methane):
            if index is not None and natural(index) > 1000:
                raise ValueError("invalid availability index")
        for n in self.ice_mg, self.dissolved_p_mmol, self.work_uj:
            if n is not None:
                natural(n)


@dataclass(frozen=True)
class Patch:
    uid: str
    kind: Site
    local: Boundary  # explicit local inputs, can differ from the parent
    begin: int
    end: Optional[int]  # exclusive, None = unknown
    observed: Optional[bool] = None  # geometry supplied by owner, not inferred

    def __post_init__(self):
        natural(self.begin)
        if not self.uid or not isinstance(self.kind, Site):
            raise ValueError("invalid site")
        if self.end is not None and natural(self.end) <= self.begin:
            raise ValueError("empty lifetime")
        if self.observed is not None and type(self.observed) is not bool:
            raise ValueError("geometry must be explicit or unknown")

    def status(self):
        if self.local.tick < self.begin or (self.end is not None and self.local.tick >= self.end):
            return "inactive"
        if self.observed is False:
            return "absent"
        phase = {Site.WATER: self.local.liquid, Site.POOL: self.local.liquid,
                 Site.ICE: self.local.ice_mg, Site.BRINE: self.local.liquid}.get(self.kind, 1)
        if phase == 0:
            return "phase_missing"
        if self.observed is None or phase is None:
            return "unknown"
        return "present"


@dataclass(frozen=True)
class Budget:
    """One owner's separate, explicitly allocated opening balances."""
    water_mg: int
    p_mmol: int
    work_uj: int
    heat_uj: int

    def __post_init__(self):
        for v in self.values():
            natural(v)

    def values(self):
        return self.water_mg, self.p_mmol, self.work_uj, self.heat_uj


@dataclass(frozen=True)
class Request:
    patch: Patch
    opening: Budget
    inward: Budget
    outward: Budget


def check_allocation(view: Boundary, opening: Budget):
    if view.k is None or view.dissolved_p_mmol is None or view.work_uj is None:
        raise ValueError("missing region, P or work authorization")
    if opening.p_mmol > view.dissolved_p_mmol or opening.work_uj > view.work_uj:
        raise ValueError("opening allocation exceeds owner balance")


def settle(parent: Boundary, opening: Budget, requests: Tuple[Request, ...]):
    """Atomic sandbox preview. Failed requests cannot mutate either owner."""
    check_allocation(parent, opening)
    remaining = list(opening.values())
    returned = [0] * len(remaining)
    patches = {}
    for r in requests:
        p = r.patch
        if p.uid in patches or p.status() != "present":
            raise ValueError("duplicate or unconfirmed patch")
        if (p.local.k, p.local.tick) != (parent.k, parent.tick):
            raise ValueError("stale or foreign snapshot")
        check_allocation(p.local, r.opening)
        final = []
        for i, (n, debit, credit) in enumerate(zip(r.opening.values(),
                                                 r.outward.values(), r.inward.values())):
            remaining[i] = natural(remaining[i] - credit)
            returned[i] += debit
            final.append(natural(n - debit) + credit)
        patches[p.uid] = Budget(*final)
    return Budget(*(a + b for a, b in zip(remaining, returned))), patches


def scenarios():
    # Keep these two results separate. The independent clocks have no join key.
    research = Path(__file__).resolve().parents[1]
    with (research / 'atmospheric-physics/results/cases.csv').open() as f:
        ts = float(next(r for r in csv.DictReader(f) if r['test'] == 'earth')['Ts_K'])
    with (research / 'planetary/ice-albedo/history.csv').open() as f:
        r = next(r for r in csv.DictReader(f) if r['feedbackPermille'] == r['tick'] == '0')
        t, p = int(r['region47MilliK']) / 1000, int(r['pressurePa'])
    return {
        'modern_earth': (Boundary('C1/earth', 0, temperature_k=Interval(ts, ts)), {}),
        'early_earth': (Boundary('C3/0', 0, 46, Interval(t, t), Interval(p, p),
                                 liquid=int(r['region47Liquid'])), {}),
        'anoxic': (Boundary('fixture', 0, 46, oxygen_ppm=0, liquid=1000),
                   {Site.MINERAL: True, Site.SEDIMENT: True}),
        'ocean_world': (Boundary('fixture', 0, 46, liquid=1000),
                        {Site.WATER: True, Site.POOL: False, Site.INTERFACE: True}),
        'subice': (Boundary('fixture', 0, 46, liquid=500, ice_mg=100),
                   {Site.WATER: False, Site.ICE: True, Site.INTERFACE: True}),
        'dry': (Boundary('fixture', 0, 14, liquid=0), {Site.VOID: True}),
        'alternative': (Boundary('fixture', 0, temperature_k=Interval(230, 230),
                                  pressure_pa=Interval(101325, 101325), liquid=0,
                                  ammonia=500), {}),
        'giant_layer': (Boundary('fixture', 0), {}),
        'no_free_work': (Boundary('fixture', 0, 46, liquid=1000, work_uj=0),
                         {Site.WATER: True, Site.THERMAL: True})
    }


def matrix(out):
    table = csv.writer(out, lineterminator='\n')
    table.writerow(('context', 'site', 'source', 'k', 'tick', 'K_low', 'K_high',
                    'Pa_low', 'Pa_high', 'O2_ppm', 'water_index', 'ice_mg', 'NH3_index',
                    'CH4_index', 'P_mmol', 'work_uJ', 'geometry', 'status'))

    def bounds(interval):
        return (interval.low, interval.high) if interval else (None, None)

    for name, (s, flags) in scenarios().items():
        for kind in Site:
            site = Patch(kind.value, kind, s, 0, None, flags.get(kind))
            table.writerow((name, kind.value, s.source, s.k, s.tick, *bounds(s.temperature_k),
                            *bounds(s.pressure_pa), s.oxygen_ppm, s.liquid, s.ice_mg,
                            s.ammonia, s.methane, s.dissolved_p_mmol, s.work_uj,
                            site.observed, site.status()))


if __name__ == '__main__':
    matrix(sys.stdout)
