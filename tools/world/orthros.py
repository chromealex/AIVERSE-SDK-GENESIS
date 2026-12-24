"""Orthros of the invented systems (alien.py, docs/alien-systems.md): a black planet of set lava where the dawn comes as a wall and one has to hide from it or run.

    python3 tools/world/orthros.py     # what follows from the numbers: heat of the ground, how fast the dawn walks
"""
import math

SIGMA, SUN_W, EARTH_KM = 5.670374e-8, 1361, 6371
# Star, orbit, day and air are ours. The air is thin and has much oxygen: people could breathe it, and yet the night grows cold. So near its star a planet would
# turn one side to it within a billion years; that it still turns in 52 hours is an assumption.
STAR = {"kelvin": 4900, "radius": .75, "mass": .78, "light": .292, "age": .6}
AU, MASS, RADIUS, DAY = .1911, .75, .9, 52
AIR = {"pressurePa": 30000, "oxygenPpm": 600000, "carbonDioxidePpm": 2000, "oceanPermille": 0}
LIGHT = STAR["light"] / AU ** 2                                 # against the Earth's
GROUND = {"soil": [.085, .062, .046], "rock": [.042, .036, .033], "sand": [.120, .098, .082]}
HAZE = {"miePermille": 2300, "mieHeightM": 2400, "hazeMicroPerM": 190, "dustPermille": 700, "mieTint": [1000, 640, 340]}
REFUGE = {"lat": 80.28, "lon": -102.0, "turn": 90}               # examples/world/Refuge.h: a pass between ridges; one goes in with the back to the west, so the wall comes over the dome
RIDGES = {"tallM": 640, "lat": REFUGE["lat"], "lon": REFUGE["lon"], "flatM": 110, "wideM": 260}         # examples/planet/Razors.h, and the level ground of the refuge
DAWN = {"tallM": 3200}                                          # examples/planet/DawnFront.h


def settle(n, o):
    """The numbers of the planet and its row, after the model."""
    n.update(locked=False, dayHours=DAY, tiltDeg=0, craters=0, razors=RIDGES, vistas="cone", plants={"canopy": None, "ground": None, "aquatic": None})
    n["make"]["env"][9:12] = 0, 0, DAY
    n["make"]["cloud"] = 0
    n["ground"].update(GROUND)
    n["air"].update(HAZE)
    o["bright"], o["dawn"], o["refuge"] = .11, DAWN, REFUGE


def ground(inertia, latitude=0., back=0., days=8, steps=600, layers=48):
    """Coldest and hottest, C, of ground of this thermal inertia, J/(m2 K s^1/2), through one day; back: W/m2 the air sends down."""
    hours, dz, h = DAY * 3600, .14 * math.sqrt(DAY * 3600 / math.pi), DAY * 3600 / steps / 24
    t, seen = [330.] * layers, []
    for day in range(days):
        seen = []
        for i in range(steps):
            sun = .93 * LIGHT * SUN_W * max(math.cos(2 * math.pi * i / steps), 0) * math.cos(math.radians(latitude)) + back
            for _ in range(24):
                f = [inertia * (a - b) / dz for a, b in zip(t, t[1:])]
                t = [t[0] + h * (sun - .95 * SIGMA * t[0] ** 4 - f[0]) / (inertia * dz * .5)] + [v + h * (a - b) / (inertia * dz) for v, a, b in zip(t[1:-1], f, f[1:])] + [t[-2]]
            seen.append(t[0] - 273.15)
    return min(seen), max(seen)


def follows():
    speed = 2 * math.pi * RADIUS * EARTH_KM / DAY          # km/h at the equator
    return {"dawn_km_h": {a: round(speed * math.cos(math.radians(a))) for a in (0, 60, 80, 85)}, "outrun_on_foot_from_latitude": round(math.degrees(math.acos(12 / speed)), 1),
            "solid_rock_C": ground(2200, days=6), "cinders_C": ground(300), "dust_without_air_C": ground(50), "cinders_at_80_C": ground(300, 80)}


if __name__ == "__main__":
    for k, v in follows().items():
        print(k, v)
