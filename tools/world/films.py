#!/usr/bin/env python3
"""Planets of films for the site (examples/site/films, docs/film-planets.md): the system of the black hole of "Interstellar", the giant of "Star Wars" with its moon and the Death Star, the desert under two suns, the three suns of "Pitch Black", the desert planet of "Dune".

    python3 tools/world/films.py --bin BUILD        # BUILD holds genesis_globe; writes examples/site/films/systems.json

What the film says stands in SAID beside every planet. The climate, the air, the sea and the relief are what the model makes of it under a light
like the Sun's; the orbits are drawn, because our black hole does not spin and planets cannot come as near to it as in the film.
"""
import argparse
import json
import math
import subprocess
import tempfile
from pathlib import Path

import film_pandora
from moons import EARTH_KG, EARTH_KM, G, mass, month

ROOT = Path(__file__).resolve().parents[2]
METRE, AU, SUN = 1476.625, 1.495978707e11, 1.32712440018e20       # GM/c2 of the Sun, m

# mass: of the black hole, Suns. outer: of its gas, GM/c2. kelvin: its hottest ring, as in James et al. 2015 (10.1088/0264-9381/32/6/065001). even: the film took the difference between the two sides of the gas away, here a quarter of it stays. leans: degrees from the gas to the orbits.
# spin: 1.3e-14 short of the greatest one, so that an hour at the last steady orbit is seven years (Thorne, "The Science of Interstellar"; Kerr.h, CTest world_fall). The pictures of the film were made for .6.
SPIN = 1 - 1.3e-14
HOLE = {"id": "film-gargantua", "name": "Gargantua", "massSun": 1e8, "kelvin": 5200, "hole": {"outer": 20, "kelvin": 4500, "even": .75, "leans": 4, "crowd": .03, "spin": {"a": SPIN, "kind": "film"}}}
PLACE = {"ra": 303, "dec": -17, "pc": 3.07e9, "turn": 0}                     # ten billion light years; the place in the sky is ours; turn: so that the galaxies about us are not behind it

# at: GM/c2 from the middle; light: against the Earth's, for the climate only
PLANETS = [
    {"id": "film-miller", "name": "Miller", "at": 40, "e": 0, "phase": .8, "mass": 1.57, "radius": 1.1, "light": .9, "day": 0, "tilt": 0, "color": "#5d7078", "bright": .2, "cloud": .62,
     "shallow": (.5, 30), "soil": [.105, .108, .104], "sand": [.165, .166, .158], "surge": {"heightM": 1200, "hours": 1, "ridges": 99}, "clock": "steady", "air": {"pressurePa": 110000, "oxygenPpm": 0, "carbonDioxidePpm": 2500, "oceanPermille": 1000}},
    {"id": "film-mann", "name": "Mann", "at": 250, "e": .3, "phase": 2.1, "mass": .52, "radius": .806, "light": .42, "day": 134, "tilt": 9, "color": "#a9aba6", "bright": .36, "cloud": .34,
     "glacier": True, "soil": [.30, .325, .335], "sand": [.42, .44, .44], "rock": [.060, .064, .067], "haze": [1000, 905, 815], "air": {"pressurePa": 80000, "oxygenPpm": 0, "carbonDioxidePpm": 400, "oceanPermille": 300}},
    {"id": "film-edmunds", "name": "Edmunds", "at": 400, "e": .02, "phase": 4.4, "mass": .8, "radius": .94, "light": .95, "day": 27, "tilt": 14, "color": "#b08a66", "bright": .26, "cloud": .12,
     "vistas": "canyon,loops,buttes,hoodoos", "soil": [.255, .162, .102], "sand": [.402, .287, .190], "camp": {"lat": -8.69162, "lon": 69.8065, "turn": 275, "kind": "canyon", "place": [-8.6981191913, 69.8175105551, 1.5364375774, 978426214]}, "air": {"pressurePa": 95000, "oxygenPpm": 205000, "carbonDioxidePpm": 500, "oceanPermille": 15}},
]

