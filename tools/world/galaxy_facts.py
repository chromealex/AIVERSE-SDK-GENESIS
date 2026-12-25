"""What the cards of all the galaxies say (examples/world/galaxies/facts/): made by galaxies.py together with galaxies.bin, row for row.

facts/N.json     512 rows of galaxies.bin each, from N*512 on: {"k": names of the columns, "r": rows}; an empty column at the end of a row is left out
facts/find.json  {"names": [...], "rows": [...]}: every name one may type, small letters and digits only, and the row it belongs to; told: rows people know by name

Columns: n the names, the best known first; ra, dec degrees; d Mpc and how, the way it was measured (see HOW in examples/site/galaxies.js);
t the type as astronomers write it; v heliocentric speed, km/s; b, w, k magnitudes in blue, yellow-green and infrared light (B, V, Ks), as seen;
a long axis on the sky, arcmin; r radius, kpc; i tilt, degrees, 90 edge-on; q axis ratio; s mass of the stars, log10 of Suns; h of the hydrogen;
y speed of its rotation, km/s; f stars born a year, masses of the Sun; near the neighbour that pulls it most; g galaxies in its group, l row of the brightest of
them; c constellation (IAU, three letters); m Messier number; kd what galaxies.bin draws, 0 disc, 1 ball, 2 ragged; pa place angle of the long axis, where it
is known; bh the black hole in the middle, log10 of Suns, minus for "not above"; gc globular clusters; sn supernovae, "1994D Ia 1994-03-07" with ";" between
them; by who found it, a number of facts/people.json; on the year of that.
Nothing is made up: what no catalogue has is missing. Counted from measured numbers: d with how 'v', r, s, f, i where only the axis ratio is known, g and l.
"""
import csv, json, math, re

PART = 512
KEYS = ["n", "ra", "dec", "d", "how", "t", "v", "b", "w", "k", "a", "r", "i", "q", "s", "h", "y", "f", "near", "g", "l", "c", "m", "kd", "pa", "bh", "gc", "sn", "by", "on"]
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
    if row.get("w") and row.get("b") and not -.3 < row["b"] - row["w"] < 2:          # some V of OpenNGC belong to another band
        row["w"] = None
    if r["Hubble"] and "?" not in r["Hubble"]:
        row["t"] = r["Hubble"]
    if row.get("q") is None and number(r["MajAx"]) and number(r["MinAx"]):
        row["q"] = min(number(r["MinAx"]) / number(r["MajAx"]), 1)
    row["c"] = r["Const"].replace("Se1", "Ser").replace("Se2", "Ser"); row["m"] = int(r["M"]) if r["M"] else None


def degrees(h, d):
    """17 39 31, -85 18 37 -> degrees."""
    a, b, c = (float(x) for x in (h.split() + ["0", "0"])[:3]); e, f, g = (d.split() + ["0", "0"])[:3]
    return 15 * (a + b / 60 + c / 3600), (-1 if e[0] == "-" else 1) * (abs(float(e)) + float(f) / 60 + float(g) / 3600)


