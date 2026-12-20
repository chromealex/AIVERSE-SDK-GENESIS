"""S26. Spherical Stefan balance for an initially liquid Dione (offline)."""
import json
import math
from pathlib import Path
import sys

import budget

DESIGN = json.loads((budget.HERE/"evolution.json").read_text(encoding="utf-8"))
R = budget.DESIGN["radius_km"]
RC = DESIGN["core_km"]
TM = budget.DESIGN["base_k"]
RAD = budget.DESIGN["radiogenic_gw"]
G = DESIGN["conductance_gw_k"]
# One GW Myr in joules. State variables use km, K, Myr and GW.
UNIT = 1e9 * 1e6 * 365.25 * 86400
C = (4*math.pi/3 * (RC*1000)**3 * DESIGN["core_density_kg_m3"]
     * DESIGN["specific_heat_j_kg_k"]/UNIT)
LATENT = (4*math.pi * 1000**3 * DESIGN["phase_density_kg_m3"]
          * DESIGN["latent_heat_j_kg"]/UNIT)


def core(initial, t):
    """Mean temperature with a fixed ocean bath and constant internal heating."""
    offset = initial-TM-RAD/G
    return initial+offset*math.expm1(-t*G/C)


class Transfer:
    """Offline sensitivity experiment. A cold transit reservoir starts empty."""
    def __init__(self, mean, modulation, period, lag):
        if not (0 <= mean < math.inf and abs(modulation) <= 1 and
                0 < period < math.inf and 0 <= lag < math.inf):
            raise ValueError("invalid forcing")
        self.mean, self.amp = mean, mean*modulation
        self.w, self.lag = 2*math.pi/period, lag

    def input_energy(self, t):
        return self.mean*t + self.amp*math.sin(self.w*t)/self.w

    def delivered(self, t):
        if not self.lag:
            return self.mean + self.amp*math.cos(self.w*t)
        b = self.w*self.lag
        rise = -math.expm1(-t/self.lag)
        wave = rise - 2*math.sin(self.w*t/2)**2 + b*math.sin(self.w*t)
        return self.mean*rise + self.amp*wave/(1 + b*b)


def step(radius, t, dt, initial, tide):
    """RK4 interface motion and independent time integral of outgoing power."""
    def rate(r, age):
        out = budget.conduction(R-r)
        power = (tide.delivered(age) if isinstance(tide, Transfer) else tide) + G*(core(initial, age)-TM)
        return (power-out)/(LATENT*r*r), out

    a, la = rate(radius, t)
    b, lb = rate(radius+a*dt/2, t+dt/2)
    c, lc = rate(radius+b*dt/2, t+dt/2)
    d, ld = rate(radius+c*dt, t+dt)
    return radius + dt*(a+2*b+2*c+d)/6, dt*(la+2*lb+2*lc+ld)/6


def evolve(shell, initial, tide, dt):
    """Return checkpoints and an energy ledger through first freeze or horizon."""
    if not (0 < shell < R-RC and TM <= initial < math.inf and (isinstance(tide, Transfer) or 0 <= tide < math.inf)
            and 0 < dt <= DESIGN["steps_myr"][0]):
        raise ValueError("invalid initial ocean, temperature, power or step")
    r0 = r = R-shell
    t = lost = 0.
    records = []
    for end in DESIGN["checkpoints_myr"]:
        while t < end:
            h = min(dt, end-t)
            nxt, loss = step(r, t, h, initial, tide)
            if nxt <= RC:
                # Locate first contact inside the last step. Recompute the
                # outgoing integral over the same truncated interval.
                lo, hi = 0., h
                for _ in range(45):
                    mid = (lo+hi)/2
                    if step(r, t, mid, initial, tide)[0] > RC:
                        lo = mid
                    else:
                        hi = mid
                _, loss = step(r, t, hi, initial, tide)
                t, r, lost = t+hi, RC, lost+loss
                break
            t, r, lost = t+h, nxt, lost+loss
        temp = core(initial, t)
        stored = C*(temp-initial)
        liquid = LATENT*(r-r0)*(r*r+r*r0+r0*r0)/3
        # S26 ledger counts heat crossing the system boundary. For a
        # delayed source subtract energy still in transit at the event.
        supplied = (RAD*t + tide.input_energy(t) - tide.lag*tide.delivered(t)
                    if isinstance(tide, Transfer) else (RAD+tide)*t)
        residual = (stored+liquid+lost-supplied)/max(lost, supplied, 1.)
        records.append((t, R-r, r-RC, temp, supplied, lost, stored, liquid, residual))
        if r == RC:
            break
    return records