# "Star Wars": the battle station goes round a red giant planet, whose fourth moon it is about to fire at. 160 km across is what the reference books agree on;
# the giant and the moon have their sizes from there too. Star, mass and orbits are ours.
YAVIN = {"star": {"id": "film-yavin-star", "name": "Yavin's star", "kelvin": 5200, "radiusSun": .9, "massSun": .9}, "ra": 95, "dec": 38, "pc": 1.5e7}
GIANT = {"id": "film-yavin", "name": "Yavin", "radiusEarth": 15.56, "au": .75, "e": .02, "phase": 1.1, "dayHours": 14, "tiltDeg": 6, "color": "#c0603a", "tint": [1.22, .62, .40]}
GIANT_MASS = 600                        # Earths
MOONS = [
    {"id": "film-yavin-4", "name": "Yavin 4", "radiusKm": 5100, "km": 1500000, "phase": .9, "mass": .5, "light": 1.0, "color": [.05, .09, .04], "bright": .2, "rain": 2400, "air": {"pressurePa": 125000, "oxygenPpm": 200000, "carbonDioxidePpm": 700, "oceanPermille": 620}},
    {"id": "film-death-star", "name": "Death Star", "radiusKm": 80, "km": 420000, "phase": 5.2, "station": True, "turn": 104, "color": [.2, .2, .2]},
    # A warship on watch round the station, 2.6 km long (examples/world/Destroyer.h): the length is ours, the reference books say 1.6. The station pulls as if it were of water.
    {"id": "film-star-destroyer", "name": "Star Destroyer", "radiusKm": 1.331, "km": 210, "phase": 2.4, "ship": True, "round": "film-death-star", "color": [.2, .2, .2]},
]

# "Pitch Black" (2000): a dry world of three suns where night falls only when a neighbour hides the sun, once in 22 years. In the film the planet stands between
# its suns; no such place is stable. Here it goes round the small red star, close to it, and that star shares 22 years with a yellow giant and its hot neighbour,
# thirteen times as far as the Earth from the Sun: tools/world/three_suns.py follows these orbits and the eclipses. The far pair is as old as the red dwarf,
# 0.9 Gyr: 2.2 Suns have just swollen up, 1.9 not yet. All sizes, masses and orbits are ours; the film gives three suns, their colours, 22 years and the rings.
# jd: the middle of the eclipse, where all phases are given; the planet stands then between its star and the far pair.
SUNS3 = {"star": {"id": "film-m6-117-star", "name": "M6-117 A", "kelvin": 3800, "radiusSun": .53, "massSun": .55, "around": "main", "companions": [
    {"id": "film-m6-117-b", "name": "M6-117 B", "kelvin": 5000, "radiusSun": 8.1, "massSun": 2.2, "au": 13.1, "days": 8035, "e": .05, "phase": .55, "apsis": 0, "tilt": 6},
    {"id": "film-m6-117-c", "name": "M6-117 C", "kelvin": 8200, "radiusSun": 2.57, "massSun": 1.9, "host": "film-m6-117-b", "au": 2.4, "days": 670.6, "e": .05, "phase": 2.1, "apsis": 0, "tilt": 8}]},
    "ra": 212, "dec": -24, "pc": 640, "jd": 2461406.375}
SUNS3_AT = .4                                                                   # rad: where planet and neighbour stand in the middle of the eclipse
SUNS3_PLANETS = [
    {"id": "film-m6-117-giant", "name": "M6-117 g", "radiusEarth": 10.83, "au": .1944, "e": .004, "apsis": SUNS3_AT, "lean": .8, "node": SUNS3_AT, "dayHours": 17, "tiltDeg": 32, "season": .1, "color": "#5c4c3c", "dark": .12, "mass": 75, "rings": {"inner": 1.16, "outer": 1.66, "depth": 3.4, "seed": 7, "bright": .38}},
    {"id": "film-m6-117", "name": "M6-117", "radiusEarth": .97, "au": .24, "e": .012, "apsis": SUNS3_AT, "dayHours": 52, "tiltDeg": 25, "season": .3, "color": "#b98a5a", "bright": .27, "cloud": .06, "mass": .9, "vistas": "buttes,hoodoos,canyon", "soil": [.300, .180, .105], "sand": [.440, .300, .185],
     "pillar": {"lat": -38.6, "lon": -6, "tallM": 14},      # ours: level sand, 3 m within 60 m around, no hill higher than half a degree, so that three low suns lay three clear shadows (examples/world/Pillar.h)
     "spires": {"lat": -35.7, "lon": 3.2, "seed": 7, "flock": 9000},      # ours: 4.5 m of unevenness within 170 m, hills five degrees high round it; the near sun is covered there while it stands 22-36 degrees high, the far pair is down
     "air": {"pressurePa": 90000, "oxygenPpm": 180000, "carbonDioxidePpm": 5000, "oceanPermille": 5}},
]


