"""What the cards of all the galaxies say (examples/world/galaxies/facts/): made by galaxies.py together with galaxies.bin, row for row.

facts/N.json     512 rows of galaxies.bin each, from N*512 on: {"k": names of the columns, "r": rows}; an empty column at the end of a row is left out
facts/find.json  {"names": [...], "rows": [...]}: every name one may type, small letters and digits only, and the row it belongs to; told: rows people know by name

Columns: n the names, the best known first; ra, dec degrees; d Mpc and how, the way it was measured (see HOW in examples/site/galaxies.js);
t the type as astronomers write it; v heliocentric speed, km/s; b, w, k magnitudes in blue, yellow-green and infrared light (B, V, Ks), as seen;
a long axis on the sky, arcmin; r radius, kpc; i tilt, degrees, 90 edge-on; q axis ratio; s mass of the stars, log10 of Suns; h of the hydrogen;
y speed of its rotation, km/s; f stars born a year, masses of the Sun; near the neighbour that pulls it most; g galaxies in its group, l row of the brightest of
them; c constellation (IAU, three letters); m Messier number; kd what galaxies.bin draws, 0 disc, 1 ball, 2 ragged; pa place angle of the long axis, where it
is known.
Nothing is made up: what no catalogue has is missing. Counted from measured numbers: d with how 'v', r, s, f, i where only the axis ratio is known, g and l.
"""
import csv, json, math, re

PART = 512
KEYS = ["n", "ra", "dec", "d", "how", "t", "v", "b", "w", "k", "a", "r", "i", "q", "s", "h", "y", "f", "near", "g", "l", "c", "m", "kd", "pa"]
TYPES = {-5: "E", -4: "E", -3: "E-S0", -2: "S0", -1: "S0", 0: "S0-a", 1: "Sa", 2: "Sab", 3: "Sb", 4: "Sbc", 5: "Sc", 6: "Scd", 7: "Sd", 8: "Sdm", 9: "Sm", 10: "I"}
SMALL = {"Ir": "I", "Sph": "dSph", "BCD": "BCD", "Tr": "dTr", "Im": "I", "dE": "dE", "dEem": "dE", "dS0em": "dS0", "Sm": "Sm", "S0em": "S0"}
# Names of the near catalogue that people write otherwise.
ALSO = {"MESSIER031": "NGC 224", "MESSIER032": "NGC 221", "MESSIER033": "NGC 598", "MESSIER081": "NGC 3031", "MESSIER082": "NGC 3034", "MESSIER101": "NGC 5457", "CIRCINUS": "Circinus Galaxy", "HolmI": "Holmberg I", "HolmII": "Holmberg II", "HolmIX": "Holmberg IX", "SexA": "Sextans A", "SexB": "Sextans B",
        "SexDSph": "Sextans Dwarf", "Draco": "Draco Dwarf", "UMin": "Ursa Minor Dwarf", "Carina": "Carina Dwarf", "Fornax": "Fornax Dwarf", "Sculptor": "Sculptor Dwarf", "Pegasus": "Pegasus Dwarf", "Phoenix": "Phoenix Dwarf",
        "Tucana": "Tucana Dwarf", "Cetus": "Cetus Dwarf", "Antlia": "Antlia Dwarf", "LeoI": "Leo I", "LeoII": "Leo II", "LeoIV": "Leo IV", "LeoV": "Leo V", "LeoA": "Leo A", "LeoT": "Leo T", "LeoP": "Leo P", "BootesI": "Bootes I",
        "BootesII": "Bootes II", "BootesIII": "Bootes III", "WLM": "WLM Galaxy", "SagdSph": "Sagittarius Dwarf", "Sag dSph": "Sagittarius Dwarf", "SagDIG": "Sagittarius Dwarf Irregular", "ComaBer": "Coma Berenices Dwarf"}


def number(x):
    try:
        x = float(x)
    except (TypeError, ValueError):
        return None
    return None if x != x or x == -32768 else x


def written(name):
    """NGC0224 -> NGC 224, UGC07636 -> UGC 7636, ESO006-001 -> ESO 006-001."""
    name = ALSO.get(name, name)
    m = re.fullmatch(r"(NGC|IC|UGC|UGCA|DDO|PGC|KK|KDG|KKH|KKSG|VCC|AGC|MESSIER|M)\s*0*(\d+)\s*(.*)", name)
    if m:
        return f"{'M' if m[1] == 'MESSIER' else m[1]} {m[2]}{(' ' if len(m[3]) > 1 else '') + m[3] if m[3] else ''}"
    m = re.fullmatch(r"ESO\s*(\d+)-(?:G)?\s*(\d+)", name)
    return f"ESO {m[1]}-{int(m[2])}" if m else name.replace("[KK2000] ", "KK2000 ").replace("[KKH2011]", "KKH2011 ").replace("[CKT2009]", "CKT2009 ")


