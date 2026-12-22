#!/usr/bin/env python3
"""Where the spacecraft are today: fresh orbits for examples/solar/solar.js, made once a day by .github/workflows/sky.yml.

    python3 tools/solar/live.py OUT [--old PREVIOUS]

Writes into OUT, in the format of tools/solar/orbits.py:
  satellites.bin, satellites.txt  every satellite CelesTrak lists as active;
  live.json  {jd, satellites: {jd, count, epoch}, craft: {host: [{id, en, ru, from, step, els: [[a, e, i, node, peri, M], ...]}]}}
             elements of named craft: kilometres and degrees on the ICRF equator, `from` and `step` in days (JD, UTC).
A source that does not answer keeps its part of PREVIOUS: the page shows how old it is and hides what is too old.
Sources: CelesTrak (https://celestrak.org), one request a group a day; JPL Horizons (https://ssd.jpl.nasa.gov/horizons).
"""
import argparse, csv, datetime as dt, io, json, math, pathlib, struct, sys, time, urllib.parse, urllib.request

J2, RE, MU, RAD = 1.08262668e-3, 6378.137, 398600.4418, math.pi / 180
TDB = 69.184 / 86400                         # Horizons keeps dynamical time, the browser civil time
EARTH = {"25544": ("iss", "ISS", "МКС"), "48274": ("tiangong", "Tiangong", "Тяньгун"), "20580": ("hubble", "Hubble", "Хаббл"), "25989": ("xmm-newton", "XMM-Newton", "XMM-Newton"), "25867": ("chandra", "Chandra", "Чандра")}
# host, its centre at Horizons, days ahead, step in minutes, craft: (Horizons number, id, English, Russian)
CRAFT = [
    ("moon", "500@301", 3, 30, [(-85, "lro", "LRO", "LRO"), (-155, "danuri", "Danuri", "Танури"), (-152, "chandrayaan-2", "Chandrayaan-2", "Чандраян-2"), (-1176, "capstone", "CAPSTONE", "CAPSTONE"), (-192, "artemis-p1", "ARTEMIS-P1", "ARTEMIS-P1"), (-193, "artemis-p2", "ARTEMIS-P2", "ARTEMIS-P2")]),
    ("mars", "500@499", 3, 30, [(-74, "mro", "MRO", "MRO"), (-53, "odyssey", "Mars Odyssey", "Марс Одиссей"), (-41, "mars-express", "Mars Express", "Марс-экспресс"), (-143, "tgo", "ExoMars TGO", "ExoMars TGO"), (-202, "maven", "MAVEN", "MAVEN"), (-62, "hope", "Hope", "Надежда")]),
    ("mercury", "500@199", 3, 30, [(-121, "bepicolombo", "BepiColombo", "BepiColombo")]),
    ("jupiter", "500@599", 3, 60, [(-61, "juno-probe", "Juno", "Юнона")]),
    ("sun", "500@10", 3, 1440, [(-96, "parker", "Parker Solar Probe", "Паркер"), (-144, "solar-orbiter", "Solar Orbiter", "Solar Orbiter"), (-234, "stereo-a", "STEREO-A", "STEREO-A"), (-31, "voyager-1", "Voyager 1", "Вояджер-1"), (-32, "voyager-2", "Voyager 2", "Вояджер-2"), (-98, "new-horizons", "New Horizons", "Новые горизонты"),
                               (-49, "lucy", "Lucy", "Люси"), (-255, "psyche-probe", "Psyche (spacecraft)", "Психея (аппарат)"), (-28, "juice", "JUICE", "JUICE"), (-159, "europa-clipper", "Europa Clipper", "Европа-клипер"), (-91, "hera", "Hera", "Гера"), (-64, "osiris-apex", "OSIRIS-APEX", "OSIRIS-APEX"), (-37, "hayabusa2", "Hayabusa2", "Хаябуса-2"),
                               (-170, "webb", "James Webb", "Джеймс Уэбб"), (-680, "euclid", "Euclid", "Евклид"), (-21, "soho", "SOHO", "SOHO"), (-121, "bepicolombo", "BepiColombo", "BepiColombo"), (-61, "juno-probe", "Juno", "Юнона"),
                               (-92, "ace", "ACE", "ACE"), (-8, "wind", "Wind", "Wind"), (-78, "dscovr", "DSCOVR", "DSCOVR"), (-231, "solar-1", "SOLAR-1", "SOLAR-1"), (-43, "imap", "IMAP", "IMAP"), (-156, "aditya-l1", "Aditya-L1", "Адитья-L1")]),
]

SILENT = {"odyssey": "2026-12-07"}             # still flies, no longer works: the day it ended; the page says so


def get(url, tries=3):
    for k in range(tries):
        try:
            with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (compatible; daily orbit feed)"}), timeout=60) as r: return r.read().decode()
        except Exception:
            if k == tries - 1: raise
            time.sleep(5 * (k + 1))


def julian(t): return t.timestamp() / 86400 + 2440587.5


def celestrak(group): return list(csv.DictReader(io.StringIO(get(f"https://celestrak.org/NORAD/elements/gp.php?GROUP={group}&FORMAT=csv"))))