def light(star, au):
    return star["radiusSun"] ** 2 * (star["kelvin"] / 5772) ** 4 / au ** 2


def suns3_light():
    """Of all three over the planet, against the Sun over the Earth."""
    s, p = SUNS3["star"], SUNS3_PLANETS[1]
    return [light(s, p["au"])] + [light(c, s["companions"][0]["au"]) for c in s["companions"]]


def suns3(numbers):
    row = {**SUNS3, "cinema": True, "drawn": ["place", "orbit", "planet"], "planets": []}
    m = SUNS3["star"]["massSun"]
    for q in SUNS3_PLANETS:
        o = {k: q[k] for k in ("id", "name", "radiusEarth", "au", "e", "apsis", "lean", "node", "dayHours", "tiltDeg", "season", "color", "rings", "bright", "pillar", "sites", "spires") if k in q}
        o["phase"], o["days"] = round(SUNS3_AT - q["apsis"], 4), round(365.25 * math.sqrt(q["au"] ** 3 / m), 4)
        if "air" in q:
            n = numbers[q["id"]]
            n["name"], n["locked"], n["dayHours"], n["tiltDeg"], n["vistas"] = q["name"], False, q["dayHours"], q["tiltDeg"], q["vistas"]
            n["make"]["env"][10:12] = q["tiltDeg"] * 10, q["dayHours"]
            n["make"]["cloud"] = q["cloud"]
            n["plants"] = {"canopy": None, "ground": None, "aquatic": None}         # the film shows bare ground and old bones
            n["cast"] = "three-suns"
            n["ground"].update(soil=q["soil"], sand=q["sand"])
            o["numbers"] = n
            print(f"{q['id']}: {n['climate']} {n['surfaceC']} C, {n['pressurePa'] / 1e5:.3g} bar, {n['gravityG']} g, sea {n['sea']}, {o['days']} days, light {[round(v, 3) for v in suns3_light()]}")
        else:
            flux = light(SUNS3["star"], q["au"])
            o["gas"] = {"massEarth": q["mass"], "gravityG": round(q["mass"] / q["radiusEarth"] ** 2, 2), "fluxEarth": round(flux, 3), "teqK": round(278.5 * flux ** .25), "locked": False, "hours": q["dayHours"], "dark": q["dark"], "estimated": ["mass"]}
        row["planets"].append(o)
    return row


# "Star Wars" again: a desert that goes round a close pair of stars, 23 hours in a day and 304 days in a year by the reference books. The film shows a white-yellow sun
# and a redder one; what they are and how far apart is ours, so that the year comes out and the orbit stands (Holman & Wiegert 1999, 10.1086/300695).
TATOO = {"star": {"id": "film-tatoo-1", "name": "Tatoo I", "kelvin": 5650, "radiusSun": .975, "massSun": .98,
                  "companions": [{"id": "film-tatoo-2", "name": "Tatoo II", "kelvin": 4950, "radiusSun": .78, "massSun": .8, "au": .12, "e": .05, "phase": 2.3, "apsis": .7, "tilt": 0}]}, "ra": 118, "dec": 24, "pc": 1.3e7}
TATOOINE = {"id": "film-tatooine", "name": "Tatooine", "sites": {"lat": 5.941, "lon": 3.282},      # the farm; the gorges and the town lie round it (examples/planet/Sites.h)
            "year": 304, "e": .02, "phase": .6, "mass": .8, "radius": .93, "day": 23, "tilt": 12, "color": "#c79a68", "bright": .3, "cloud": .05,
            "kept": [{"kind": "buttes", "place": [-1.3779565243, -47.1453512517, -0.7442528844, 1317670162]}, {"kind": "buttes", "place": [34.6263941217, -131.5046430392, 2.2326185465, 3574849981]}, {"kind": "playa", "place": [-0.5942598816, 128.7270283613, -0.7402016385, 1336158406]}],      # the buttons lead there, whatever new kinds of places the generator gets (Vistas.h)
            "vistas": "playa,gorges,buttes,hoodoos", "sandSea": .34, "veil": .14,          # a storm through which rocks a kilometre away still show
            "clear": {"miePermille": 750, "hazeMicroPerM": 78, "dustPermille": 400, "mieTint": [1000, 800, 620]},  # a calm day: the model gives the dust of a year with its storms
            "soil": [.43, .275, .155], "sand": [.56, .385, .225], "rock": [.33, .205, .125],
            "air": {"pressurePa": 90000, "oxygenPpm": 205000, "carbonDioxidePpm": 3000, "oceanPermille": 2}}


