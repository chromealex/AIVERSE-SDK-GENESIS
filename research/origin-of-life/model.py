"""Dimensionless, offline C5 balance model. No SDK population or chemical rates."""
from dataclasses import asdict, dataclass
from hashlib import sha256
from math import cos, sin, tau, isfinite, fsum
import json

CASES = ("closed open cut uniform gradient constant ramp periodic shock isolated "
         "exchange reset off random linear porous autonomous depleted throughflow "
         "uncoupled pulseA pulseB").split()
SEEDS = (*range(1, 9), 42)
PAIRS = ((0, 1), (1, 0), (2, 3), (3, 2))


def draw(seed, *parts):
    return int.from_bytes(sha256(str((seed, *parts)).encode()).digest()[:8], "big") / 2**64


def edges(case, seed):
    if case in ("linear", "off"):
        return ()
    if case == "random":
        candidates = [(i, j) for i in range(4) for j in range(4) if i != j]
        return tuple(sorted(candidates, key=lambda e: draw(seed, "edge", *e))[:4])
    return PAIRS


@dataclass
class State:
    case: str
    seed: int
    rate: int                 # substeps per unit time
    cells: list               # free, x0, x1, x2, x3
    step: int = 0
    work: float = 0.0
    heat: float = 0.0
    export: float = 0.0        # bound energy carried out
    incoming: float = 0.0
    outgoing: float = 0.0
    crossing: float = 0.0      # unsigned inter-region bound transfer
    upkeep: float = 0.0        # part of heat
    formed: float = 0.0
    destroyed: float = 0.0

    def dump(self):
        return json.dumps(asdict(self), allow_nan=False, sort_keys=True)

    @classmethod
    def load(cls, data):
        values = json.loads(data)
        if not isinstance(values, dict) or set(values) != set(cls.__dataclass_fields__):
            raise ValueError("incomplete checkpoint")
        if any(type(x) not in (int, float) for k, x in values.items()
               if k not in ("case", "cells")) or not isinstance(values["cells"], list):
            raise ValueError("invalid state type")
        if any(not isinstance(row, list) or any(type(x) not in (int, float) for x in row)
               for row in values["cells"]):
            raise ValueError("invalid inventory type")
        state = cls(**values)
        start(state.case, state.seed, len(state.cells), state.rate)
        if type(state.step) is not int or not 0 <= state.step <= 64*state.rate:
            raise ValueError("bad clock")
        audit(state)
        if any(abs(fsum(row)-1) > 1e-10 for row in state.cells):
            raise ValueError("local mass mismatch")
        if 2*state.formed > state.work + 1e-10 or state.export > state.outgoing + 1e-10:
            raise ValueError("unfunded formation or export")
        if state.upkeep > state.heat + 1e-10:
            raise ValueError("unfunded upkeep")
        if state.case != "throughflow" and (state.incoming or state.outgoing or state.export):
            raise ValueError("unexpected material exchange")
        if state.case in ("closed", "depleted") and (state.work or state.formed):
            raise ValueError("unexpected drive")
        return state


def start(case, seed, n=16, rate=8):
    if any(type(x) is not int for x in (n, rate, seed)) or seed not in SEEDS:
        raise ValueError("invalid design key")
    if case not in CASES or n not in (8, 16, 32) or rate not in (8, 16, 32):
        raise ValueError("outside C5 design")
    s = 0.5 if case == "depleted" else 0.0
    return State(case, seed, rate, [[1-s, s, 0., 0., 0.] for _ in range(n)])


def audit(state):
    n = len(state.cells)
    if any(len(row) != 5 or any(not isfinite(x) or x < 0 for x in row) for row in state.cells):
        raise ArithmeticError("invalid inventory")
    for x in vars(state).values():
        if isinstance(x, (int, float)) and (not isfinite(x) or x < 0):
            raise ArithmeticError("invalid counter")
    s = fsum(sum(row[1:]) for row in state.cells) / n
    initial = 0.5 if state.case == "depleted" else 0.
    residuals = (fsum(map(sum, state.cells))/n + state.outgoing - 1 - state.incoming,
                 s + state.heat + state.export - initial - state.work,
                 s + state.destroyed + state.export - initial - state.formed)
    if max(map(abs, residuals)) > 1e-10:
        raise ArithmeticError(("budget", residuals))
    return residuals


