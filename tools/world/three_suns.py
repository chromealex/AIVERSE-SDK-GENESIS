#!/usr/bin/env python3
"""Do the orbits of the planet of three suns hold, how often does its neighbour hide the near sun, and when is there no night (docs/film-planets.md)?

    pip install rebound numpy
    python3 tools/world/three_suns.py               # about two minutes on four cores

Five bodies pull at each other (REBOUND, Wisdom-Holman): the red dwarf, the giant with rings, the planet, the far pair. The scene itself draws plain ellipses
with the numbers of films.py; here is what those numbers lead to. Eight tries differ in where everything stands at the start.
"""
import sys
import time
from multiprocessing import Pool
from pathlib import Path

import numpy as np
import rebound

sys.path.insert(0, str(Path(__file__).parent))
from films import SUNS3, SUNS3_PLANETS  # noqa: E402

RAD, AU, EARTH, SUN_R = np.pi / 180, 1.495978707e11, 3.003e-6, 6.957e8
STAR, (GIANT, PLANET) = SUNS3["star"], SUNS3_PLANETS
B, C = STAR["companions"]
YEARS, TRIES, SECONDS = 200000, 8, 45


def sim(seed):
    turn = np.random.default_rng(seed).uniform(0, 2 * np.pi, 4)
    s = rebound.Simulation()
    s.units = ("AU", "yr", "Msun")
    s.add(m=STAR["massSun"])
    s.add(m=GIANT["mass"] * EARTH, a=GIANT["au"], e=GIANT["e"], inc=GIANT["lean"] * RAD, Omega=GIANT["node"], f=turn[0])
    s.add(m=PLANET["mass"] * EARTH, a=PLANET["au"], e=PLANET["e"], f=turn[1])
    far, near = rebound.Simulation(), rebound.Simulation()
    far.units = near.units = s.units
    far.add(m=STAR["massSun"])
    far.add(m=B["massSun"] + C["massSun"], a=B["au"], e=B["e"], inc=B["tilt"] * RAD, Omega=1.3, f=turn[2])
    near.add(m=B["massSun"])
    near.add(m=C["massSun"], a=C["au"], e=C["e"], inc=C["tilt"] * RAD, Omega=.4, f=turn[3])
    near.move_to_com()
    c = far.particles[1] - far.particles[0]
    for q in near.particles:
        s.add(m=q.m, x=c.x + q.x, y=c.y + q.y, z=c.z + q.z, vx=c.vx + q.vx, vy=c.vy + q.vy, vz=c.vz + q.vz)
    s.move_to_com()
    s.integrator = "whfast"
    return s, np.sqrt(GIANT["au"] ** 3 / STAR["massSun"])


def lasts(seed):
    s, year = sim(seed)
    s.dt = year / 20
    e = lean = t = 0
    start = time.time()
    while t < YEARS and time.time() - start < SECONDS:
        t += 50
        s.integrate(t, exact_finish_time=0)
        o = s.particles[2].orbit(primary=s.particles[0])
        e, lean = max(e, o.e), max(lean, o.inc / RAD)
        if not .8 < o.a / PLANET["au"] < 1.25:
            return seed, t, None, None
    return seed, t, e, lean


def hides(seed, years=600):
    """Every time the neighbour passes the sun: [year, distance of the middles, radius of the sun, of the giant, of its rings, angle to the far pair, speed rad/h]."""
    s, year = sim(seed)
    s.dt = year / 60
    p, was, out = s.particles, None, []
    at = lambda i: np.array([p[i].x, p[i].y, p[i].z])
    unit = lambda v: v / np.linalg.norm(v)
    while s.t < years:
        s.steps(1)
        here = at(2)
        sun, giant = at(0) - here, at(1) - here
        side = sun[1] * giant[0] - sun[0] * giant[1]
        if was and side * was[0] < 0 and giant @ sun > 0 and giant @ giant < sun @ sun:
            k = was[0] / (was[0] - side)
            a, b = was[1] + (sun - was[1]) * k, was[2] + (giant - was[2]) * k
            speed = np.linalg.norm((unit(giant) - unit(sun)) - (unit(was[2]) - unit(was[1]))) / (s.dt * 365.25 * 24)
            d, size = np.linalg.norm(b) * AU, GIANT["radiusEarth"] * 6.371e6
            out.append([s.t, np.arcsin(np.linalg.norm(np.cross(unit(a), unit(b)))), STAR["radiusSun"] * SUN_R / np.linalg.norm(a) / AU, size / d, size * GIANT["rings"]["outer"] / d, np.degrees(np.arccos(unit(at(3) - here) @ unit(a))), speed])
        was = side, sun, giant
    return np.array(out)


def main():
    with Pool(4) as pool:
        kept = pool.map(lasts, range(TRIES), 1)
        for seed, t, e, lean in kept:
            print(f"start {seed}: " + (f"{t} years, eccentricity below {e:.3f}, plane within {lean:.1f} deg" if e else f"lost after {t} years"))
        rows = pool.map(hides, range(4))
    r, years = np.concatenate(rows), 600 * len(rows)
    touch, deep = r[:, 1] < r[:, 2] + r[:, 4], r[:, 1] < .35 * r[:, 2]
    print(f"the neighbour passes every {years / len(r) * 365.25:.0f} days; it touches the sun every {years / touch.sum():.1f} years, right over its middle every {years / deep.sum():.0f}")
    print(f"of these with the far pair on the other side of the sky (over 150 deg): every {years / max((deep & (r[:, 5] > 150)).sum(), 1):.0f} years")
    print(f"disc of the giant against that of the sun: {np.min(r[:, 3] / r[:, 2]):.2f} to {np.max(r[:, 3] / r[:, 2]):.2f}; from the first touch of the rings to the last {np.median(2 * (r[deep, 2] + r[deep, 4]) / r[deep, 6]):.1f} hours")
    year = 365.25 * np.sqrt(PLANET["au"] ** 3 / STAR["massSun"])
    meet = 1 / (1 / year - 1 / B["days"])
    print(f"year {year:.1f} days; no place without a sun, or with one less than 6 deg under the horizon, for {24 / 360 * meet:.1f} days of it; less than 18 deg: {72 / 360 * meet:.1f}")


if __name__ == "__main__":
    main()