def cases(pair):
    yield "control", "none", 0.
    for fit in budget.FITS:
        for clock in (None, *budget.invert.TIMES):
            window = budget.bounds(pair, fit, clock)
            if window is not None:
                yield fit[0], clock or "any", window[1]


def generate(locking, dest):
    pair = budget.invert.Pair(budget.invert.rows(locking))
    dest.mkdir(parents=True, exist_ok=True)
    summary, track = [], []
    for heat, clock, tide in cases(pair):
        for shell in budget.DESIGN["shell_km"]:
            for initial in DESIGN["initial_core_k"]:
                key = heat, clock, tide, shell, initial
                runs = [evolve(shell, initial, tide, dt) for dt in DESIGN["steps_myr"]]
                fine = runs[-1]
                for record in fine:
                    track.append((*key, *record))
                t, ice, water, temp = fine[-1][:4]
                if any((run[-1][2] == 0) != (water == 0) for run in runs):
                    raise ArithmeticError("freeze classification failed to converge")
                residual = max(abs(row[-1]) for row in fine)
                # Frozen paths compare the event time, survivors the end depth.
                column = 0 if water == 0 else 2
                a, b, c = [run[-1][column] for run in runs]
                summary.append((*key, "frozen" if water == 0 else "liquid", t, ice, water,
                                temp, residual, abs(a-b), abs(b-c)))
    key = "enceladus_gw common_gyr tide_gw initial_ice_km initial_core_k "
    budget.invert.save(dest/"lifetime.csv", key+
        "state elapsed_myr ice_km ocean_km core_k max_rel_error coarse_difference fine_difference", summary)
    budget.invert.save(dest/"evolution.csv", key+
        "elapsed_myr ice_km ocean_km core_k supplied_gw_myr lost_gw_myr core_delta_gw_myr "
        "latent_delta_gw_myr rel_error", track)


    generate_transfer(pair, dest)


def generate_transfer(pair, dest):
    ceiling = max(tide for _, clock, tide in cases(pair) if clock == 9)
    rows = []
    for initial in DESIGN["initial_core_k"]:
        for fraction, modulation in ((1, 0), (.5, 0), (.5, 1), (.5, -1)):
            for lag in (0, 10, 100):
                source = Transfer(ceiling*fraction, modulation, 100, lag)
                trials = [evolve(120, initial, source, dt) for dt in (.5, .25, .125)]
                if any(run[-1][2] != 0 for run in trials):
                    raise ArithmeticError("expected first contact before horizon")
                a, b, t = (run[-1][0] for run in trials)
                energy = source.input_energy(t)
                transit = lag*source.delivered(t)
                rows.append((initial, source.mean, modulation, lag, t, energy,
                             transit, energy-transit, max(abs(row[-1]) for row in trials[-1]),
                             abs(a-b), abs(b-t)))
    budget.invert.save(dest/"transfer.csv",
        "core_k mean_gw modulation lag_myr freeze_myr input_gw_myr "
        "in_transit_gw_myr delivered_gw_myr max_rel_error coarse_diff_myr fine_diff_myr", rows)


if __name__ == "__main__":
    generate(*(Path(x) for x in sys.argv[1:]))
