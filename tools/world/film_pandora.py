"""Pandora of "Avatar" for films.py (docs/film-planets.md): the star is the real Alpha Centauri A with its real companion B, the giant and its moon stand where the film puts them.

    python3 tools/world/film_pandora.py        # what follows from the numbers: size of the giant in the sky, eclipses, tides, lights of the night
"""
import math

G, EARTH_KG, EARTH_M, AU, SUN_LUX = 6.6743e-11, 5.9722e24, 6.371e6, 1.495978707e11, 133000        # sunlight over the air at 1 au
# Akeson et al. 2021, 10.3847/1538-3881/abfaff: masses, radii, light, orbit of B round A (17.493 arcsec at 1.3319 pc). phase: mean anomaly at the epoch of the scene, from the periastron of 1955.564.
A = {"id": "film-pandora-star", "around": "main", "name": "Alpha Centauri A", "kelvin": 5800, "radiusSun": 1.2175, "massSun": 1.0788}
LIGHT = 1.5059
B = {"id": "film-pandora-b", "name": "Alpha Centauri B", "kelvin": 5230, "radiusSun": .8591, "massSun": .9092, "au": 23.3, "e": .5195, "phase": 5.626, "days": 29133, "tilt": 4, "far": True}
B_LIGHT = .4981
PLACE = {"ra": 219.9, "dec": -60.83, "pc": 1.3319}
# The film gives the giant 119 000 km across and "a little denser than Jupiter": 200 Earths. Its place is ours: at 1.35 au the air of the film keeps water liquid.
GIANT = {"id": "film-polyphemus", "name": "Polyphemus", "radiusEarth": 9.35, "au": 1.35, "e": .02, "phase": 2.4, "dayHours": 10.3, "tiltDeg": 5, "color": "#6f86b8", "tint": [.62, .80, 1.22]}
GIANT_MASS = 200
# The film: .8 g, 1.1 bar, a fifth more dense than ours, 18 % of carbon dioxide, oxygen as on the Earth. Across, the way round the giant and its slight ellipse are ours.
MOON = {"id": "film-pandora", "name": "Pandora", "mass": .645, "radius": .898, "km": 380000, "e": .001, "phase": 1.9, "bright": .2, "rain": 2600, "air": {"pressurePa": 111000, "oxygenPpm": 200000, "carbonDioxidePpm": 180000, "oceanPermille": 600}}
# Islands of rock over a wooded valley where the giant stands 48 degrees high (examples/planet/Isles.h). Pure fiction: nothing known holds rock in the air. along: the way of the valley, floor: its height over the radius, m. wide: how far others like them stand round it, km (IsleLand.h).
ISLES = {"lat": 14.8018, "lon": -40.2992, "along": 94, "floor": 1753, "seed": 7, "wide": 130}
# The valley under them stays where it is, whatever new kinds of places the generator gets (Vistas.h).
KEPT = [{"kind": "valley", "place": [14.7988070737, -40.2991820288, 3.0639654146, 4045384009]}]
DAYS = 2 * math.pi * math.sqrt((MOON["km"] * 1e3) ** 3 / (G * EARTH_KG * (GIANT_MASS + MOON["mass"]))) / 86400


def ask():
    return {"id": MOON["id"], "exoplanet": {"starTemperatureK": A["kelvin"], "starMassSun": A["massSun"], "ageGyr": 5.3, "semiMajorAU": GIANT["au"], "starLuminositySun": LIGHT, "massEarth": MOON["mass"], "radiusEarth": MOON["radius"], **MOON["air"], "photosynthesisEdgeNm": 750}}      # its woods are as green as in the film, whatever src/Foliage.h would give them


