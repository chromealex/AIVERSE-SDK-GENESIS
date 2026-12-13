"""Extensive scalar stores. GPU-TWIN: exempt — bounded offline CPU regression only."""
import ctypes as ct
from dataclasses import dataclass
from math import expm1, isfinite, fsum
from pathlib import Path
import os

import adapter

DAY, YEAR = 86400, 31557600
R = 35.16504/35000
CP, LF = 4000., 329928.5
SPECIES = ("DIC", "TA", "O2", "P", "Si", "N", "tag")
D = ct.c_double


def require(ok, msg):
    if not ok:
        raise ValueError(msg)


def mix_fraction(K_m2s, dt_s, dz_m):
    require(isfinite(K_m2s+dt_s+dz_m) and K_m2s >= 0 and dt_s >= 0 and dz_m > 0, "mixing")
    return -.5*expm1(-2*K_m2s*dt_s/dz_m**2)


class Native:
    def __init__(self, mode):
        self.lib = ct.CDLL(str(Path(os.environ["BUILD_ROOT"])/f"hydro{mode}.so"))
        require(self.lib.mode_id() == mode, "SDK mode")
        self.lib.phase.argtypes = [D, D, ct.POINTER(D)]
        self.lib.row.restype = ct.c_ulonglong
        for name, count in (("rho", 2), ("charge", 6)):
            func = getattr(self.lib, name)
            func.argtypes, func.restype = [D]*count, D

    def phase(self, sp, h):
        out = (D*2)()
        code = self.lib.phase(sp, h, out)
        require(code != -2, "mineral_model_required")
        require(code == 0, "outside POLY3")
        return tuple(out)


@dataclass(frozen=True)
class Window:
    run: str
    start: int
    end: int
    sub: int
    epoch: float
    seconds_per_year: int
    source: str

    def __post_init__(self):
        require(bool(self.run and self.source) and isfinite(self.epoch) and
                all(type(x) is int for x in (self.start, self.end, self.sub, self.seconds_per_year))
                and 0 <= self.start < self.end and self.seconds_per_year > 0
                and self.sub > 0 and not (self.end-self.start) % self.sub, "clock")

    @property
    def key(self):
        return f"{self.run}/{self.start}-{self.end}"

    def year(self, time):
        require(self.start <= time <= self.end, "timestamp")
        return self.epoch+time/self.seconds_per_year

    def consume(self, source, receiver, amount, used):
        # A given channel has a single ordered timeline independent of subcycling.
        key = (self.run, source, receiver)
        require(used.get(key, 0) == self.start and source != receiver and isfinite(amount),
                "duplicate, missing or overlapping interval")
        used[key] = self.end
        dt = (self.end-self.start)//self.sub
        value = amount/self.sub
        return [(self.start+i*dt, self.start+(i+1)*dt,
                 value if i < self.sub-1 else amount-value*i) for i in range(self.sub)]


def interval(name, seconds, sub=1):
    return Window(name, 0, seconds, sub, 0., YEAR, "C3-Julian-365.25d")


def ocean(mass, t, sp, tag=0.):
    # Synthetic standard composition. Absolute mole inventories, TA mol charge.
    salt = mass*sp*R
    return dict(water=mass-salt, salt=salt, H=CP*t*mass, DIC=.00205*mass, TA=.0023*mass,
                O2=.0002*mass, P=.000002*mass, Si=.000010*mass, N=.000012*mass, tag=tag)


def state(sdk, box):
    m = box["water"]+box["salt"]
    require(m > 0, "dry")
    sp = box["salt"]/R/m
    t, x = sdk.phase(sp, box["H"]/m)
    ice = x*m
    kg = m-ice
    actual = box["salt"]/R/kg
    density = sdk.lib.rho(actual, t)
    # A transport reference only for negative T or brine. Never submit to EOS-80.
    valid = isfinite(density)
    return dict(T=t, SP=actual, liquidSolutionKg=kg, liquid_kg=box["water"]-ice,
                ice_kg=ice, salt_kg=box["salt"], rho=density if valid else 1028.,
                eos="EOS80" if valid else "reference_only", phase="brine" if ice else "liquid")


