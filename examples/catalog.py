"""The catalogue of every confirmed planet around other stars: data for examples/catalog (docs/catalog.md).

    python3 examples/catalog.py --fetch                                     # the archive itself -> archive.csv
    python3 examples/catalog.py --planets planets.csv --flags pscomppars.json --refs exoplanets.json --date 2026-12-18
    python3 examples/catalog.py --bin BUILD                                 # archive.csv -> the model -> planets.json

Source: NASA Exoplanet Archive, Planetary Systems Composite Parameters (`pscomppars`). --fetch asks its TAP service;
where that address is closed, the second form joins three public copies of the same table (docs/catalog.md names them).

The archive fills gaps in its table with its own estimates ("Calculated Value"). `est` in archive.csv keeps apart what
was measured and what was filled in: a letter per number (p period, a orbit, r radius, m mass, t temperature).
`lim` marks limits the same way: `m<` is an upper limit, `m>` a lower one. `mass` is mass, msini or nothing.

--bin runs genesis_exoplanet for every planet that has a star, an orbit and a size or a mass. What the archive did not
measure is left to the model, with one exception: the model takes a planet of unknown radius for rock, so past the size
where planets keep gas (4.37 Earth masses, 1.64 Earth radii: Müller et al. 2024, A&A 686, A296) the archive's estimate
goes in. A star without a temperature gets that of a main-sequence star of its mass (Pecaut & Mamajek 2013) and the
planet gets `s` in `est`.
"""
import argparse
import concurrent.futures as cf
import csv
import datetime
import html
import json
import math
import os
import re
import subprocess
import urllib.parse
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE / "catalog"
TAP = "https://exoplanetarchive.ipac.caltech.edu/TAP/sync"
NUMBERS = {"period": "pl_orbper", "au": "pl_orbsmax", "ecc": "pl_orbeccen", "radius": "pl_rade", "mass": "pl_bmasse", "teq": "pl_eqt",
           "teff": "st_teff", "rstar": "st_rad", "mstar": "st_mass", "pc": "sy_dist", "ra": "ra", "dec": "dec"}
MARKS = {"p": "pl_orbper", "a": "pl_orbsmax", "r": "pl_rade", "m": "pl_bmasse", "t": "pl_eqt"}
FIELDS = ["name", "host", "stars", "planets", "year", "method", "facility", *NUMBERS, "spectrum", "kind", "est", "lim", "ref", "link"]
KIND = {"Mass": "mass", "Msini": "msini", "Msin(i)/sin(i)": "mass"}
# Planets with a hand-checked parameter set in src/ExoplanetCatalog.h or examples/planets: the catalogue says the same as the atlas.
KNOWN = {"TRAPPIST-1 d": "trappist-1d", "TRAPPIST-1 e": "trappist-1e", "TRAPPIST-1 f": "trappist-1f", "TRAPPIST-1 g": "trappist-1g",
         "Proxima Cen b": "proxima-b", "Kepler-442 b": "kepler-442b", "Kepler-186 f": "kepler-186f", "Kepler-452 b": "kepler-452b",
         "TOI-700 d": "toi-700d", "LHS 1140 b": "lhs-1140b", "Teegarden's Star b": "teegarden-b", "K2-18 b": "k2-18b"}
ATLAS = {"Kepler-452 b": "atlas/#kepler-452b", "TOI-700 d": "atlas/#toi-700d", "Proxima Cen b": "atlas/#proxima-b",
         "TRAPPIST-1 e": "atlas/#trappist-1e", "TOI-715 b": "toi-715b/"}
GASEOUS_MASS, GASEOUS_RADIUS = 4.37, 1.64
DWARFS = [(.08, 2450), (.1, 2800), (.16, 3050), (.3, 3350), (.5, 3700), (.7, 4450), (.8, 4900), (.9, 5380), (1, 5772), (1.2, 6250),
          (1.4, 6700), (1.6, 7400), (2, 8800)]


def number(v, digits=6):
    if v in (None, ""):
        return ""
    return f"{float(v):.{digits}g}" if abs(float(v)) < 10 ** digits else str(round(float(v)))


