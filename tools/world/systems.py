"""Systems of other stars for the world viewer: examples/world/systems.json.

  python3 tools/world/systems.py            writes it; --check: fails when it is out of date

One system for each star with a planet in the public atlas (examples/planets/atlas.json), with all its known planets from
the catalogue (examples/catalog/archive.csv, NASA Exoplanet Archive). Sizes, distances, eccentricities and periods are the
catalogue's; `drawn` names what nobody has measured and the viewer makes up: the turn of the orbit in the sky and the place
of the planet on it, for hypothetical planets the place in the Galaxy too. Hypothetical planets have invented moons (moons.py, docs/invented-moons.md), real ones none.

After them come the systems of GAS: planets without a ground, from cold to the hottest. Such a planet has `gas`, what its
air and clouds are computed from: the numbers of the catalogue and of the model (examples/catalog/planets.json).
"""
import csv, json, math, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / "examples/world/systems.json"
GAS = ("eps Eri b", "bet Pic b", "GJ 1214 b", "GJ 436 b", "WASP-107 b", "WASP-39 b", "HD 189733 b", "51 Peg b", "HD 209458 b", "WASP-121 b", "WASP-12 b", "KELT-9 b")
SPIN = {"bet Pic b": 9.0}                                     # hours, by its changing brightness: arXiv:2607.13133


def slug(name):
    return re.sub(r"[^a-z0-9]+", "-", name.lower().replace("'", "")).strip("-")


def key(name):
    return re.sub(r"[^a-z0-9]", "", {"proxima-b": "Proxima Cen b"}.get(name, name).lower())


def number(row, name):
    return float(row[name]) if row[name] else None


def turn(name):
    """The number course.js of the site makes from a planet's address, so both viewers put a made-up star at one place."""
    h = 7
    for c in name:
        h = (h * 31 + ord(c)) % 9973
    return h


def radius(mass):
    """Of a planet with only a mass, Earth's radii: rock, then gas (Chen and Kipping 2017, their mean lines)."""
    return mass ** .279 if mass < 2.04 else min(.808 * mass ** .589, 12)


def world(name, row=None, slug_=None, request=None):
    q = request or {}
    r, m = (number(row, "radius"), number(row, "mass")) if row else (q.get("radiusEarth"), q.get("massEarth"))
    mstar = number(row, "mstar") if row else q.get("starMassSun")
    au, days = (number(row, "au"), number(row, "period")) if row else (q.get("semiMajorAU"), None)
    if au is None and days and mstar:
        au = (mstar * (days / 365.25) ** 2) ** (1 / 3)
    if days is None and au and mstar:
        days = 365.25 * math.sqrt(au ** 3 / mstar)
    if r is None and m:
        r = radius(m)
    if not (r and au and days):
        return None
    o = {"id": slug_ or slug(name), "name": name, "radiusEarth": round(r, 4), "au": round(au, 6), "days": round(days, 5), "e": (number(row, "ecc") if row else 0) or 0}
    if slug_:
        o["globe"] = slug_
    return o


def envelope(row, c, i):
    """What the clouds of a planet without a ground are computed from; None: it has a ground."""
    if c["surface"][i] != 0:
        return None
    flux, teq = c["flux"][i], c["teq"][i]
    warm = 278.6 * flux ** .25                                # by the light of the star alone, nothing sent back
    o = {"massEarth": c["mass"][i], "gravityG": c["g"][i], "fluxEarth": flux, "teqK": round(warm, 1), "locked": bool(c["locked"][i]),
         "hours": round(number(row, "period") * 24, 3) if c["locked"][i] else SPIN.get(row["name"]),
         "estimated": [k for k, m in (("radius", "r"), ("mass", "m")) if m in c["est"][i]]}
    if teq and teq > 1.5 * warm:
        o["ownK"] = teq                                       # young, still hot by itself
    return o


def build():
    doc = json.loads((ROOT / "examples/catalog/planets.json").read_text(encoding="utf-8"))["columns"]
    at = {n: i for i, n in enumerate(doc["name"])}
    rows = list(csv.DictReader(open(ROOT / "examples/catalog/archive.csv", encoding="utf-8")))
    by = {key(r["name"]): r for r in rows}
    systems, moons = [], json.loads((ROOT / "tools/world/invented_moons.json").read_text(encoding="utf-8"))

    def system(row, name=None):
        s = {"star": {"id": slug(row["host"]), "name": row["host"], "kelvin": number(row, "teff"), "radiusSun": number(row, "rstar"), "massSun": number(row, "mstar")},
             "ra": number(row, "ra"), "dec": number(row, "dec"), "pc": number(row, "pc"), "drawn": ["orbit"], "planets": []}
        for r in rows:
            w = r["host"] == row["host"] and world(r["name"], r, name if r is row else None)
            if w:
                gas = envelope(r, doc, at[r["name"]])
                s["planets"].append({**w, "gas": gas} if gas and "globe" not in w else w)
        return s

    for p in json.loads((ROOT / "examples/planets/atlas.json").read_text(encoding="utf-8"))["planets"]:
        q = {} if isinstance(p, str) else p["exoplanet"]
        name = p if isinstance(p, str) else p["slug"]
        base = q.get("planet", name)
        row = by.get(key(base))
        if row is None and isinstance(p, str):
            continue                                          # of the Solar System
        if row is not None and name == base:
            systems.append(system(row, name))
        elif row is not None:                                 # the same planet with another answer to an open question
            star = {"id": slug(row["host"]) + "-of-" + name, "name": row["host"], "kelvin": number(row, "teff"), "radiusSun": number(row, "rstar"), "massSun": number(row, "mstar")}
            systems.append({"star": star, "ra": number(row, "ra"), "dec": number(row, "dec"), "pc": number(row, "pc"), "variantOf": base, "drawn": ["orbit", "planet"],
                            "planets": [world(q.get("name", row["name"]), row, name)]})
        else:
            k, lum = q["starTemperatureK"], q["starLuminositySun"]
            h = turn(name)
            systems.append({"star": {"id": "star-of-" + name, "name": None, "kelvin": k, "radiusSun": round(math.sqrt(lum) * (5772 / k) ** 2, 4), "massSun": q["starMassSun"]},
                            "ra": h % 360, "dec": h % 80 - 40, "pc": 1839.6, "drawn": ["place", "orbit", "planet"], "planets": [world(q["name"], None, name, q) | {"moons": moons[name]}]})
    systems += [system(by[key(n)]) for n in GAS]
    return json.dumps({"source": "NASA Exoplanet Archive, examples/catalog/archive.csv", "retrieved": json.loads((ROOT / "examples/catalog/archive.json").read_text())["retrieved"], "systems": systems}, ensure_ascii=False, indent=1) + "\n"


def main():
    text = build()
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_text(encoding="utf-8") != text:
            sys.exit("examples/world/systems.json is out of date: run tools/world/systems.py")
        return
    OUT.write_text(text, encoding="utf-8")
    print(f"{OUT.name}: {len(json.loads(text)['systems'])} systems")


if __name__ == "__main__":
    main()