def satellites(jd):
    """All rows brought to one date with the drift from the Earth's bulge and the measured drag."""
    nav = {r["NORAD_CAT_ID"] for r in celestrak("gnss")}; rows, names, named, seen, newest = [], [], [], set(), 0
    for group in ("active", "science"):              # the second one adds telescopes that are not manoeuvring
        for r in celestrak(group):
            key = r["NORAD_CAT_ID"]
            if key in seen: continue
            seen.add(key); name, rev, e, inc = r["OBJECT_NAME"].strip(), float(r["MEAN_MOTION"]), float(r["ECCENTRICITY"]), float(r["INCLINATION"]); t = julian(dt.datetime.fromisoformat(r["EPOCH"]).replace(tzinfo=dt.timezone.utc)); d = jd - t
            if not 0 < rev < 18 or not 0 <= e < 1 or abs(d) > 30: continue
            newest = max(newest, t); n = rev * 2 * math.pi / 86400; a = (MU / n / n) ** (1 / 3); ci = math.cos(inc * RAD); k = 1.5 * J2 * (RE / a / (1 - e * e)) ** 2 * n * 86400 / RAD
            kind = 1 if name.startswith("STARLINK") else 2 if key in nav else 3 if abs(rev - 1.0027) < .02 and e < .02 else 0
            row = (a / RE, e, inc, float(r["RA_OF_ASC_NODE"]) - k * ci * d, float(r["ARG_OF_PERICENTER"]) + k * (2 - 2.5 * (1 - ci * ci)) * d, float(r["MEAN_ANOMALY"]) / 360 + rev * d + float(r["MEAN_MOTION_DOT"]) * d * d, kind, 120)
            rows.append(row); names.append(name)
            if key in EARTH: i, en, ru = EARTH[key]; named.append({"id": i, "en": en, "ru": ru, "from": jd, "step": 1, "els": [[round(a, 3), round(e, 7), *(round(x % 360, 4) for x in row[2:5]), round(row[5] % 1 * 360, 4)]]})
    if len(rows) < 8000: raise ValueError(f"only {len(rows)} satellites")
    q = lambda x: int(round((x % 1) * 65535))
    raw = b"".join(struct.pack("<f5H2B", a, round(e * 65535), round(i / 180 * 65535), q(n / 360), q(w / 360), q(m), c, h) for a, e, i, n, w, m, c, h in rows)
    return raw, "\n".join(names), named, dict(jd=jd, count=len(rows), epoch=newest)


def horizons(number, centre, start, stop, minutes):
    q = dict(COMMAND=str(number), CENTER=centre, EPHEM_TYPE="ELEMENTS", REF_PLANE="FRAME", REF_SYSTEM="ICRF", OUT_UNITS="KM-D", CSV_FORMAT="YES", START_TIME=start.strftime("%Y-%m-%d %H:%M"), STOP_TIME=stop.strftime("%Y-%m-%d %H:%M"), STEP_SIZE=f"{minutes} m")
    text = json.loads(get("https://ssd.jpl.nasa.gov/api/horizons.api?format=json&" + urllib.parse.urlencode({k: f"'{v}'" for k, v in q.items()}), 2))["result"]
    if "$$SOE" not in text: raise ValueError(" ".join(text.split())[-160:])
    out = []
    for r in csv.reader(text.split("$$SOE")[1].split("$$EOE")[0].strip().splitlines()):
        e, inc, node, peri, m, a = (float(r[k]) for k in (2, 4, 5, 6, 9, 11)); out.append((float(r[0]) - TDB, [round(a, 3), round(e, 7), round(inc, 5), round(node, 5), round(peri, 5), round(m, 5)]))
    return out


def craft(now):
    start = now.replace(minute=0, second=0, microsecond=0) - dt.timedelta(hours=2)
    for host, centre, days, minutes, fleet in CRAFT:
        for number, i, en, ru in fleet:
            for ahead in (days, 1):                          # a trajectory may end sooner than the window
                try: rows = horizons(number, centre, start, start + dt.timedelta(days=ahead), minutes); break
                except Exception as e: rows, why = None, e
            if not rows: print(f"{host}/{i}: {why}", file=sys.stderr); continue
            a, e = rows[0][1][:2]
            if host != "sun" and (e >= 1 or a * (1 + e) > 2e7): print(f"{host}/{i}: not in orbit", file=sys.stderr); continue
            yield host, {"id": i, "en": en, "ru": ru, "from": round(rows[0][0], 7), "step": round(minutes / 1440, 7), "els": [r[1] for r in rows]}


def ended(live):
    for rows in live["craft"].values():
        for r in rows:
            if r["id"] in SILENT: r["off"] = SILENT[r["id"]]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument("out", type=pathlib.Path); p.add_argument("--old", type=pathlib.Path); o = p.parse_args(); o.out.mkdir(parents=True, exist_ok=True)
    now = dt.datetime.now(dt.timezone.utc); old = json.loads((o.old / "live.json").read_text(encoding="utf-8")) if o.old and (o.old / "live.json").exists() else {}; live = {"jd": julian(now), "satellites": old.get("satellites"), "craft": {}}; ok = 0
    try:
        raw, names, named, live["satellites"] = satellites(julian(now)); (o.out / "satellites.bin").write_bytes(raw); (o.out / "satellites.txt").write_text(names, encoding="utf-8"); live["craft"]["earth"] = named; ok += 1
    except Exception as e:
        print("celestrak:", e, file=sys.stderr); live["craft"]["earth"] = old.get("craft", {}).get("earth", [])
        for f in ("satellites.bin", "satellites.txt"):
            if o.old and (o.old / f).exists() and o.old.resolve() != o.out.resolve(): (o.out / f).write_bytes((o.old / f).read_bytes())
    for host, row in craft(now): live["craft"].setdefault(host, []).append(row); ok += 1
    for host, rows in old.get("craft", {}).items():          # yesterday's row still has two days in it
        have = {r["id"] for r in live["craft"].get(host, [])}
        live["craft"].setdefault(host, []).extend(r for r in rows if r["id"] not in have and r["from"] + r["step"] * len(r["els"]) > live["jd"])
    if not ok: raise SystemExit("no source answered")
    ended(live); (o.out / "live.json").write_text(json.dumps(live, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    print({h: [r["id"] for r in v] for h, v in live["craft"].items()}, live["satellites"])


if __name__ == "__main__": main()