def link(tag):
    """The archive writes its references as <a refstr=... href=... target=ref>Author et al. 2026</a>."""
    m = re.match(r"<a refstr=\S+ href=(\S+?)(?:/abstract)? target=ref>\s*(.*?)\s*</a>", tag or "")
    return (html.unescape(m[2]), m[1]) if m else ("", "")


def normal(row):
    """One line of archive.csv from one row of pscomppars with its *_reflink and *lim columns."""
    out = {"name": row["pl_name"], "host": row["hostname"], "stars": row["sy_snum"], "planets": row["sy_pnum"], "year": row["disc_year"],
           "method": row["discoverymethod"], "facility": row["disc_facility"], "spectrum": (row.get("st_spectype") or "").strip()}
    for ours, theirs in NUMBERS.items():
        out[ours] = number(row.get(theirs), 8 if ours in ("ra", "dec") else 6)
    out["est"] = "".join(k for k, c in MARKS.items() if "CALCULATED_VALUE" in (row.get(c + "_reflink") or ""))
    out["lim"] = "".join(k + ("<" if int(row[c + "lim"]) > 0 else ">") for k, c in MARKS.items() if row.get(c + "lim") not in (None, "", 0, "0", 0.0))
    out["kind"] = KIND.get(row.get("pl_bmassprov"), "") if out["mass"] else ""
    out["ref"], out["link"] = link(row.get("disc_refname"))
    return out


def fetch():
    columns = ["pl_name", "hostname", "sy_snum", "sy_pnum", "disc_year", "discoverymethod", "disc_facility", "st_spectype", "pl_bmassprov",
               "disc_refname", *NUMBERS.values(), *(c + s for c in MARKS.values() for s in ("_reflink", "lim"))]
    url = TAP + "?" + urllib.parse.urlencode({"query": f"select {','.join(columns)} from pscomppars", "format": "json"})
    with urllib.request.urlopen(url, timeout=300) as r:
        return [normal(row) for row in json.load(r)]


# The archive's own mass-radius relation (Chen & Kipping 2017; exoplanetarchive.ipac.caltech.edu/docs/pscp_calc.html).
def radius_of(m):
    c, s = (.00346, .279) if m < 2.04 else (-.0925, .589) if m < 132 else (1.25, -.044) if m < 26600 else (-2.85, .881)
    return 10 ** (c + s * math.log10(m))


def mass_of(r):
    c, s = (.00346, .279) if r < 1.23 else (-.0925, .589) if r < 11.1 else (-2.85, .881)
    return 0 if 11.1 <= r <= 14.3 else 10 ** ((math.log10(r) - c) / s)


