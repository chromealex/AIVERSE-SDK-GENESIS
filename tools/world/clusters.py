#!/usr/bin/env python3
"""Star clusters of the world viewer (examples/world/Clusters.h): ten open ones star by star, all known globular ones by their measured numbers.

    python3 tools/world/clusters.py DATA        write examples/world/clusters.json and examples/world/clusters/
    python3 tools/world/clusters.py --check     only look whether the files belong together

DATA holds what was asked from the archives (none of it is kept in the repository):
  <open>.csv         Gaia DR3 (gea.esac.esa.int): source_id,ra,dec,parallax,parallax_error,pmra,pmdec,G,bp_rp around each open cluster of OPEN
  glob_<name>.csv    Gaia DR3, stars that move with omega Cen, 47 Tuc and M 13: ra,dec,G,bp_rp of the brightest;
  glob_cmd_<name>.csv  distance from the centre in degrees, G, bp_rp in a ring around 47 Tuc, M 13 and NGC 6397: what stars such a cluster is made of
  baumgardt.txt      Baumgardt, "Fundamental parameters of Galactic globular clusters", version 4: tables of parameters and of orbits
  harris.txt         Harris 1996 (2010 edition), mwgc.dat
  hyg.csv            hygdata_v41.csv, for the stars Sky.h draws itself

clusters/clusters.bin, little endian: "CLS1", uint32 clusters, stars, steps of a mixture, mixtures, names; then
  clusters   16 bytes of the name, float x, y, z (pc from the Sun, ICRF), extent (pc: 32767 in a star), a[3] (pc) and light[3] (suns) of three
             Plummer spheres, faintest (absolute magnitude down to which the measured stars go), heat (K, of all the light together), uint32 first
             and number of its stars, uint32 mixture (3: every star is in the file)
  stars      int16 x, y, z from the centre, uint8 light (absolute magnitude n/8-12), uint8 colour (2000 K * 20^(n/255)), the brightest first
  mixtures   for each quarter of a magnitude from -4 to 12: float number of stars brighter than its end in 10^6 suns of light, uint8 colours[8]
  names      float x, y, z from the centre, uint32 number of the cluster, 16 bytes of the name of a star that Sky.h draws
clusters/hipparcos.json: parsecs of the bright stars of open clusters that are in stars.bin (tools/world/sky.py puts them there).
What is measured and what is drawn: docs/star-clusters.md.
"""
import csv, json, math, struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "examples/world"
PC, LY = 3.0857e16, 3.26156
STEPS, KINDS = 64, 3

# id, names, centre, parsecs, half of the depth in parsecs, radius counted as its own, pc, reddening E(B-V), age in millions of years.
# Centres and distances: Gaia collaboration 2018 (A&A 616, A10) and Hunt, Reffert 2023; ages: the usual isochrone or lithium ones.
OPEN = [
    ("pleiades", "Pleiades", "M 45", 56.60, 24.11, 135.8, 2.6, 11.5, .045, 120),
    ("hyades", "Hyades", "", 67.0, 16.0, 47.5, 2.6, 10, .001, 650),
    ("praesepe", "Beehive Cluster", "M 44", 130.05, 19.62, 185.0, 2.8, 11.5, .027, 670),
    ("coma-star-cluster", "Coma Star Cluster", "Mel 111", 186.0, 26.0, 86.0, 2.4, 8, .0, 700),
    ("alpha-persei-cluster", "Alpha Persei Cluster", "Mel 20", 51.6, 48.95, 175.0, 3.5, 13, .09, 75),
    ("h-persei", "h Persei", "NGC 869", 34.74, 57.13, 2300, 4.0, 13, .55, 14),
    ("chi-persei", "Chi Persei", "NGC 884", 35.58, 57.15, 2300, 4.0, 13, .55, 14),
    ("m67", "M 67", "NGC 2682", 132.85, 11.81, 860, 2.6, 11, .04, 4000),
    ("jewel-box", "Jewel Box", "NGC 4755", 193.42, -60.36, 1980, 2.2, 8, .39, 10),
    ("m11", "Wild Duck Cluster", "M 11", 282.77, -6.27, 2100, 2.8, 10, .43, 300),
]
SOURCE = {"coma-star-cluster": "coma", "alpha-persei-cluster": "alphaper", "h-persei": "hper", "chi-persei": "chiper", "jewel-box": "jewelbox"}
# Bright stars with names of their own: the nebula around the Pleiades hangs on them, the page writes them beside the camera.
NAMED = {17702: "Alcyone", 17847: "Atlas", 17499: "Electra", 17573: "Maia", 17608: "Merope", 17531: "Taygeta", 17851: "Pleione", 17489: "Celaeno",
         17579: "Asterope", 20889: "Ain", 20205: "Prima Hyadum", 20455: "Secunda Hyadum", 20894: "Chamukuy"}
