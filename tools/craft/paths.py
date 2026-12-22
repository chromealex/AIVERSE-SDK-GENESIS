#!/usr/bin/env python3
"""True paths of orbiters and flybys past their body, from JPL Horizons, for examples/craft/<body>.json (docs/craft.md).

    python3 tools/craft/paths.py OUT.json          ask Horizons (run by .github/workflows/craft-paths.yml)
    python3 tools/craft/paths.py --apply OUT.json  write `path` into the records and `pole` into their file

`path` = {"jd": moment (UTC), "els": [a km, e, inclination, node, pericentre, mean anomaly]}, degrees on the ICRF equator, computed
here from the state vector and the GM of the body. `pole` = [right ascension, declination] of the body's north pole. A flyby of a small body is a straight line: {"jd", "line": [x, y, z km, vx, vy, vz km/s]}
at the closest point. `nearKm` is the distance to the centre there: it checks the card against Horizons.
"""
import csv, datetime as dt, json, math, pathlib, sys, time, urllib.parse, urllib.request, zlib

ROOT = pathlib.Path(__file__).resolve().parents[2]
CRAFT = ROOT / "examples/craft"
TDB = 69.184 / 86400
# Horizons centre, GM km3/s2
BODIES = {
    "sun": ("500@10", 1.32712440042e11),
    "mercury": ("500@199", 22031.87), "jupiter": ("500@599", 126686534.), "saturn": ("500@699", 37931208.), "uranus": ("500@799", 5793951.),
    "neptune": ("500@899", 6835100.), "pluto": ("500@999", 869.6), "titan": ("500@606", 8978.14), "io": ("500@501", 5959.92), "europa": ("500@502", 3202.74),
    "ganymede": ("500@503", 9887.83), "callisto": ("500@504", 7179.29), "enceladus": ("500@602", 7.211), "triton": ("500@801", 1428.5),
    "miranda": ("500@705", 4.4), "charon": ("500@901", 105.9), "iapetus": ("500@608", 120.52), "ceres": ("500@2000001", 62.6284), "vesta": ("500@2000004", 17.2882),
    "eros": ("500@2000433", 4.4631e-4), "itokawa": ("500@2025143", 2.36e-9), "ryugu": ("500@2162173", 3.0e-8), "bennu": ("500@2101955", 4.8904e-9),
    "ida": ("500@2000243", 2.75e-3), "mathilde": ("500@2000253", 6.9e-3), "lutetia": ("500@2000021", 0.1134), "arrokoth": ("500@2486958", 5e-8),
    "didymos": ("500@2065803", 3.5e-8), "churyumov-gerasimenko": ("500@1000012", 6.662e-7),
}
# North poles of these bodies on the ICRF, degrees (IAU report of 2015, pck00011; Triton with its precession in 1989; Arrokoth from the New Horizons team)
POLE = dict(sun=(286.13, 63.87), mercury=(281.01, 61.414), jupiter=(268.057, 64.495), io=(268.05, 64.5), europa=(268.08, 64.51), ganymede=(268.2, 64.57), callisto=(268.72, 64.83), saturn=(40.589, 83.537), titan=(39.483, 83.428),
            enceladus=(40.66, 83.52), iapetus=(318.16, 75.03), uranus=(257.311, -15.175), miranda=(257.43, -15.08), neptune=(299.36, 43.46), triton=(296.9, 20.3), pluto=(132.993, -6.163), charon=(132.993, -6.163), arrokoth=(317.5, -24.9),
            ceres=(291.418, 66.764), vesta=(309.031, 42.235), eros=(11.35, 17.22), bennu=(85.65, -60.17), **{"churyumov-gerasimenko": (69.54, 64.11)})