def copies(planets, flags, refs):
    """The same table from public copies: fresh numbers, marks of estimates (older) and references.

    Marks go with a number only while the number is the same. A newer number is an estimate if it falls on the
    archive's relation and the planet was not found the way that measures it."""
    names = {"pl_name": "planet", "hostname": "host_star", "sy_snum": "stars_in_system", "sy_pnum": "planets_in_system", "disc_year": "discovery_year",
             "discoverymethod": "discovery_method", "disc_facility": "discovery_facility", "pl_orbper": "orbital_period_days",
             "pl_orbsmax": "orbit_semi_major_axis_au", "pl_rade": "radius_earths", "pl_bmasse": "mass_earths", "pl_eqt": "equilibrium_temperature_k",
             "st_spectype": "star_spectral_type", "st_teff": "star_temperature_k", "st_rad": "star_radius_suns", "st_mass": "star_mass_suns",
             "sy_dist": "distance_parsecs", "ra": "ra_degrees", "dec": "dec_degrees"}
    doc = json.loads(flags.read_text(encoding="utf-8"))
    col, prov = doc["columns"], doc["categories"]["pl_bmassprov"]
    at = {n: i for i, n in enumerate(col["pl_name"])}
    ref = {r["pl_name"]: r["disc_refname"] for r in json.loads(refs.read_text(encoding="utf-8"))}
    out = []
    with open(planets, newline="", encoding="utf-8") as f:
        for r in csv.DictReader(f):
            row = {k: r[v] for k, v in names.items()}
            row["disc_refname"], i = ref.get(row["pl_name"]), at.get(row["pl_name"])
            value = {c: float(row[c]) if row[c] else None for c in MARKS.values()}
            transit, m, rad = row["discoverymethod"].startswith("Transit"), value["pl_bmasse"], value["pl_rade"]
            for c in MARKS.values():
                old = col[c][i] if i is not None else None
                if value[c] is None:
                    continue
                if old is not None and abs(value[c] - old) <= 2e-3 * abs(old):
                    guess = bool(col["calculated"][i] >> doc["calculableColumns"].index(c) & 1)
                    row[c + "lim"] = col[c + "lim"][i]
                elif c == "pl_rade":
                    guess = bool(m) and not transit and abs(radius_of(m) / rad - 1) < .012
                elif c == "pl_bmasse":
                    guess = bool(rad) and transit and abs(mass_of(rad) / m - 1) < .03
                else:
                    guess = c == "pl_eqt" and i is not None and bool(col["calculated"][i] >> doc["calculableColumns"].index(c) & 1)
                row[c + "_reflink"] = "CALCULATED_VALUE" if guess else ""
            if i is not None and col["pl_orbeccen"][i] is not None:
                row["pl_orbeccen"] = col["pl_orbeccen"][i]
            known = i is not None and col["pl_bmassprov"][i] is not None
            row["pl_bmassprov"] = prov[col["pl_bmassprov"][i]] if known else "Msini" if row["discoverymethod"] == "Radial Velocity" else "Mass"
            line = normal(row)
            if "m" in line["est"]:
                line["kind"] = ""
            elif line["mass"] and not line["kind"]:
                line["kind"] = "msini" if row["discoverymethod"] == "Radial Velocity" else "mass"
            out.append(line)
    return out


def too_heavy(r, m):
    """A published mass more than twice that of a ball of pure iron of this size (Zeng, Sasselov & Jacobsen 2016): no planet is so dense."""
    return bool(r and m) and m > 2 * (r / .77) ** 3.7


def slug(name):
    return re.sub(r"[^a-z0-9]+", "-", name.lower().replace("'", "")).strip("-")


def num(r, key):
    return float(r[key]) if r[key] else None


def star_temperature(r):
    m = num(r, "mstar")
    if not m or not DWARFS[0][0] <= m <= DWARFS[-1][0] or r["method"].startswith("Pulsar") or r["host"].startswith("PSR") or re.match(r"[DLTY]", r["spectrum"]):
        return None
    for (m0, t0), (m1, t1) in zip(DWARFS, DWARFS[1:]):
        if m <= m1:
            return round(t0 + (t1 - t0) * (m - m0) / (m1 - m0))


def request(r):
    """What the model is asked, or None where too little is known; and whether the star's temperature was guessed."""
    quick, guessed = {"evolve": False, "biomes": False, "future": False}, False
    if r["name"] in KNOWN:
        return {"planet": KNOWN[r["name"]], **quick}, False
    if r["name"] == "TOI-715 b":
        own = json.loads((HERE / "planets" / "toi-715b.json").read_text(encoding="utf-8"))
        return {**own.get("exoplanet", own), **quick}, False
    q = {"name": r["name"], **quick}
    teff = num(r, "teff")
    if not teff:
        teff, guessed = star_temperature(r), True
    orbit = num(r, "au") or num(r, "period")
    radius, mass = num(r, "radius"), num(r, "mass")
    known = {k: bool(v) and k not in r["est"] and k not in r["lim"] for k, v in (("r", radius), ("m", mass))}
    if known["r"] and known["m"] and mass < 5000 and too_heavy(radius, mass):
        known["m"], mass = False, mass_of(radius)
    if not teff or not orbit or not (radius or mass):
        return None, False
    q["starTemperatureK"] = teff
    for key, name in (("rstar", "starRadiusSun"), ("mstar", "starMassSun"), ("au", "semiMajorAU"), ("period", "periodDays")):
        if num(r, key) and not (guessed and key == "rstar"):
            q[name] = num(r, key)
    if num(r, "ecc"):
        q["eccentricity"] = min(num(r, "ecc"), .95)
    if "m" in r["lim"] and known["r"]:             # a limit is not a value: the relation says more
        mass = mass_of(radius)
    if known["r"] or not known["m"] and radius:
        q["radiusEarth"] = radius
    elif mass >= GASEOUS_MASS:
        q["radiusEarth"] = radius or radius_of(mass)
    if known["m"]:
        q["minimumMassEarth" if r["kind"] == "msini" else "massEarth"] = mass
    elif mass and (radius or 0) >= GASEOUS_RADIUS or not radius:
        q["massEarth"] = mass
    return q, guessed