def more(raw, rows):
    """What other catalogues know of the rows: names, gas, stars being born, black holes, supernovae, who found them. Raw tables: HEASARC and Wikidata."""
    import numpy as np
    from scipy.spatial import cKDTree
    def way(ra, dec):
        a, d = np.radians(np.asarray(ra, float)), np.radians(np.asarray(dec, float))
        return np.stack([np.cos(d) * np.cos(a), np.cos(d) * np.sin(a), np.sin(d)], -1)
    def table(name):
        lines = [x.split("|") for x in (raw / name).read_text(encoding="utf-8").strip().split("\n")]
        return [x + [""] * (len(lines[0]) - len(x)) for x in lines]
    tree = cKDTree(way([r["ra"] for r in rows], [r["dec"] for r in rows])); find = {plain(n): i for i, r in reversed(list(enumerate(rows))) for n in r["names"]}
    def fit(ra, dec, reach):
        d, i = tree.query(way(ra, dec), distance_upper_bound=reach / 3438)
        return [int(b) if a < 9 else -1 for a, b in zip(d, i)]
    # The names in 2MRS and RC3.
    t = table("heasarc/2mrs_names.txt")
    at = fit([15 * (int(q[0][:2]) + int(q[0][2:4]) / 60 + int(q[0][4:8]) / 360000) for q in t], [(-1 if q[0][8] == "-" else 1) * (int(q[0][9:11]) + int(q[0][11:13]) / 60 + int(q[0][13:16]) / 36000) for q in t], .3)
    for q, i in zip(t, at):
        n = re.sub(r"^MESSIER 0*", "M ", re.sub(r"^MRK 0*", "Mrk ", re.sub(r"^ARP 0*", "Arp ", re.sub(r"^ESO (\d+)-\s*[A-Z?]*\s*", r"ESO \1-", re.sub(r"\s+", " ", q[1])))))
        n = written(re.sub(r"^(NGC|IC|UGC|UGCA) 0*(\d+) ?([A-Z]?).*$", r"\1 \2\3", n)); n = re.sub(r"^ESO (\d+)-0*(\d+)$", lambda m: f"ESO {m[1]}-{int(m[2])}", n)
        if i >= 0 and re.match(r"(NGC|IC|UGC|UGCA|ESO|CGCG|Mrk|Arp) ", n) and n not in rows[i]["names"] and find.get(plain(n), i) == i: rows[i]["names"].append(n); find[plain(n)] = i
    t = table("heasarc/rc3.txt"); got = dict(h=0, f=0, y=0); taken = {}
    for q, i in zip(t, fit([q[4] for q in t], [q[5] for q in t], 1)):
        if i < 0: continue
        r = rows[i]
        ours = [x for x in (written(q[0]) if q[0] else "", re.sub(r"^(ESO \d+)- ?(\d+)$", r"\1-\2", q[1]), q[2] if not q[2].startswith("IRAS") else "", "PGC " + q[3] if q[3] else "") if x and not re.match(r"A \d", x)]
        if any(re.match(r"(NGC|IC) ", x) and plain(x) not in map(plain, r["names"]) for x in ours) and any(re.match(r"(NGC|IC) ", x) for x in r["names"]) or i in taken: continue      # a neighbour on the sky
        taken[i] = 1; r["names"] += [x for x in ours if plain(x) not in map(plain, r["names"]) and find.get(plain(x), i) == i]
        # Far infrared light, 42 to 122 microns, W/m2 = 10^(-.4 (m + 20)); all the infrared 1.75 of it; stars born 3e-44 of its erg/s (Kennicutt 1998, for Kroupa's masses).
        # Of the two ways the greater: dust hides ultraviolet light, and warm dust is missing where there is little of it.
        born = 3e-44 * 1.75 * 10 ** (-.4 * (float(q[6]) + 20)) * 1e7 * 4 * math.pi * (r["d"] * 3.0857e22) ** 2 if number(q[6]) else 0
        if born > (r.get("f") or 0) and r.get("kd") != 1: r["f"] = born; got["f"] += 1
        # Radio light of hydrogen at 21 cm: Jy km/s = 10^(.4 (17.40 - m)), mass 2.356e5 d2 of it.
        if r.get("h") is None and number(q[7]): r["h"] = math.log10(2.356e5 * r["d"] ** 2) + .4 * (17.40 - float(q[7])); got["h"] += 1
        w = number(q[8]) or number(q[9]); lean = r.get("i")
        if r.get("y") is None and w and lean and lean > 30: r["y"] = w / 2 / math.sin(math.radians(lean)); got["y"] += 1
    # Harris, Harris and Alessi 2013: globular clusters and black holes; a mass written as 0 with the number beside it is a limit.
    t = table("heasarc/gcscat.txt")[1:]; t = [q for q in t if q[2]]
    for q, i in zip(t, fit([15 * float(q[2]) for q in t], [q[3] for q in t], 1.5)):
        if i < 0: continue
        r = rows[i]; own = any(plain(q[0]) == plain(n) for n in r["names"])
        if not own and re.match(r"(NGC|IC) ", q[0]) and any(re.match(r"(NGC|IC) ", n) for n in r["names"]): continue
        if number(q[4]) and float(q[4]) >= 1: r["gc"] = round(float(q[4]))
        if q[6]: r["bh"] = float(q[6]) if float(q[6]) else -float(q[7])
    for h in json.loads((raw / "holes.json").read_text(encoding="utf-8"))["holes"]:              # the ones the scene shows have newer masses
        if h["pc"] > 2e5:
            i = fit([h["ra"]], [h["dec"]], 1)[0]
            if i >= 0: rows[i]["bh"] = math.log10(h["massSun"])
    # The Asiago catalogue of supernovae, to 2015: by the name of the galaxy, else by the place.
    t = table("heasarc/asiago.txt")[1:]; lost = 0
    for q, i in zip(t, fit(*zip(*(degrees(q[2], q[3]) for q in t)), 1.2)):
        n = re.sub(r"^E0*(\d+)-G0*(\d+)$", r"ESO \1-\2", re.sub(r"^MESSIER", "M", q[1])); by = find.get(plain(re.sub(r"^(NGC|IC|UGC)\s*0*", r"\1", n)))
        i = by if by is not None else i
        if i < 0: lost += 1; continue
        rows[i].setdefault("sn", []).append((q[6] or q[0][:4], " ".join(x for x in (q[0], re.sub(r"\s", "", q[5]), q[6]) if x)))
    for r in rows:
        if r.get("sn"): r["sn"] = ";".join(x[1] for x in sorted(r["sn"]))
    # Wikidata: who found a galaxy of NGC, and when.
    w = json.loads((raw / "wd/ngc.json").read_text(encoding="utf-8")); own = {}
    for q in w["rows"].split(";"):
        n, who, day = (q.split("|") + ["", ""])[:3]; i = find.get("ngc" + n.lower())
        p = w["people"].get(who)
        if i is None or not p or p.get("en") in ("Ireland", "France", "United States of America", "United States"): continue
        if rows[i].get("on") and day[:4] and int(day[:4]) >= rows[i]["on"]: continue
        rows[i]["by"] = own.setdefault(who, len(own) + 1); rows[i]["on"] = int(day[:4]) if day[:4].isdigit() else None
    print(got, "of RC3;", len(t) - lost, "supernovae,", sum(1 for r in rows if r.get("bh")), "black holes,", sum(1 for r in rows if r.get("by")), "found by", len(own), "people;", sum(1 for r in rows if not r["names"]), "without a name")
    return [w["people"][k] for k in own]