# Not in Horizons as vectors past the body: Mariner 10, Galileo at Ida, Rosetta at Lutetia. The spin axis of Mathilde is not known, so its flyby has no place among its rocks.
# record, body, Horizons number, moment; "near": the closest point within `hours` of it
WANT = [
    ("messenger", "mercury", -236, "2015-04-28 12:00", 0),
    ("galileo", "jupiter", -77, "1997-06-26 00:00", 0), ("pioneer-10-jupiter", "jupiter", -23, "1973-12-04 02:26", 12), ("pioneer-11-jupiter", "jupiter", -24, "1974-12-03 05:21", 12),
    ("voyager-1-jupiter", "jupiter", -31, "1979-03-05 12:05", 12), ("voyager-2-jupiter", "jupiter", -32, "1979-07-09 22:29", 12), ("ulysses-jupiter", "jupiter", -55, "1992-02-08 12:02", 12),
    ("cassini-jupiter", "jupiter", -82, "2000-12-30 10:05", 48), ("new-horizons-jupiter", "jupiter", -98, "2007-02-28 05:43", 24),
    ("cassini", "saturn", -82, "2017-08-20 00:00", 0), ("pioneer-11-saturn", "saturn", -24, "1979-09-01 16:31", 12), ("voyager-1-saturn", "saturn", -31, "1980-11-12 23:46", 12), ("voyager-2-saturn", "saturn", -32, "1981-08-26 03:24", 12),
    ("voyager-1-titan", "titan", -31, "1980-11-12 05:41", 6), ("voyager-2-uranus", "uranus", -32, "1986-01-24 17:59", 12), ("voyager-2-miranda", "miranda", -32, "1986-01-24 17:03", 3),
    ("voyager-2-neptune", "neptune", -32, "1989-08-25 03:56", 12), ("voyager-2-triton", "triton", -32, "1989-08-25 09:10", 5),
    ("new-horizons-pluto", "pluto", -98, "2015-07-14 11:49", 6), ("new-horizons-charon", "charon", -98, "2015-07-14 12:03", 6), ("new-horizons-arrokoth", "arrokoth", -98, "2019-01-01 05:33", 6),
    ("dawn-vesta", "vesta", -203, "2012-03-01 00:00", 0), ("dawn", "ceres", -203, "2018-10-25 00:00", 0), ("near-shoemaker", "eros", -93, "2000-07-20 00:00", 0),
    ("rosetta", "churyumov-gerasimenko", -226, "2014-10-20 00:00", 0),
    ("osiris-rex", "bennu", -64, "2019-07-15 00:00", 0), ("galileo-io", "io", -77, "2001-10-16 01:23", 5), ("galileo-europa", "europa", -77, "1997-12-16 12:03", 5),
    ("galileo-ganymede", "ganymede", -77, "2000-05-20 10:10", 5), ("galileo-callisto", "callisto", -77, "2001-05-25 11:24", 5),
    ("juno-ganymede", "ganymede", -61, "2021-06-07 16:56", 5), ("juno-europa", "europa", -61, "2022-09-29 09:36", 5), ("juno-io", "io", -61, "2023-12-30 08:36", 5),
    ("cassini-enceladus", "enceladus", -82, "2015-10-28 15:23", 4), ("cassini-titan", "titan", -82, "2010-06-21 01:27", 5), ("cassini-iapetus", "iapetus", -82, "2007-09-10 14:16", 6),
    # Round the Sun, silent: the orbit goes on by itself from the last day Horizons has. Tianwen-2 keeps to its asteroid.
    *((i, "sun", number, "2026-12-22 00:00", 0) for i, number in (("ulysses", -55), ("pioneer-10", -23), ("pioneer-11", -24), ("kepler", -227), ("spitzer", -79), ("gaia", -139479), ("tianwen-2", "469219;"))),
    ("genesis-probe", "sun", -47, "2020-01-01 00:00", 0), ("ice", "sun", -111, "2015-12-30 00:00", 0), ("deep-space-1", "sun", -30, "2003-12-30 00:00", 0), ("stardust", "sun", -29, "2011-03-12 00:00", 0), ("deep-impact", "sun", -140, "2020-01-09 00:00", 0),
]


# Horizons does not know these: perihelion, aphelion (au) and tilt to the ecliptic as published (Helios, Vega, Giotto, Sakigake:
# their pages in Wikipedia; Suisei: NSSDC). The turn of the orbit and the place on it are made up, `shape` says so.
SHAPES = {"helios-1": (.31, .99, .02), "helios-2": (.29, .98, 0), "vega-1-halley": (.70, .98, 2.3), "vega-2-halley": (.70, .98, 2.3), "giotto": (.73, 1.04, 2.09), "suisei": (.68, 1.01, .9), "sakigake": (.92, 1.15, .07)}


def shape(i, low, high, tilt):
    a, luck = (low + high) / 2 * 149597870.7, lambda what: zlib.crc32((i + what).encode()) % 3600 / 10
    return {"jd": 2451545.0, "els": [round(a), round((high - low) / (high + low), 6), round(23.4393 + tilt, 4), 0, luck("w"), luck("M")], "shape": True}