def barrier(s):
    return s*s / (0.16 + s*s)


class Dynamics:
    """Static coefficients are reconstructed from design metadata after restart."""
    def __init__(self, state):
        case, seed, n = state.case, state.seed, len(state.cells)
        self.graph = edges(case, seed)
        self.bias = []
        self.gradient = []
        for i in range(n):
            symmetric = case in ("gradient", "uniform", "pulseA", "pulseB")
            self.bias.append([0.035 * (1 if symmetric else
                              0.9 + 0.2 * draw(seed, "site", 2*i//n, j)) for j in range(4)])
            flat = case in ("uniform", "constant", "pulseA", "pulseB")
            self.gradient.append(1 if flat else 1 + 0.8*cos(tau*(i+0.5)/n))

    def advance(self, state):
        n = len(state.cells)
        case, dt = state.case, 1/state.rate
        t = (state.step + 0.5)*dt
        shock = case == "shock" and 32 <= t < 36
        power = 0.8
        if case in ("closed", "depleted") or (case == "cut" and t >= 32) or shock:
            power = 0
        elif case == "periodic":
            power *= 1 + sin(tau*t/8)
        elif case == "ramp":
            power *= t/32

        rows = []
        for i, (f, *x) in enumerate(state.cells):
            amount = sum(x)
            w = self.bias[i].copy()
            if case == "autonomous" and t >= 32:
                w = [0.]*4
            if case in ("pulseA", "pulseB") and t < 8:
                j = 0 if case == "pulseA" else 2
                w[j] *= 2
                w[j+1] *= 2
            for src, dst in self.graph:
                w[dst] += 4*x[src]**2
            total = sum(w)
            work = power*self.gradient[i]*dt
            gain = 0 if case == "uncoupled" else min(f, work/2, work*f*total)
            scale = gain/total if total else 0
            upkeep = 0 if case == "off" else 0.04*barrier(amount)
            loss = dt*(0.16 + upkeep + int(shock))
            released = loss*amount
            rows.append([f-gain+released] + [v*(1-loss)+a*scale for v, a in zip(x, w)])
            state.work += work/n
            state.formed += gain/n
            state.destroyed += released/n
            state.upkeep += dt*upkeep*amount/n
            state.heat += (work-gain+released)/n

        # All face fluxes read the same post-reaction state.
        mixed = [r.copy() for r in rows]
        blocked = [0 if case in ("off", "porous") else barrier(sum(r[1:])) for r in rows]
        for i, right in enumerate(rows):
            border = i in (0, n//2)
            if border and case == "isolated":
                continue
            conductance = 1 - 0.45*(blocked[i-1]+blocked[i])
            factor = 0.0015*n*n*dt*conductance
            for j, v in enumerate(right):
                flux = factor*(v-rows[i-1][j])
                mixed[i][j] -= flux
                mixed[i-1][j] += flux
                if border and j:
                    state.crossing += abs(flux)/n

        state.step += 1
        if case == "reset" and state.step == 32*state.rate:
            for r in mixed:
                state.heat += sum(r[1:])/n
                state.destroyed += sum(r[1:])/n
                r[:] = [sum(r), 0., 0., 0., 0.]
        if case == "throughflow":
            fraction = 0.05*dt
            for r in mixed:
                withdrawn = [v*fraction for v in r]
                supply = sum(withdrawn)
                state.outgoing += supply/n
                state.incoming += supply/n
                state.export += sum(withdrawn[1:])/n
                r[:] = [v-w for v, w in zip(r, withdrawn)]
                r[0] += supply
        state.cells = mixed
        return audit(state)
