"""Secondary E tests of splitting and oxygen control, no retuning."""
from dataclasses import replace
from math import expm1, fsum
import sys
import check
from check import x

DAY = 86400


def refine(duration, horizon, oxygenated):
    state = x.initial("E7")
    if not oxygenated:
        state = replace(state, layers=tuple(replace(w, pools=w.pools | {"O":0.}) for w in state.layers))
    owner = x.Owner(state)
    heat, peak_error, peak_atoms, peak_joules = 0., 0., 0., 0.
    if horizon % duration:
        raise ValueError("Incomplete interval")
    for _ in range(horizon//duration):
        result = owner.confirm(x.propose(owner.state(), duration))
        heat += result["heat"]
        current = owner.state()
        a, j = x.residual(state, current, 0., heat, 0.)
        peak_atoms = max(a, peak_atoms)
        peak_joules = max(j, peak_joules)
        analytic = -.08/11*expm1(-1.1*current.time_s/DAY) if oxygenated else 0.
        peak_error = max(peak_error, abs(current.layers[0].pools["P"]-1.-analytic))
    delta = {f"P{i}": w.pools["P"]-1. for i,w in enumerate(current.layers)}
    return dict(case="E7_oxic" if oxygenated else "E7_anoxic", duration_s=duration,
                time_s=horizon, **delta, returned_P=fsum(delta.values()),
                particle_P=fsum(w.pools["DP"] for w in current.layers),
                peak_surface_error=peak_error, peak_mmol=peak_atoms, peak_J=peak_joules)


def main():
    check.WRITE = "--write" in sys.argv
    rows = [refine(DAY//n, 32*DAY, True) for n in (1, 4, 16)]
    errors = [r["peak_surface_error"] for r in rows]
    if not errors[0] > errors[1] > errors[2] or errors[-1] >= 3e-4:
        print("E7 refinement hypothesis failed", errors)
    dry = refine(DAY//4, 32*DAY, False)
    if dry["returned_P"] != 0. or abs(dry["particle_P"] - .08) > 1e-10:
        raise ArithmeticError("Anoxic control")
    check.compare("resolution.csv", [*rows, dry, refine(x.STEP_S, x.STEP_S, True)])
    check.compare("return.csv", [check.trial("E10"), check.trial("E10off")])


if __name__ == "__main__":
    main()