def starlight(r):
    """The light and the zero-albedo temperature of a planet the model does not take, by the archive's own formulas."""
    teff, rstar, au = num(r, "teff"), num(r, "rstar"), num(r, "au")
    if not (teff and rstar and au):
        return {}
    flux = rstar ** 2 * (teff / 5772) ** 4 / au ** 2
    return {"flux": flux, "teq": 278.6 * flux ** .25}


def model(tool, r):
    q, guessed = request(r)
    if not q:
        return {}
    run = subprocess.run([tool, json.dumps(q)], capture_output=True, text=True)
    if run.returncode:                             # outside the model's range (brown dwarfs, orbits past 1000 AU)
        return {**starlight(r), "error": run.stderr.strip()}
    d = json.loads(run.stdout)
    v, x = d["verdict"], {k: i.get("value") for k, i in d["derived"].items()}
    gas = v["surface"] == "envelope"
    return {"surface": v["surface"], "climate": v["climate"], "stage": v["stage"], "zone": d["zone"]["in"], "guessed": guessed,
            "teff": x.get("starTemperatureK"), "lum": x.get("starLuminositySun"), "au": x.get("semiMajorAU"), "period": x.get("periodDays"),
            "radius": x.get("radiusEarth"), "mass": x.get("massEarth"), "flux": x.get("fluxEarth"), "g": x.get("gravityG"), "teq": x.get("equilibriumK"),
            "ground": None if gas else x.get("surfaceK"), "warm": None if gas else x.get("warmestK"), "night": None if gas else x.get("nightK"),
            "pa": None if gas else x.get("pressurePa"), "ocean": x.get("oceanPermille"), "deck": x.get("cloudDeckPa"),
            "locked": int(bool(x.get("locked"))), "melt": int(bool(x.get("magmaOcean")))}


def short(v, digits=3):
    if v is None or v == "":
        return None
    v = float(f"{float(v):.{digits}g}")
    return int(v) if v == int(v) else v