def opened(raw):
    """OpenNGC: galaxies of NGC and IC with their other names."""
    out = []
    for r in csv.DictReader(open(raw / "ngc.csv", encoding="utf-8"), delimiter=";"):
        if not r["Type"].startswith("G") or r["Type"] in ("GCl",) or not r["RA"]:
            continue
        h, m, s = map(float, r["RA"].split(":")); g, n, e = r["Dec"].split(":")
        r["ra"], r["dec"] = 15 * (h + m / 60 + s / 3600), (-1 if g[0] == "-" else 1) * (abs(float(g)) + float(n) / 60 + float(e) / 3600)
        names = ["M " + r["M"].lstrip("0")] if r["M"] else []
        names += [c.replace("the ", "The ") for c in r["Common names"].split(",") if c]
        names.append(written(r["Name"].split(" ")[0]) + (" " + r["Name"].split(" ")[1] if " " in r["Name"] else ""))
        names += [f"NGC {int(re.match(r'0*(\d+)', x)[1])}" for x in r["NGC"].split(",") if re.match(r"0*\d+", x)] + [f"IC {int(re.match(r'0*(\d+)', x)[1])}" for x in r["IC"].split(",") if re.match(r"0*\d+", x)]
        names += [written(re.sub(r"^(PGC|UGC) 0*", r"\1", x.strip())) for x in r["Identifiers"].split(",") if re.match(r"(PGC|UGC|ESO|MCG|2MASX|IRAS) ", x.strip())]
        r["names"] = list(dict.fromkeys(names)); out.append(r)
    return out


def tilt(q, thin):
    return None if q is None else round(math.degrees(math.acos(math.sqrt(min(max((q * q - thin * thin) / (1 - thin * thin), 0), 1)))))


def near(g):
    """A row of the Updated Nearby Galaxy Catalog."""
    n = {k: number(v) for k, v in g.items() if isinstance(v, (int, float))}; d, out = n["distance"], {"names": [written(g["name"])], "how": g["distance_method"].rstrip("'")}
    out.update(d=d, v=n["radial_velocity"], b=n["bmag"], k=n["ks_mag"], a=n["major_axis"], q=n["axial_ratio"], i=n["inclination"], h=None if g["log_h1_mass_limit"] else n["log_h1_mass"], y=n["h1_rot_velocity"],
               t=SMALL.get(g["dwarf_morph_type"]) or TYPES.get(g["morph_type"]), near=written(g["neighbor_galaxy_name"]) if g["neighbor_galaxy_name"] and (n["tidal_index_1"] or -9) > 0 else None)
    if n["log_ks_luminosity"]:
        out["s"] = n["log_ks_luminosity"] + math.log10(.6)                        # 0.6 of the Sun's mass for its light in Ks (McGaugh and Schombert 2014)
    if n["fuv_mag"] and not g["fuv_mag_limit"]:                                   # Lee and others 2011, dust as in Karachentsev and Kaisina 2013
        out["f"] = 10 ** (2.78 - .4 * (n["fuv_mag"] - 1.93 * ((n["bmag_gal_extinction"] or 0) + (n["bmag_int_extinction"] or 0))) + 2 * math.log10(d))
    return out


def add(row, r):
    """What OpenNGC knows more."""
    row["names"] = list(dict.fromkeys(r["names"] + row.get("names", [])))
    for key, col, low in (("b", "B-Mag", 0), ("w", "V-Mag", 0), ("k", "K-Mag", 0), ("a", "MajAx", 0), ("v", "RadVel", -1e9)):
        x = number(r[col])
        if row.get(key) is None and x is not None and x > low:
            row[key] = x
    if r["Hubble"] and "?" not in r["Hubble"]:
        row["t"] = r["Hubble"]
    if row.get("q") is None and number(r["MajAx"]) and number(r["MinAx"]):
        row["q"] = min(number(r["MinAx"]) / number(r["MajAx"]), 1)
    row["c"] = r["Const"].replace("Se1", "Ser").replace("Se2", "Ser"); row["m"] = int(r["M"]) if r["M"] else None


DIGITS = dict(ra=5, dec=5, d=4, b=2, w=2, k=2, a=2, r=2, q=2, s=2, h=2, f=4)


def cells(row):
    out = []
    for key in KEYS:
        x = row["names"][:6] if key == "n" else row.get(key)
        if isinstance(x, float):
            x = float(f"{x:.3g}") if key in "drf" else round(x, DIGITS.get(key, 0))
            x = int(x) if x == int(x) else x
        out.append(0 if x is None or x == [] else x)
    while out and out[-1] == 0:
        out.pop()
    return out


def plain(name):
    return re.sub(r"[\W_]+", "", name).lower()


def write(folder, rows):
    folder.mkdir(exist_ok=True)
    for f in folder.glob("*.json"):
        f.unlink()
    for i in range(0, len(rows), PART):
        (folder / f"{i // PART}.json").write_text(json.dumps({"k": KEYS, "r": [cells(r) for r in rows[i:i + PART]]}, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    find = {}
    for i, r in enumerate(rows):
        for n in r["names"]:
            if not re.match(r"(2MASX|IRAS|MCG)", n):
                find.setdefault(plain(n), i)
    names = sorted(find)
    (folder / "find.json").write_text(json.dumps({"names": names, "rows": [find[n] for n in names], "told": [i for i, r in enumerate(rows) if r.get("m") or r["names"] and not re.search(r"\d", r["names"][0]) and (r.get("b") or 99) < 13.5]}, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