def horizons(number, centre, start, stop, step):
    q = dict(format="json", COMMAND=f"'{number}'", CENTER=f"'{centre}'", EPHEM_TYPE="'VECTORS'", REF_PLANE="'FRAME'", REF_SYSTEM="'ICRF'", OUT_UNITS="'KM-S'", VEC_TABLE="'2'", CSV_FORMAT="'YES'",
             START_TIME=f"'{start:%Y-%m-%d %H:%M}'", STOP_TIME=f"'{stop:%Y-%m-%d %H:%M}'", STEP_SIZE=f"'{step} m'")
    url = "https://ssd.jpl.nasa.gov/api/horizons.api?" + urllib.parse.urlencode(q)
    for k in range(3):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (compatible; orbit tables)"}), timeout=90) as r: data = json.load(r)
            break
        except Exception:
            if k == 2: raise
            time.sleep(4 * (k + 1))
    text = data.get("result") or data.get("error", "")
    if "$$SOE" not in text: raise ValueError(" ".join(text.split())[-220:])
    return [(float(r[0]) - TDB, [float(x) for x in r[2:8]]) for r in csv.reader(text.split("$$SOE")[1].split("$$EOE")[0].strip().splitlines())]


def elements(s, mu):
    """Osculating elements of a state vector; a < 0 and M in degrees of the hyperbolic anomaly for e > 1."""
    r, v = s[:3], s[3:]; dot = lambda a, b: sum(x * y for x, y in zip(a, b)); cross = lambda a, b: [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
    R, V2, h = math.sqrt(dot(r, r)), dot(v, v), cross(r, v); H = math.sqrt(dot(h, h)); a = 1 / (2 / R - V2 / mu); vh = cross(v, h); ev = [vh[k] / mu - r[k] / R for k in range(3)]; e = math.sqrt(dot(ev, ev))
    inc = math.acos(h[2] / H); node = math.atan2(h[0], -h[1]); n = [math.cos(node), math.sin(node), 0]; m = [c / H for c in cross(h, n)]
    w = math.atan2(dot(ev, m), dot(ev, n)); nu = math.atan2(dot(r, m), dot(r, n)) - w; rv = dot(r, v)
    if e < 1: E = math.atan2(math.sqrt(1 - e * e) * math.sin(nu), e + math.cos(nu)); M = E - e * math.sin(E)
    else: F = math.asinh(rv / (e * math.sqrt(mu * -a))); M = e * math.sinh(F) - F
    return [float(f"{a:.9g}"), float(f"{e:.9g}"), *(round(math.degrees(x) % 360, 5) for x in (inc, node, w)), round(math.degrees(M) % 360 if e < 1 else math.degrees(M), 5)]


def fetch(out):
    paths = {}
    for i, body, number, when, hours in WANT:
        centre, mu = BODIES[body]; t = dt.datetime.fromisoformat(when)
        try:
            if hours:
                rows = horizons(number, centre, t - dt.timedelta(hours=hours), t + dt.timedelta(hours=hours), max(1, hours // 3))
                jd = min(rows, key=lambda r: sum(x * x for x in r[1][:3]))[0]; t = dt.datetime(2000, 1, 1, 12) + dt.timedelta(days=jd + TDB - 2451545)
                rows = horizons(number, centre, t - dt.timedelta(minutes=30), t + dt.timedelta(minutes=30), 1)
            else: rows = horizons(number, centre, t, t + dt.timedelta(minutes=2), 1)
            jd, s = min(rows, key=lambda r: sum(x * x for x in r[1][:3])) if hours else rows[0]
        except Exception as e: print(f"{i}: {e}", file=sys.stderr); continue
        near, speed = math.sqrt(sum(x * x for x in s[:3])), math.sqrt(sum(x * x for x in s[3:])); els = elements(s, mu)
        paths[i] = {"body": body, "nearKm": round(near, 3), "kmS": round(speed, 5), "path": {"jd": round(jd, 6), **({"els": els} if els[1] < 1000 else {"line": [round(x, 4) for x in s[:3]] + [round(x, 6) for x in s[3:]]})}}
        print(json.dumps({i: paths[i]}), flush=True)
    out.write_text(json.dumps(paths, indent=1) + "\n", "utf-8")


def apply(source):
    paths = json.loads(source.read_text("utf-8")) | {i: {"body": "sun", "path": shape(i, *v)} for i, v in SHAPES.items()}
    for file in sorted(CRAFT.glob("*.json")):
        data = json.loads(file.read_text("utf-8")); hit = 0
        for c in data["craft"] if "craft" in data else []:
            if c["id"] in paths and paths[c["id"]]["body"] == data["body"]: c["path"] = paths[c["id"]]["path"]; hit += 1
        if hit: data = {"body": data["body"], "module": data.get("module"), "pole": POLE[data["body"]], "craft": data["craft"]}
        if hit: file.write_text(json.dumps(data, ensure_ascii=False, indent=1) + "\n", "utf-8"); print(file.name, hit)


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--apply": apply(pathlib.Path(sys.argv[2]))
    elif len(sys.argv) == 2: fetch(pathlib.Path(sys.argv[1]))
    else: sys.exit(__doc__)