def build(a, rows):
    tool = str(a.bin / "genesis_exoplanet")
    with cf.ThreadPoolExecutor(os.cpu_count() or 2) as pool:
        found = list(pool.map(lambda r: model(tool, r), rows))
    errors = [(r["name"], m["error"]) for r, m in zip(rows, found) if "error" in m]
    for name, why in errors[:20]:
        print("no model for", name, "-", why)
    lists, table = {k: sorted({r[k] for r in rows}) for k in ("method", "facility")}, {}
    words = {"surface": ["envelope", "rocky", "water-world"], "climate": ["temperate", "frozen", "dry", "airless", "runaway", "envelope"],
             "stage": ["none", "subsurface", "microbial", "plants", "animals"], "zone": ["outside", "optimistic", "conservative"]}
    links = sorted({r["link"].rsplit("/", 1)[0] for r in rows if r["link"]})

    def put(key, value):
        table.setdefault(key, []).append(value)
    for r, m in zip(rows, found):
        est = set(r["est"]) | ({"s"} if m.get("guessed") else set())
        for key, ours, mark in (("period", "period", "p"), ("au", "au", "a"), ("radius", "radius", "r"), ("mass", "mass", "m")):
            # A number the archive estimated or lacks is shown as the model has it, so that the card agrees with itself.
            if mark not in r["lim"] and (mark in r["est"] or not r[key]) and m.get(ours) is not None:
                r[key] = m[ours]
                est.add(mark)
        for key in ("name", "host", "spectrum", "kind", "lim"):
            put(key, r[key])
        put("est", "".join(sorted(est)))
        for key in ("stars", "planets", "year"):
            put(key, int(r[key]))
        for key in lists:
            put(key, lists[key].index(r[key]))
        for key in ("period", "au", "ecc", "radius", "mass", "teq", "mstar", "pc"):
            put(key, short(r[key], 4))
        put("teff", short(r["teff"] or m.get("teff"), 4))
        put("rstar", short(r["rstar"], 3))
        put("ra", short(r["ra"], 6))
        put("dec", short(r["dec"], 6))
        put("ref", r["ref"])
        put("link", [links.index(r["link"].rsplit("/", 1)[0]), r["link"].rsplit("/", 1)[1]] if r["link"] else 0)
        for key, names in words.items():
            put(key, names.index(m[key]) if m.get(key) in names else -1)
        for key in ("lum", "flux", "g", "ground", "warm", "night", "pa", "ocean", "deck"):
            put(key, short(m.get(key)))
        put("model", short(m.get("teq")))
        put("locked", m.get("locked", 0))
        put("melt", m.get("melt", 0))
    slugs = [slug(n) for n in table["name"]]
    if len(set(slugs)) != len(slugs):
        raise SystemExit("two planets share an address: " + str([s for s in set(slugs) if slugs.count(s) > 1]))
    meta = json.loads((OUT / "archive.json").read_text(encoding="utf-8"))
    doc = {**meta, "count": len(rows), "lists": {**lists, **words}, "links": links,
           "atlas": {slug(k): v for k, v in ATLAS.items()}, "columns": table}
    body = ",\n".join(f"{json.dumps(k)}:" + (json.dumps(v, ensure_ascii=False, separators=(",", ":")) if k != "columns" else
                      "{\n" + ",\n".join(f"{json.dumps(c)}:{json.dumps(x, ensure_ascii=False, separators=(',', ':'))}" for c, x in v.items()) + "\n}")
                      for k, v in doc.items())
    (OUT / "planets.json").write_text("{\n" + body + "\n}\n", encoding="utf-8")
    print(f"{len(rows)} planets, {sum(bool(m) and 'error' not in m for m in found)} modelled, {len(errors)} refused, "
          f"{(OUT / 'planets.json').stat().st_size / 1e6:.2f} MB")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--fetch", action="store_true", help="download the table from the archive")
    ap.add_argument("--planets", type=Path, help="planets.csv of github.com/datasets/exoplanets")
    ap.add_argument("--flags", type=Path, help="pscomppars.json of github.com/OpenLyceum/ExoplanetsDatabase")
    ap.add_argument("--refs", type=Path, help="exoplanets.json of github.com/gwijthoff/exoplanets")
    ap.add_argument("--date", help="the day the copy was taken from the archive, YYYY-MM-DD")
    ap.add_argument("--bin", type=Path, help="build folder with genesis_exoplanet")
    a = ap.parse_args()
    if a.fetch or a.planets:
        if a.planets and not (a.flags and a.refs and a.date):
            ap.error("--planets needs --flags, --refs and --date")
        rows = sorted(fetch() if a.fetch else copies(a.planets, a.flags, a.refs), key=lambda r: r["name"].lower())
        if len(rows) < 6400:
            raise SystemExit(f"only {len(rows)} planets: the answer of the archive is not whole")
        with open(OUT / "archive.csv", "w", newline="", encoding="utf-8") as f:
            w = csv.DictWriter(f, FIELDS, lineterminator="\n")
            w.writeheader()
            w.writerows(rows)
        meta = {"source": "NASA Exoplanet Archive, Planetary Systems Composite Parameters", "retrieved": a.date or datetime.date.today().isoformat()}
        (OUT / "archive.json").write_text(json.dumps(meta, indent=1) + "\n", encoding="utf-8")
        print(f"{len(rows)} planets in {OUT / 'archive.csv'}")
    if a.bin:
        with open(OUT / "archive.csv", newline="", encoding="utf-8") as f:
            build(a, list(csv.DictReader(f)))


if __name__ == "__main__":
    main()
