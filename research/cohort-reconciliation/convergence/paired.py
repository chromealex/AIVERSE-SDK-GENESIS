"""One-factor pairs for the standalone population budget. No model-specific data reader."""
from math import fsum, isclose
from pathlib import Path
import sys
from typing import NamedTuple

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "src"))
from population.budget import Stock, Rates, Flux, advance, check


class Run(NamedTuple):
    states: tuple[Stock, ...]
    flows: tuple[Flux, ...]
    first_zero: int | None
    zero_part: int | None
    carbon_error: float
    energy_error: float


def _run(initial, windows, reference, q, steps, rates, units=False):
    # Numeric counts per physical mmol C, J and year. Binary scalings are exact.
    c, j, t = (2., 4., 2.) if units else (1., 1., 1.)
    p = Rates(*(v/t for v in rates[:5]), rates.upkeep*j/(c*t),
              rates.overhead*j/(c*t), rates.synthesis*j/c, rates.stored*j/c)
    s = Stock(*(v*c for v in initial[:4]), initial.carry)
    states, flows = [], []
    zero = part = None
    dc = de = 0.
    previous = initial
    for tick, years, energy, wet in windows:
        dt, power = years*t/steps, energy*j/(years*t)
        if not isclose(dt*power*steps/j, energy, rel_tol=1e-14):
            raise ArithmeticError("Work integral changed")
        total = Flux()
        for k in range(1, steps+1):
            s, flow = advance(s, dt, power, wet, reference*c, p, q*c)
            total += flow
            if s.live == 0 and zero is None:
                zero, part = tick, k
            if zero is not None and s.live:
                raise ArithmeticError("Regrowth without a donor")
        state = Stock(*(v/c for v in s[:4]), s.carry)
        flux = Flux(*(v/c for v in total[:4]), *(v/j for v in total[4:]))
        carbon, work = check(previous, state, flux, energy, rates)
        dc, de = max(dc, carbon), max(de, work)
        states.append(state)
        flows.append(flux)
        previous = state
    integrated = Flux(*(fsum(column) for column in zip(*flows)))
    carbon, work = check(initial, previous, integrated, fsum(r[2] for r in windows), rates)
    return Run(tuple(states), tuple(flows), zero, part, max(dc, carbon), max(de, work))


def paired(initial: Stock, windows, reference: float, quantum: float,
           steps: int = 1, rates: Rates = Rates(), *, packet_pair=True) -> list[dict]:
    """Windows (tick, years, joules, wet) strictly after the funded initial state.

    Compare dt to dt/2, q to 2q, and a binary re-expression of the same units.
    First zero uses the first integration boundary with exactly zero live carbon.
    """
    windows = list(windows)
    if type(steps) is not int or steps < 1 or not windows or initial.live <= 0 or initial.carry:
        raise ValueError("Expected funded initial state with no carry and positive grid")
    if quantum < 0 or (2 if packet_pair else 1)*quantum > initial.live:
        raise ValueError("Initial state must fund the requested cohort sizes")
    if any(type(r[0]) is not int or r[1] <= 0 for r in windows) or any(
            a[0] >= b[0] for a, b in zip(windows, windows[1:])):
        raise ValueError("Invalid or unordered time windows")
    a = _run(initial, windows, reference, quantum, steps, rates)
    trials = [("time", 2*steps, quantum)]
    if quantum and packet_pair:
        trials.append(("packet", steps, 2*quantum))
    trials.append(("units", steps, quantum))
    result = []
    for axis, n, q in trials:
        b = _run(initial, windows, reference, q, n, rates, axis == "units")
        if axis == "units" and a != b:
            raise ArithmeticError("Binary unit transformation changed trajectory")
        gap = max(abs(x.live-y.live) for x, y in zip(a.states, b.states))
        result.append(dict(axis=axis, steps_a=steps, steps_b=n, q_a=quantum, q_b=q,
                           supplied_J=fsum(x[2] for x in windows),
                           zero_a=a.first_zero, zero_b=b.first_zero,
                           part_a=a.zero_part, part_b=b.zero_part,
                           final_a=a.states[-1].live, final_b=b.states[-1].live,
                           max_live_gap=gap,
                           used_a_J=fsum(x.maintenance+x.construction for x in a.flows),
                           used_b_J=fsum(x.maintenance+x.construction for x in b.flows),
                           max_C_residual=max(a.carbon_error, b.carbon_error),
                           max_J_residual=max(a.energy_error, b.energy_error)))
    return result