def row(numbers):
    n = numbers[MOON["id"]]
    if n["climate"] != "temperate" or n["sea"] != "water" or not n["plants"]["canopy"]:
        raise SystemExit(f"{MOON['id']}: {n['climate']}, {n['sea']}: no woods there")
    # One side always looks at the giant, so a day is a way round it. rain: jungle, as the film shows it, the model gives a third of this. glow: the light of living things at night (Air.h, aLife), invented. cast: by the model no animal lives in this air; those of the film are put there (src/Pandora.h).
    n.update(name=MOON["name"], dayHours=round(DAYS * 24, 1), tiltDeg=GIANT["tiltDeg"], locked=False, rainMm=MOON["rain"], radiusKm=round(MOON["radius"] * 6371), vistas="towers,valley,bay,ranges", glow=2, glade=30, isles=ISLES, kept=KEPT, cast="pandora")
    # The haze of the pictures of the film is green-blue and thick; the model's air is clear and blue. Chosen, not worked out.
    n["air"].update(miePermille=3400, mieTint=[620, 1120, 980])
    n["make"]["env"][7], n["make"]["env"][10:12] = MOON["rain"], [GIANT["tiltDeg"] * 10, round(DAYS * 24)]
    n["plants"]["canopy"].update(cover=.88, heightM=38, crownM=13, flora="woven")
    # Under those trees undergrowth and beds of bright flowers grown from the numbers (examples/planet/Herbs.h), as the owner's picture shows the land under the mountains.
    n["plants"].update(undergrowth=True, blooming=5)
    moon = {"id": MOON["id"], "name": MOON["name"], "radiusKm": n["radiusKm"], "km": MOON["km"], "phase": MOON["phase"], "color": n["plants"]["canopy"]["leafColor"], "e": MOON["e"], "days": round(DAYS, 4), "bright": MOON["bright"], "numbers": n}
    gas = {"massEarth": GIANT_MASS, "gravityG": round(GIANT_MASS / GIANT["radiusEarth"] ** 2, 2), "fluxEarth": round(LIGHT / GIANT["au"] ** 2, 3), "teqK": round(278.5 * (LIGHT / GIANT["au"] ** 2 * (1 - .34)) ** .25), "locked": False, "hours": GIANT["dayHours"], "estimated": []}
    giant = {**GIANT, "days": round(365.25 * math.sqrt(GIANT["au"] ** 3 / A["massSun"]), 4), "gas": gas, "moons": [moon]}
    print(f"{MOON['id']}: {n['climate']} {n['surfaceC']} C, {n['pressurePa'] / 1e5:.3g} bar, {n['gravityG']} g, sea {n['sea']}, {DAYS * 24:.1f} hours")
    return {"star": {**A, "companions": [B]}, **PLACE, "cinema": True, "drawn": ["place", "orbit", "planet"], "planets": [giant]}


def follows():
    """What the page and the guide say of it."""
    r, a, R, n = MOON["radius"] * EARTH_M, MOON["km"] * 1e3, GIANT["radiusEarth"] * EARTH_M, 2 * math.pi / (DAYS * 86400)
    half = math.asin(R / a)                                                          # of the giant in the sky
    lift = GIANT_MASS / MOON["mass"] * (r / a) ** 3 * r                              # m: a sea at rest under the giant stands so much higher
    k2q, sun = .3 / 100, SUN_LUX * LIGHT / GIANT["au"] ** 2                          # as the Earth's rock; lux
    heat = 10.5 * k2q * n ** 5 * r ** 5 / G * MOON["e"] ** 2 / (4 * math.pi * r * r)
    b = [SUN_LUX * B_LIGHT / (B["au"] * (1 + s * B["e"])) ** 2 for s in (1, -1)]
    return {"day_h": DAYS * 24, "giant_deg": 2 * math.degrees(half), "giant_moons": 2 * math.degrees(half) / .52, "eclipse_h": half / math.pi * DAYS * 24, "eclipse_each_day": GIANT["tiltDeg"] < math.degrees(half), "sun_lux": sun,
            "full_giant_lux": sun * .5 * (R / a) ** 2, "companion_lux": b, "tide_m": 2 * 3 * MOON["e"] * lift * .7, "heat_W_m2": heat, "heat_of_earth": heat / .09, "hill": a / (GIANT["au"] * AU * (GIANT_MASS * EARTH_KG / (3 * A["massSun"] * 1.989e30)) ** (1 / 3)), "light_cost_W_m2": 5 * math.pi / 400}


if __name__ == "__main__":
    for k, v in follows().items():
        print(k, v)