def shines(s):
    return s["radiusSun"] ** 2 * (s["kelvin"] / 5772) ** 4


def stable(m1, m2, au, e):
    """The nearest orbit round both stars that stands, au (Holman & Wiegert 1999, eq. 3)."""
    mu = m2 / (m1 + m2)
    return au * (1.60 + 5.10 * e - 2.22 * e * e + 4.12 * mu - 4.27 * e * mu - 5.09 * mu * mu + 4.61 * e * e * mu * mu)


def two_suns():
    """Where the desert stands and the light it gets there, for the climate: that of both suns on the average, as if of one star of their mean colour."""
    a, b = TATOO["star"], TATOO["star"]["companions"][0]
    mass, light = a["massSun"] + b["massSun"], shines(a) + shines(b)
    au = ((TATOOINE["year"] / 365.25) ** 2 * mass) ** (1 / 3)
    return au, light / au ** 2, (shines(a) * a["kelvin"] + shines(b) * b["kelvin"]) / light, stable(a["massSun"], b["massSun"], b["au"], b["e"])


def tatooine(numbers):
    au, light, _, edge = two_suns()
    q, n, pair = TATOOINE, numbers[TATOOINE["id"]], TATOO["star"]["companions"][0]
    pair["days"] = round(365.25 * math.sqrt(pair["au"] ** 3 / (TATOO["star"]["massSun"] + pair["massSun"])), 4)
    n["name"], n["plants"], n["locked"], n["dayHours"], n["tiltDeg"], n["vistas"], n["stormVeil"] = q["name"], {"canopy": None, "ground": None, "aquatic": None}, False, q["day"], q["tilt"], q["vistas"], q["veil"]
    n["kept"] = q["kept"]
    n = numbers[q["id"]] = {"sites": q["sites"], **n}
    n["cast"] = "tatooine"                                                # whose beasts live there: src/FilmBeasts.h
    n["make"]["env"][10:12] = q["tilt"] * 10, q["day"]
    n["make"]["cloud"], n["make"]["sandSea"] = q["cloud"], q["sandSea"]
    n["air"].update(q["clear"])
    n["ground"].update({k: q[k] for k in ("soil", "sand", "rock")})
    print(f"{q['id']}: {n['climate']} {n['surfaceC']} C, {n['gravityG']} g, sea {n['sea']}, {q['year']} days, {au:.4f} au, light {light:.3f}, stable from {edge:.3f} au, suns round each other in {pair['days']} days")
    p = {"id": q["id"], "name": q["name"], "radiusEarth": q["radius"], "au": round(au, 4), "days": q["year"], "e": q["e"], "phase": q["phase"], "dayHours": q["day"], "tiltDeg": q["tilt"], "color": q["color"], "bright": q["bright"], "numbers": n}
    return {**TATOO, "cinema": True, "drawn": ["place", "orbit", "planet"], "planets": [p]}