FAMOUS = {"NGC 5139": ("omega-centauri", "Omega Centauri"), "NGC 104": ("47-tucanae", "47 Tucanae"), "NGC 6205": ("m13", "Great Hercules Cluster")}
MEASURED = {"omega-centauri": ("omega", 15.2), "47-tucanae": ("tuc", 14.6), "m13": ("m13", 15.8)}


def temperature(c):         # from the colour bp-rp of Gaia, free of dust: Mucciarelli and Bellazzini 2020
    return min(max(5040 / max(.4929 + .5092 * c - .0353 * c * c, .13), 2500), 32000)


def colour(t):
    return min(max(round(math.log(t / 2000) / math.log(20) * 255), 0), 255)


def light(m):
    return min(max(round((m + 12) * 8), 0), 255)


def unit(ra, dec):
    a, d = math.radians(ra), math.radians(dec)
    return (math.cos(d) * math.cos(a), math.cos(d) * math.sin(a), math.sin(d))


def chance(seed):           # the same numbers on every machine
    s = seed or 1
    while True:
        s ^= s << 13 & 0xffffffff
        s ^= s >> 17
        s ^= s << 5 & 0xffffffff
        yield s / 4294967296


# ---- open clusters

def frame(ra, dec):
    a, d = math.radians(ra), math.radians(dec)
    return (-math.sin(a), math.cos(a), 0), (-math.sin(d) * math.cos(a), -math.sin(d) * math.sin(a), math.cos(d))


def moving(rows, np):
    """The one motion in space that all members share, km/s: least squares of what is seen across the sky, those that do not fit thrown out."""
    e, n = zip(*(frame(r["ra"], r["dec"]) for r in rows))
    A, d = np.concatenate([e, n]), np.array([r["pc"] for r in rows])
    b = np.concatenate([[r["pmra"] for r in rows], [r["pmdec"] for r in rows]]) * np.tile(d, 2) * 4.74047e-3
    k = len(rows)
    # The way along the sight of a small far cluster is not to be told from its motion across: little is asked of it.
    solve = lambda w: np.linalg.solve((A[w].T @ A[w]) + np.eye(3) * 1e-3 * w.sum(), A[w].T @ b[w])
    mid = np.concatenate([np.full(k, np.median(b[:k])), np.full(k, np.median(b[k:]))])
    wide = max(6, .02 * d.mean() * 4.74 * .2)
    w = np.tile(np.hypot((b - mid)[:k], (b - mid)[k:]) < wide * (4 if d.mean() < 100 else 1), 2)
    for limit in (8, 5, 4, 3, 3, 3):
        v = solve(w)
        off = b - A @ v
        w = np.tile(np.hypot(off[:k], off[k:]) < limit, 2)
    return v