DIGITS = dict(ra=5, dec=5, d=4, b=2, w=2, k=2, a=2, r=2, q=2, s=2, h=2, f=4, bh=2)


def cells(row):
    out = []
    for key in KEYS:
        x = row["names"][:7] if key == "n" else row.get(key)
        if isinstance(x, float):
            x = float(f"{x:.3g}") if key in "drf" else round(x, DIGITS.get(key, 0))
            x = int(x) if x == int(x) else x
        out.append(0 if x is None or x == [] else x)
    while out and out[-1] == 0:
        out.pop()
    return out


def plain(name):
    return re.sub(r"[\W_]+", "", name).lower()


def write(folder, rows, people):
    folder.mkdir(exist_ok=True)
    for f in folder.glob("*.json"):
        f.unlink()
    for i in range(0, len(rows), PART):
        (folder / f"{i // PART}.json").write_text(json.dumps({"k": KEYS, "r": [cells(r) for r in rows[i:i + PART]]}, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    (folder / "people.json").write_text(json.dumps(people, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    find = {}
    for i, r in enumerate(rows):
        for n in r["names"]:
            if not re.match(r"(2MASX|IRAS|MCG)", n):
                find.setdefault(plain(n), i)
    names = sorted(find)
    (folder / "find.json").write_text(json.dumps({"names": names, "rows": [find[n] for n in names], "told": [i for i, r in enumerate(rows) if r.get("m") or r["names"] and not re.search(r"\d", r["names"][0]) and ((r.get("b") or 99) < 13.5 or r["names"][0] in ("Cartwheel Galaxy", "Hoag's Object"))]}, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