# "Dune": the novel puts its planet at Canopus, a star that exists. Its size and light: Domiciano de Souza et al. 2021 (10.1051/0004-6361/202140478), 7.184 mas at 94.8 pc
# and a flux of 59.2e-6 erg/cm2/s. Such a giant is some tens of millions of years old, too young for air with oxygen: the climate is that of an older planet in the same light.
# From the film come the name, the lack of water and the two moons; the numbers are ours. sandSea: share of the planet under sand. storms: share of its sky under them.
CANOPUS = {"star": {"id": "film-canopus", "name": "Canopus", "kelvin": 7650, "radiusSun": 73.2, "massSun": 9.8}, "ra": 95.988, "dec": -52.696, "pc": 94.8}
ARRAKIS = {"id": "film-arrakis", "name": "Arrakis", "mass": .75, "radius": .92, "light": 1.25, "ageGyr": 2, "e": .01, "phase": 2.6, "day": 22, "tilt": 3, "color": "#c39a63", "bright": .3, "seed": 1965,
           "vistas": "buttes,canyon,hoodoos", "sandSea": .76, "storms": .05, "caps": 25, "craters": .15, "soil": [.265, .155, .088], "rock": [.172, .100, .060], "sand": [.54, .375, .205],
           # Rings of open sand without a rock, where the sandworm lives (examples/planet/SandWorm.h, planet_sandworm looks at the ground there); the button leads to the first.
           # The yard before the door of «Капель», the settlement in the rock (examples/world/Cistern.h), and the way in; in the cliff north of the town of `basin`.
           "cistern": [4.413724, 35.799872, -.527],
           "sandworm": {"places": [[5.041, -121.935], [-22.808, -18.754], [-21.412, 153.462], [-17.082, -116.719], [-12.64, -48.917], [10.046, -86.711], [16.579, 62.104], [18.351, 50.681], [32.041, -15.822], [2.687, -10.75]]},
           # A bowl among torn rocks where our own town stands (examples/planet/Basin.h): latitude, longitude, turn, seed. The place was looked for: level ground at the edge of the sand.
           "basin": [4.4, 35.8, .4, 7],
           "air": {"pressurePa": 95000, "oxygenPpm": 205000, "carbonDioxidePpm": 400, "oceanPermille": 2}}
ARRAKIS_MOONS = [
    {"id": "film-arrakis-moon-1", "name": "Moon 1", "radiusKm": 900, "km": 190000, "phase": 1.4, "color": [.30, .27, .23], "soil": [.30, .27, .23], "rock": [.24, .215, .185], "sand": [.34, .31, .27]},
    {"id": "film-arrakis-moon-2", "name": "Moon 2", "radiusKm": 330, "km": 120000, "phase": 2.0, "color": [.17, .16, .15], "soil": [.17, .16, .15], "rock": [.13, .122, .115], "sand": [.20, .19, .175]},
]


def arrakis_asks():
    """The planet, and its moons as worlds of rock without air. The model takes no body lighter than a thousandth of the Earth or smaller than a tenth."""
    q, sun = ARRAKIS, {"starTemperatureK": CANOPUS["star"]["kelvin"], "starMassSun": 1.6, "ageGyr": ARRAKIS["ageGyr"], "semiMajorAU": round(ARRAKIS["light"] ** -.5, 4), "starLuminositySun": 1}
    return [{"id": q["id"], "exoplanet": {**sun, "massEarth": q["mass"], "radiusEarth": q["radius"], **q["air"]}}] + [
        {"id": m["id"], "exoplanet": {**sun, "massEarth": max(.001, mass(m["radiusKm"])), "radiusEarth": max(.1, m["radiusKm"] / EARTH_KM), "waterOceans": 0, "volatilesPermille": 0}} for m in ARRAKIS_MOONS]


def arrakis(numbers):
    s, q, n = CANOPUS["star"], ARRAKIS, numbers[ARRAKIS["id"]]
    au = round(math.sqrt(shines(s) / q["light"]), 2)
    n["name"], n["locked"], n["dayHours"], n["tiltDeg"], n["seed"], n["craters"] = q["name"], False, q["day"], q["tilt"], q["seed"], q["craters"]
    n["plants"] = {"canopy": None, "ground": None, "aquatic": None}
    n["ground"].update({k: q[k] for k in ("soil", "sand", "rock")})
    n["vistas"], n["cast"], n["basin"] = q["vistas"], "arrakis", q["basin"]
    m = n["make"]
    m["env"][6], m["env"][10:13] = q["caps"], [q["tilt"] * 10, q["day"], round(au * 1000)]
    m["sandSea"], m["storms"] = q["sandSea"], q["storms"]
    p = {"id": q["id"], "name": q["name"], "radiusEarth": q["radius"], "massEarth": q["mass"], "au": au, "days": round(365.25 * math.sqrt(au ** 3 / s["massSun"]), 2), "e": q["e"], "phase": q["phase"], "dayHours": q["day"], "tiltDeg": q["tilt"], "color": q["color"], "bright": q["bright"], "sandworm": q["sandworm"], "cistern": q["cistern"], "moons": []}
    for o in ARRAKIS_MOONS:
        r, days, k = o["radiusKm"], round(month(q["mass"], o["km"], o["radiusKm"]), 4), numbers[o["id"]]
        g = G * mass(r) * EARTH_KG / (r * 1000) ** 2 / 9.80665
        k.update(name=o["name"], radiusKm=r, gravityG=round(g, 4), dayHours=round(days * 24, 2), tiltDeg=0, locked=False, plants={"canopy": None, "ground": None, "aquatic": None})
        k["make"]["env"][0] = round(g * 1000)
        k["ground"].update({c: o[c] for c in ("soil", "sand", "rock")})
        p["moons"].append({**{c: o[c] for c in ("id", "name", "radiusKm", "km", "phase", "color")}, "e": 0, "days": days, "numbers": k})
        print(f"{o['id']}: {k['surfaceC']} C, {k['gravityG']} g, {days} days")
    print(f"{q['id']}: {n['climate']} {n['surfaceC']} C, {n['pressurePa'] / 1e5:.3g} bar, {n['gravityG']} g, sea {n['sea']}, {p['days']} days, {au} au")
    return {**CANOPUS, "drawn": ["orbit", "planet"], "planets": [{**p, "numbers": n}]}