def open_cluster(q, data, hyg, np):
    id_, name, also, ra, dec, pc, depth, reach, red, age = q
    rows = []
    for r in csv.reader(open(data / f"{SOURCE.get(id_, id_)}.csv")):
        try:
            v = list(map(float, r[1:]))
        except ValueError:
            continue
        rows.append(dict(ra=v[0], dec=v[1], plx=v[2], err=v[3], pmra=v[4], pmdec=v[5], g=v[6], c=v[7]))
    near = pc < 500
    for r in rows:
        r["pc"] = 1000 / r["plx"] if near else pc
    v = moving(rows, np)
    c = unit(ra, dec)
    keep = []
    dice = chance(hash_of(id_))
    for r in rows:
        e, n = frame(r["ra"], r["dec"])
        off = math.hypot(*(r[k] - sum(a * b for a, b in zip(w, v)) / (r["pc"] * 4.74047e-3) for k, w in (("pmra", e), ("pmdec", n)))) * r["pc"] * 4.74047e-3
        if off > (2.2 if near else 3 + pc * .0004):
            continue
        u = unit(r["ra"], r["dec"])
        side = pc * math.sqrt(max(1 - sum(a * b for a, b in zip(u, c)) ** 2, 0))
        if near:            # the measured distance, drawn to the cluster as much as the error is worth against its depth
            s = r["err"] / r["plx"] * r["pc"]
            if abs(r["pc"] - pc) > reach + 3 * s:
                continue
            r["d"] = pc + (r["pc"] - pc) * depth ** 2 / (depth ** 2 + s * s)
        else:               # the parallax does not tell the depth: it is spread as it is across the sky
            if abs(r["plx"] - 1000 / pc) > 3 * r["err"] + .08:
                continue
            x = 2 * next(dice) - 1
            r["d"] = pc + math.hypot(side, depth) * x / math.sqrt(max(1 - x * x, .08)) * .8
        r["at"] = [r["d"] * a - pc * b for a, b in zip(u, c)]
        if math.hypot(*r["at"]) > reach * 1.15:
            continue
        r["m"] = r["g"] - 5 * math.log10(r["d"] / 10) - 2.6 * red
        r["t"] = temperature(r["c"] - 1.34 * red)
        keep.append(r)
    # Bright ones stand in stars.bin already: there they only get this distance.
    places, named = {}, []
    for h in hyg:
        d = pc if not near or h["pc"] > 1e4 else h["pc"]
        u = unit(h["ra"], h["dec"])
        side = pc * math.sqrt(max(1 - sum(a * b for a, b in zip(u, c)) ** 2, 0))
        if side > reach or sum(a * b for a, b in zip(u, c)) < 0 or near and abs(d - pc) > .3 * pc + reach:
            continue
        twin = min(keep, key=lambda r: (r["ra"] - h["ra"]) ** 2 * math.cos(math.radians(dec)) ** 2 + (r["dec"] - h["dec"]) ** 2)
        apart = math.hypot((twin["ra"] - h["ra"]) * math.cos(math.radians(dec)), twin["dec"] - h["dec"]) * 3600
        e, n = frame(h["ra"], h["dec"])
        off = math.hypot(*(h[k] - sum(a * b for a, b in zip(w, v)) / (pc * 4.74047e-3) for k, w in (("pmra", e), ("pmdec", n)))) * pc * 4.74047e-3
        if apart < 8 and abs(twin["g"] - h["mag"]) < 1.2:
            keep.remove(twin)
            d = twin["d"]
        elif off < (4 if near else 25) and h["mag"] < (7.8 if near else 7):
            x = next(dice) * 2 - 1
            d = pc + min(math.hypot(side, 1) * abs(x), depth) * (1 if x > 0 else -1) * .7
        else:
            continue
        places[h["hip"]] = round(d, 2)
        if h["hip"] in NAMED:
            named.append(dict(name=NAMED[h["hip"]], hip=h["hip"], ra=round(h["ra"], 5), dec=round(h["dec"], 5), pc=round(d, 2), mag=h["mag"],
                              kelvin=round(4600 * (1 / (.92 * h["ci"] + 1.7) + 1 / (.92 * h["ci"] + .62)), -1),
                              at=[round((d * a - pc * b), 4) for a, b in zip(u, c)]))
    keep.sort(key=lambda r: r["m"])
    far = sorted(math.hypot(*r["at"]) for r in keep)
    half = far[len(far) // 2]
    suns = sum(10 ** (-.4 * (r["m"] - 4.83)) for r in keep) + sum(10 ** (-.4 * (h["mag"] - 5 * math.log10(places[h["hip"]] / 10) - 2.9 * red - 4.83)) for h in hyg if h["hip"] in places)
    named.sort(key=lambda s: s["mag"])
    print(f"{id_:22} {len(keep):5} stars and {len(places)} bright, half within {half:.1f} pc, {suns:.0f} suns, V {[round(float(x), 1) for x in v]}")
    heat = sum(r["t"] * 10 ** (-.4 * r["m"]) for r in keep) / sum(10 ** (-.4 * r["m"]) for r in keep)
    a = half / 1.305
    body = dict(id=id_, name=name, also=also, kind="open", ra=ra, dec=dec, pc=pc, half=round(half, 1), reach=reach, age=age, seen=len(keep) + len(places), stars=named,
                drawn=["below"] if near else ["below", "depth"])
    return body, dict(at=[pc * x for x in c], reach=reach * 1.15, a=[a * .6, a, a * 1.8], light=[0, suns, 0], stars=keep, faintest=99, heat=heat, mixture=3), places


def hash_of(s):
    h = 2166136261
    for c in s.encode():
        h = (h ^ c) * 16777619 & 0xffffffff
    return h


# ---- globular clusters

def number(s):
    s = s.split("±")[0].strip()
    if "·" in s:            # 8.53 · 105
        a, b = s.split("·")
        return float(a) * 10 ** int(b.strip()[2:])
    return float(s)


def mass(s):
    """8.53 ± 0.05 · 105: the power belongs to both."""
    power = int(s.split("·")[1].strip()[2:])
    return float(s.split("±")[0].split("·")[0]) * 10 ** power


def solve3(A, b):
    A = [r[:] + [x] for r, x in zip(A, b)]
    for i in range(3):
        p = max(range(i, 3), key=lambda k: abs(A[k][i]))
        A[i], A[p] = A[p], A[i]
        for k in range(3):
            if k != i:
                f = A[k][i] / A[i][i]
                A[k] = [x - f * y for x, y in zip(A[k], A[i])]
    return [A[i][3] / A[i][i] for i in range(3)]


def spheres(core, half, dense):
    """Three Plummer spheres whose sum has the measured core, half-light radius (seen on the sky) and density in the middle; shares of the whole."""
    deep = half * 1.33      # the same in space
    best = None
    for inner, middle, outer in ((core * x, y, half * z) for x in (1.9, 1.55, 1.25, 1) for y in (math.sqrt(core * half), half * .5, half * .7, half, half * 1.2) for z in (1.4, 1.7, 2.2, 3)):
        if inner < middle:
            a = [inner, middle, outer]
            w = solve3([[1, 1, 1], [deep ** 3 / (deep ** 2 + x * x) ** 1.5 for x in a], [3 / (4 * math.pi * x ** 3) for x in a]], [1, .5, dense])
            w = [max(x, 0) for x in w]
            s = sum(w)
            w = [x / s for x in w]
            miss = abs(sum(x * deep ** 3 / (deep ** 2 + y * y) ** 1.5 for x, y in zip(w, a)) - .5) * 4 + abs(math.log(sum(x * 3 / (4 * math.pi * y ** 3) for x, y in zip(w, a)) / dense)) * .3
            if best is None or miss < best[0]:
                best = (miss, a, w)
    return best


def mixtures(data):
    """Stars of a cluster of 10^6 suns, for three shares of metals, from what Gaia sees in one where the crowd is thin."""
    out = []
    for name, pc, red in (("tuc", 4520, .04), ("m13", 7420, .02), ("6397", 2480, .18)):
        stars = []
        for l in open(data / f"glob_cmd_{name}.csv"):
            _, g, c = map(float, l.split(","))
            stars.append((g - 5 * math.log10(pc / 10) - 2.6 * red, c - 1.34 * red))
        whole = {"tuc": 4.25, "m13": 4.25, "6397": 5.5}[name]      # down to here Gaia sees them all
        bins = [[c for m, c in stars if -4 + i / 4 <= m < -3.75 + i / 4 and m < whole] for i in range(STEPS)]
        count = [len(b) for b in bins]
        last = int((whole + 4) * 4) - 1
        # Below: the main sequence goes on, a little more stars in every step, as the counts of Hubble in near clusters have it.
        colours = []
        for i in range(STEPS):
            m = -4 + (i + .5) / 4
            if i > last:
                count[i] = count[last] * 1.055 ** min(i - last, 22)
                base = sorted(bins[last])[len(bins[last]) // 2]
                c = base + (m - whole) * .235 + max(m - 7, 0) * .06
                colours.append([colour(temperature(c + (k - 3.5) * .012)) for k in range(8)])
                continue
            b = sorted(bins[i]) or sorted(next((x for x in bins[i:] if x), [1.8]))
            colours.append([colour(temperature(b[min(int((k + .5) / 8 * len(b)), len(b) - 1)])) for k in range(8)])
        suns = sum(n * 10 ** (-.4 * (-4 + (i + .5) / 4 - 4.83)) for i, n in enumerate(count))
        total, rows = 0, []
        for i, n in enumerate(count):
            total += n * 1e6 / suns
            rows.append((total, colours[i]))
        heat = sum(n * 10 ** (-.4 * (i + .5) / 4) * 2000 * 20 ** (sum(colours[i]) / 8 / 255) for i, n in enumerate(count)) / sum(n * 10 ** (-.4 * (i + .5) / 4) for i, n in enumerate(count))
        print(f"mixture {name:5} {total:.0f} stars in a million suns, {rows[34][0]:.0f} brighter than 4.75, {heat:.0f} K")
        out.append((rows, heat))
    return out


def harris(path):
    lines, iron, magnitude = open(path).read().split("\n"), {}, {}
    part = next(i for i, l in enumerate(lines) if "[Fe/H] wt" in l)
    for l in lines[part + 1:]:
        if "Key to columns" in l:
            break
        id_, rest = l[1:12].strip(), l[12:]
        if id_ and len(rest) > 6 and rest[:7].strip():
            try:
                iron[id_] = float(rest[:7])
            except ValueError:
                pass
        try:
            magnitude[id_] = float(l[46:54])
        except ValueError:
            pass
    return iron, magnitude


def globular(data, mix):
    iron, _ = harris(data / "harris.txt")
    text = open(data / "baumgardt.txt").read().split("#####")[0]
    rows = [l.split(";") for l in text.split("\n") if l.count(";") > 20][1:]
    out = []
    for r in rows:
        full = r[0]
        part = full.split(" ")
        base = " ".join(part[:2]) if part[0] in ("NGC", "IC", "Pal", "Ter", "AM", "Rup", "BH", "FSR", "RLGC", "Gran", "Djor", "Ton", "Arp", "Lynga", "Liller", "Whiting", "E", "HP", "UKS", "ESO", "Patchick", "Laevens", "Sagittarius") else full
        also = full[len(base):].strip()
        id_, name = FAMOUS.get(base, (None, None))
        if base == "NGC 5139":
            also = "NGC 5139"
        elif base == "NGC 104":
            also = "NGC 104"
        elif base == "NGC 6205":
            also = "M 13"
        elif also.startswith("M "):
            name, also = also, base
        name = name or {"Ter": "Terzan", "Rup": "Ruprecht", "Djor": "Djorgovski", "Ton": "Tonantzintla", "Gran": "Gran"}.get(part[0], part[0]) + base[len(part[0]):]
        id_ = id_ or name.lower().replace(" ", "-")
        ra, dec, pc = float(r[1]), float(r[2]), number(r[3]) * 1000
        weigh, ratio = mass(r[7]), number(r[9])
        core, half, deep, reach = float(r[10]), float(r[11]), float(r[12]), float(r[13])
        suns = weigh / min(ratio, 3.5)
        dense = 10 ** float(r[14]) / weigh
        # The middle holds more than its share of dark remnants, which weigh and do not shine.
        miss, a, w = spheres(core, half, dense * .7)
        fe = iron.get(base)
        kind = 0 if fe is not None and fe > -1.0 else 2 if fe is not None and fe < -1.75 else 1
        body = dict(id=id_, name=name, also=also, kind="globular", ra=ra, dec=dec, pc=round(pc), half=round(deep, 1), reach=round(min(reach, half * 12), 1), mass=float(f"{weigh:.3g}"),
                    metals=fe, seen=int(float(f"{mix[kind][0][-1][0] * suns / 1e6:.2g}")), dense=float(f"{10 ** float(r[14]):.2g}"), drawn=["stars", "depth"])
        rec = dict(at=[pc * x for x in unit(ra, dec)], reach=min(reach, half * 12), a=a, light=[suns * x for x in w], stars=[], faintest=-99, heat=mix[kind][1], mixture=kind, miss=miss)
        if id_ in MEASURED:
            measured(rec, body, data, ra, dec, pc, a, w)
        out.append((body, rec))
    worst = sorted(out, key=lambda q: -q[1]["miss"])[:5]
    print("worst fits:", [(b["id"], round(r["miss"], 2)) for b, r in worst])
    return out


def measured(rec, body, data, ra, dec, pc, a, w):
    """The brightest stars of the most famous ones stand where Gaia sees them on the sky; how deep in the cluster, the law of density says."""
    name, faint = MEASURED[body["id"]]
    red = {"omega": .12, "tuc": .04, "m13": .02}[name]
    e, n = frame(ra, dec)
    c = unit(ra, dec)
    dice = chance(hash_of(body["id"]))
    for l in open(data / f"glob_{name}.csv"):
        x, y, g, col = map(float, l.split(","))
        u = unit(x, y)
        k = pc / sum(p * q for p, q in zip(u, c))
        flat = [k * p - pc * q for p, q in zip(u, c)]
        R = math.hypot(*flat)
        if R > rec["reach"]:
            continue
        # Which of the spheres, then how deep: the density along the sight in one is (z^2 + K)^-2.5.
        part = [s / (math.pi * q * q) / (1 + (R / q) ** 2) ** 2 for s, q in zip(w, a)]
        pick, i = next(dice) * sum(part), 0
        while i < 2 and pick > part[i]:
            pick -= part[i]
            i += 1
        K, t = math.sqrt(R * R + a[i] ** 2), next(dice) * 2 - 1
        lo, hi = -1.0, 1.0      # s = z / sqrt(z^2 + K^2): the share before it is (3s - s^3) / 2
        for _ in range(24):
            s = (lo + hi) / 2
            lo, hi = (s, hi) if (3 * s - s ** 3) / 2 < t else (lo, s)
        z = min(max(K * s / math.sqrt(max(1 - s * s, 1e-6)), -rec["reach"]), rec["reach"])
        rec["stars"].append(dict(at=[p + z * q for p, q in zip(flat, c)], m=g - 5 * math.log10(pc / 10) - 2.6 * red, t=temperature(col - 1.34 * red)))
    rec["stars"].sort(key=lambda r: r["m"])
    rec["faintest"] = faint - 5 * math.log10(pc / 10) - 2.6 * red
    body["drawn"] = ["below", "depth"]
    body["placed"] = len(rec["stars"])
    print(f"{body['id']}: {len(rec['stars'])} measured down to {rec['faintest']:.1f}")


def write(data):
    import numpy as np
    seen = []
    for r in csv.DictReader(open(data / "hyg.csv", encoding="utf-8")):
        if not r["hip"] or r["proper"] == "Sol" or float(r["mag"]) > 7.8 and float(r["dist"]) > 15:
            continue
        seen.append(dict(hip=int(r["hip"]), ra=float(r["ra"]) * 15, dec=float(r["dec"]), pc=float(r["dist"]), mag=float(r["mag"]), pmra=float(r["pmra"]), pmdec=float(r["pmdec"]), ci=float(r["ci"] or 0)))
    bodies, recs, places = [], [], {}
    for q in OPEN:
        b, r, p = open_cluster(q, data, seen, np)
        bodies.append(b)
        recs.append(r)
        places.update(p)
    mix = mixtures(data)
    round_ = globular(data, mix)
    first = [v[0] for v in FAMOUS.values()]
    round_.sort(key=lambda q: (first.index(q[0]["id"]) if q[0]["id"] in first else 9, q[0]["pc"]))
    bodies += [b for b, _ in round_]
    recs += [r for _, r in round_]
    stars, head = b"", b""
    count = 0
    for b, r in zip(bodies, recs):
        k = 32767 / r["reach"]
        for s in r["stars"]:
            stars += struct.pack("<3h2B", *(max(-32767, min(32767, round(x * k))) for x in s["at"]), light(s["m"]), colour(s["t"]))
        head += struct.pack("<16s12f3I", b["id"].encode()[:16], *r["at"], r["reach"], *r["a"], *r["light"], r["faintest"], r["heat"], count, len(r["stars"]), r["mixture"])
        count += len(r["stars"])
    tail = b"".join(struct.pack("<f8B", n, *c) for rows, _ in mix for n, c in rows)
    known = b"".join(struct.pack("<3fI16s", *s["at"], i, s["name"].encode()) for i, b in enumerate(bodies) for s in b.get("stars", []))
    folder = OUT / "clusters"
    folder.mkdir(exist_ok=True)
    (folder / "clusters.bin").write_bytes(b"CLS1" + struct.pack("<5I", len(recs), count, STEPS, KINDS, len(known) // 32) + head + stars + tail + known)
    (folder / "hipparcos.json").write_text(json.dumps(dict(sorted(places.items())), separators=(",", ":")) + "\n")
    text = ",\n".join(json.dumps(b, ensure_ascii=False, separators=(",", ":")) for b in bodies)
    (OUT / "clusters.json").write_text('{"clusters":[\n' + text + "\n]}\n", encoding="utf-8")
    print(len(bodies), "clusters,", count, "stars,", (folder / "clusters.bin").stat().st_size, "bytes")


def check():
    bodies = json.loads((OUT / "clusters.json").read_text(encoding="utf-8"))["clusters"]
    raw = (OUT / "clusters/clusters.bin").read_bytes()
    n, stars, steps, kinds, names = struct.unpack_from("<5I", raw, 4)
    assert raw[:4] == b"CLS1" and n == len(bodies) and len(raw) == 24 + n * 76 + stars * 8 + kinds * steps * 12 + names * 32, "size of clusters.bin"
    assert len({b["id"] for b in bodies}) == n and len({b["id"].encode()[:16] for b in bodies}) == n, "an id twice"
    at = 0
    for i, b in enumerate(bodies):
        v = struct.unpack_from("<16s12f3I", raw, 24 + i * 76)
        assert v[0].rstrip(b"\0").decode() == b["id"][:16], b["id"]
        p = [x * b["pc"] for x in unit(b["ra"], b["dec"])]
        assert math.dist(p, v[1:4]) < 1e-3 * b["pc"] and v[4] > 0 and min(v[5:8]) > 0 and min(v[8:11]) >= 0 and sum(v[8:11]) > 0, b["id"]
        assert v[13] == at and (v[15] == 3) == (b["kind"] == "open"), b["id"]
        lights = [raw[24 + n * 76 + k * 8 + 6] for k in range(at, at + v[14])]
        assert lights == sorted(lights), b["id"] + ": the brightest first"
        at += v[14]
    assert at == stars
    places = json.loads((OUT / "clusters/hipparcos.json").read_text())
    for b in bodies:
        for s in b.get("stars", []):
            assert abs(places[str(s["hip"])] - s["pc"]) < .011, s["name"]
    for id_ in ("pleiades", "hyades", "omega-centauri", "47-tucanae", "m13"):
        assert any(b["id"] == id_ for b in bodies), id_
    print(n, "clusters,", stars, "measured stars")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    check() if sys.argv[1] == "--check" else write(Path(sys.argv[1]))