def parcel(box, st, mass):
    require(0 <= mass <= st["liquidSolutionKg"], "overdraw")
    frac = mass/st["liquidSolutionKg"]
    packet = {k:v*frac for k, v in box.items()}
    packet.update(water=st["liquid_kg"]*frac, H=mass*CP*st["T"])
    return packet


def totals(boxes):
    return {k:fsum(b[k] for b in boxes.values()) for k in next(iter(boxes.values()))}


def residual(before, after):
    a, b = totals(before), totals(after)
    return {k:abs(a[k]-b[k])/max(1., fsum(abs(x[k]) for x in before.values()),
                                  fsum(abs(x[k]) for x in after.values())) for k in a}


def commit(boxes, transfers):
    """Simultaneous old-state fluxes, no borrowing an incoming parcel."""
    result = {k:b.copy() for k,b in boxes.items()}
    changes, spent, seen = {}, {}, set()
    for channel, src, dst, packet in sorted(transfers, key=lambda r:r[:3]):
        key = channel, src, dst
        require(key not in seen and src != dst and src in boxes and dst in boxes, "edge")
        seen.add(key)
        for k, v in packet.items():
            require(isfinite(v) and (k == "H" or v >= 0), "negative transfer")
            if k != "H":
                spent.setdefault((src,k), []).append(v)
            changes.setdefault((src,k), []).append(-v)
            changes.setdefault((dst,k), []).append(v)
    for (src,k), vs in spent.items():
        require(fsum(vs) <= boxes[src][k], "finite donor")
    for (i,k), vs in changes.items():
        v = fsum([boxes[i][k], *vs])
        require(isfinite(v) and (v >= 0 or k == "H"), "invalid stock")
        result[i][k] = v
    require(max(residual(boxes, result).values()) <= 1e-10, "internal nonclosure")
    return result


def describe(sdk, window, region, layer, area, depth, b, moves, contact_s):
    require(area > 0 and depth >= 0 and 0 <= contact_s <= window.end-window.start, "geometry")
    st = state(sdk, b)
    kg = st["liquidSolutionKg"]
    name = f"ocean/{layer}"
    site = adapter.Site(window.run, region, name, window.end)
    surface = adapter.Surface(site, st["phase"], 0 if layer == 0 else depth*9.81*st["rho"]/1e4,
                              kg, st["SP"], st["T"], b["TA"]*1e6/kg, b["DIC"]*1e6/kg)
    pair = [adapter.Dissolved(site, st["phase"], form, "mol_"+k, b[k]) for k,form in
            (("P","dissolved_inorganic_phosphate"),("Si","dissolved_silicate"))]
    request = adapter.prepare(surface, *pair)
    err = None
    if request.payload and request.reason == "paired":
        err = sdk.lib.charge(st["SP"], st["T"], surface.ta_umol_kg, surface.dic_umol_kg,
                             request.payload["phosphateUmolKg"], request.payload["silicateUmolKg"])
        require(isfinite(err) and abs(err) <= 1e-8, "SDK charge")
    return dict(regionId=region, reservoirId=name, intervalId=window.key, start_s=window.start,
                end_s=window.end, time_s=window.end, modelYear=window.year(window.end),
                modelYearStart=window.year(window.start), epoch=window.epoch,
                secondsPerYear=window.seconds_per_year, clockSource=window.source,
                substeps=window.sub, dt_s=window.end-window.start, area_m2=area, depth_m=depth,
                volume_m3=kg/st["rho"], pressure_Pa=101325+9.81*depth*st["rho"],
                seaPressureDbar=surface.sea_dbar, enthalpy_J=b["H"], **st,
                temperatureC=st["T"], salinity=st["SP"], phosphateMol=b["P"], silicateMol=b["Si"],
                amount_mol={k:b[k] for k in b if k not in ("H","water","salt")},
                openFraction=1-min(1,st["ice_kg"]/(91.7*area)) if layer == 0 else 0,
                contact_s=contact_s, source="synthetic-v1+ledger", gate=request.reason,
                oceanAlkalinity=request.payload, residualUmolKg=err,
                incoming=[m for m in moves if m[2] == region],
                outgoing=[m for m in moves if m[1] == region])