def yavin(numbers):
    s = YAVIN["star"]
    sun = s["radiusSun"] ** 2 * (s["kelvin"] / 5772) ** 4
    row = {**YAVIN, "drawn": ["place", "orbit", "planet"], "planets": []}
    p = {**GIANT, "days": round(365.25 * math.sqrt(GIANT["au"] ** 3 / s["massSun"]), 4), "gas": {"massEarth": GIANT_MASS, "gravityG": round(GIANT_MASS / GIANT["radiusEarth"] ** 2, 2), "fluxEarth": round(sun / GIANT["au"] ** 2, 3), "teqK": 262, "locked": False, "hours": GIANT["dayHours"], "estimated": ["mass"]}, "moons": []}
    for m in MOONS:
        pull = 3.986004e14 * GIANT_MASS
        if "round" in m:
            pull = 6.6743e-11 * 4 / 3 * math.pi * (next(h["radiusKm"] for h in MOONS if h["id"] == m["round"]) * 1000) ** 3 * 1000
        days = 2 * math.pi * math.sqrt((m["km"] * 1000) ** 3 / pull) / 86400
        o = {**{k: m[k] for k in ("id", "name", "radiusKm", "km", "phase", "color")}, "e": 0, "days": round(days, 4)}
        if "air" in m:
            o["bright"] = m["bright"]
            n = numbers[m["id"]]
            n["name"], n["locked"], n["dayHours"], n["tiltDeg"] = m["name"], False, round(days * 24, 1), GIANT["tiltDeg"]
            n["make"]["env"][10:12] = GIANT["tiltDeg"] * 10, round(days * 24)
            n["rainMm"] = n["make"]["env"][7] = m["rain"]           # jungle, as the film shows it: the model alone gives half of this
            n["cast"] = "yavin"
            n["plants"]["generated"] = True      # its jungle is grown from its numbers (examples/planet/Herbs.h)
            o["numbers"], o["radiusKm"] = n, n["radiusKm"]      # the map is a few kilometres off what was asked for, and the ball must be as large
            print(f"{m['id']}: {n['climate']} {n['surfaceC']} C, {n['gravityG']} g, sea {n['sea']}, {o['days']} days")
        elif "ship" in m:
            o["ship"], o["round"] = True, m["round"]
        else:
            o["station"], o["turn"] = True, m["turn"]
        p["moons"].append(o)
    row["planets"].append(p)
    return row


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--bin", type=Path, required=True)
    tool = p.parse_args().bin / "genesis_globe"
    asks = [{"id": q["id"], "exoplanet": {"starTemperatureK": 5700, "starMassSun": 1, "ageGyr": 4.5, "semiMajorAU": round(q["light"] ** -.5, 4), "starLuminositySun": 1, "massEarth": q["mass"], "radiusEarth": q["radius"], **q["air"], "photosynthesisEdgeNm": 750}} for q in PLANETS + [{**m, "radius": m["radiusKm"] / 6371} for m in MOONS if "air" in m]]
    # Three suns of 3800, 5000 and 8200 K: the model takes one, as strong as all and of the temperature between them.
    three, q = suns3_light(), SUNS3_PLANETS[1]
    kelvin = round(sum(f * t for f, t in zip(three, (3800, 5000, 8200))) / sum(three))
    asks.append({"id": q["id"], "exoplanet": {"starTemperatureK": kelvin, "starMassSun": 1, "ageGyr": .9, "semiMajorAU": round(sum(three) ** -.5, 4), "starLuminositySun": 1, "massEarth": q["mass"], "radiusEarth": q["radiusEarth"], **q["air"]}})
    au, light, kelvin, _ = two_suns()
    asks.append({"id": TATOOINE["id"], "exoplanet": {"starTemperatureK": round(kelvin), "starMassSun": 1, "ageGyr": 4.5, "semiMajorAU": round(light ** -.5, 4), "starLuminositySun": 1, "massEarth": TATOOINE["mass"], "radiusEarth": TATOOINE["radius"], **TATOOINE["air"]}})
    asks.append(film_pandora.ask())
    asks += arrakis_asks()
    with tempfile.NamedTemporaryFile("w", encoding="utf-8", suffix=".txt") as f:
        f.write("".join(json.dumps(a) + "\n" for a in asks))
        f.flush()
        run = subprocess.run([str(tool), "--numbers", f.name], capture_output=True, text=True, encoding="utf-8")
    if run.stderr:
        raise SystemExit(run.stderr)
    numbers = json.loads("{" + ",".join(run.stdout.split("\n")[:-1]) + "}")
    row = {"star": HOLE, **PLACE, "drawn": ["place", "orbit", "planet"], "planets": []}
    for q in PLANETS:
        a = q["at"] * METRE * HOLE["massSun"]
        n = numbers[q["id"]]
        # No film shows anything that grows there.
        n["name"], n["plants"], n["locked"] = q["name"], {"canopy": None, "ground": None, "aquatic": None}, q["day"] == 0
        if q["day"]:
            n["dayHours"], n["tiltDeg"] = q["day"], q["tilt"]
            n["make"]["env"][10:12] = q["tilt"] * 10, q["day"]
        n["make"]["cloud"] = q["cloud"]
        if "soil" in q:
            n["ground"].update({k: q[k] for k in ("soil", "sand", "rock") if k in q})
        if "haze" in q:            # frozen gas in the air, not dust of the ground
            n["air"]["mieTint"] = q["haze"]
        if "vistas" in q:
            n["vistas"] = q["vistas"]
        if "glacier" in q:         # one glacier from pole to pole, no open sea and no floes (planet/Glacier.h)
            n["glacier"], n["sea"] = True, "none"
        if "shallow" in q:         # metres of water over a bed that is flat from pole to pole (planet/Shoals.h)
            n["shallowM"], n["deepM"] = q["shallow"]
        o = {"id": q["id"], "name": q["name"], "radiusEarth": q["radius"], "au": round(a / AU, 4), "days": round(2 * math.pi * math.sqrt(a ** 3 / (SUN * HOLE["massSun"])) / 86400, 4), "e": q["e"], "phase": q["phase"], "dayHours": q["day"], "tiltDeg": q["tilt"], "color": q["color"], "bright": q["bright"]}
        if "surge" in q:
            o["surge"] = q["surge"]
        if "clock" in q:            # the clocks beside the planet (examples/world/fall.js) go as on the last steady orbit of the hole, where the film has it; it is drawn farther out
            o["clock"] = q["clock"]
        if "camp" in q:             # a level place of the canyon there, 120 m from its river; kind and place keep the canyon where the seed once put it (Vistas.h), world_verdure looks at it
            o["camp"] = q["camp"]
        row["planets"].append({**o, "numbers": n})
        print(f"{q['id']}: {n['climate']} {n['surfaceC']} C, {n['pressurePa'] / 1e5:.3g} bar, {n['gravityG']} g, sea {n['sea']}, {o['days']} days, {o['au']} au")
    (ROOT / "examples/site/films/systems.json").write_text('{"systems":[\n' + ",\n".join(json.dumps(r, ensure_ascii=False, separators=(",", ":")) for r in (row, yavin(numbers), tatooine(numbers), suns3(numbers), film_pandora.row(numbers), arrakis(numbers))) + "\n]}\n", encoding="utf-8")


if __name__ == "__main__":
    main()
