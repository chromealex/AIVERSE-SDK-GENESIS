#!/usr/bin/env python3
"""Every known asteroid and comet with its orbit, for examples/solar/small.js.

    python3 tools/solar/small.py OUT [--cache DIR]        # needs ssd-api.jpl.nasa.gov; DIR keeps the answers (a.json, c.json)

The source is the Small-Body Database of JPL (https://ssd-api.jpl.nasa.gov/doc/sbdb_query.html): the orbits of the Minor
Planet Center's bodies, one set of elements a body. Writes, brightest bodies first:

  small.json     {jd, count, chunks: [bodies in each], columns, kinds, classes: [bodies of each], hazardous, sources, retrieved, low, step}
  orbits-N.bin   gzip, little-endian; for n bodies eight columns, each whole, one after another (small.json says the same in `columns`):
                 uint32 a (low * exp(a * step), AU; fine enough for the mean motion to hold for centuries), uint16 e / 65535, inclination / 65535 * 180,
                 node, argument of perihelion, mean anomaly at jd (/ 65536 of a turn; ecliptic of J2000), uint8 class (+ 64: hazardous), uint8 H * 8
  ids-N.bin      gzip; uint32 id (as differences), uint16 measured diameter (0: not measured; exp(d / 4000) / 1000, km), uint8 year of the first observation - 1800
  names.json     for each N, [number, name, number, name, ...] of the asteroids that have one
  comets.json    {rows: [[designation, name, q, e, i, node, peri, time of perihelion (JD), class, diameter, year of the first observation], ...]}

An id below 2^31 is the asteroid's number; above, a designation: 2^31 + (year - 1800) << 23 | first letter << 18 | second letter << 13 |
cycle; years 1801-1804 stand for the surveys P-L, T-1, T-2, T-3, whose number fills the lower 23 bits.
"""
import argparse, array, collections, datetime as dt, gzip, json, math, pathlib, re, sys, time, urllib.parse, urllib.request

API = "https://ssd-api.jpl.nasa.gov/sbdb_query.api"
KINDS = ["main", "inner", "outer", "hilda", "trojan", "near", "mars", "centaur", "tno", "other"]
OF = dict(MBA=0, IMB=1, OMB=2, TJN=4, AMO=5, APO=5, ATE=5, IEO=5, MCA=6, CEN=7, TNO=8)
LOW, STEP, CHUNK = .2, math.log(1e5) / (2 ** 32 - 1), 1 << 17
COLUMNS = [["a", "uint32", "AU", "low * exp(x * step)"], ["e", "uint16", "", "x / 65535"], ["inclination", "uint16", "degrees", "x * 180 / 65535"], ["node", "uint16", "degrees", "x * 360 / 65536"],
           ["perihelion", "uint16", "degrees", "x * 360 / 65536"], ["anomaly", "uint16", "degrees at jd", "x * 360 / 65536"], ["class", "uint8", "", "kinds[x & 63], x & 64: hazardous"], ["H", "uint8", "magnitudes", "x / 8"]]
# Bright icy bodies that JPL lists without a diameter: from star occultations, New Horizons and the heat measured by Herschel, km. A guess by brightness would make Eris three times too large.
SIZES = {28978: 710, 50000: 1090, 90377: 995, 90482: 910, 120347: 850, 134340: 2377, 136108: 1560, 136199: 2326, 136472: 1430, 174567: 740, 225088: 1230, 486958: 18}
SURVEYS = {"P-L": 1, "T-1": 2, "T-2": 3, "T-3": 4}
FIELDS = dict(a="pdes,name,pha,class,H,diameter,e,a,i,om,w,ma,epoch,first_obs,q,tp", c="pdes,name,full_name,prefix,class,M1,diameter,q,e,i,om,w,tp,epoch,first_obs")


def ask(kind, cache):
    f = cache / f"{kind}.json" if cache else None
    if f and f.exists(): text = f.read_text()
    else:
        url = API + "?" + urllib.parse.urlencode({"fields": FIELDS[kind], "sb-kind": kind, "full-prec": "true"})
        for k in range(4):
            try:
                with urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (compatible; orbit catalogue)"}), timeout=900) as r: text = r.read().decode()
                break
            except Exception as e:
                print(kind, e, file=sys.stderr)
                if k == 3: raise
                time.sleep(30 * (k + 1))
        if f: cache.mkdir(parents=True, exist_ok=True); f.write_text(text)
    d = json.loads(text); assert int(d["count"]) == len(d["data"]), (d["count"], len(d["data"])); return [dict(zip(d["fields"], r)) for r in d["data"]]


def code(pdes):
    if pdes.isdigit(): return int(pdes)
    m = re.fullmatch(r"(\d+) (P-L|T-[123])", pdes)
    if m: return 1 << 31 | SURVEYS[m[2]] << 23 | int(m[1])
    m = re.fullmatch(r"A?(\d{3,4}) ([A-Z])([A-Z])(\d*)", pdes)
    if not m: return None
    y = int(m[1]) if len(m[1]) == 4 else 1000 + int(m[1]); n = int(m[4] or 0)
    return 1 << 31 | (y - 1800) << 23 | (ord(m[2]) - 65) << 18 | (ord(m[3]) - 65) << 13 | n if 1804 < y < 2055 and n < 8192 else None


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument("out", type=pathlib.Path); p.add_argument("--cache", type=pathlib.Path); o = p.parse_args(); o.out.mkdir(parents=True, exist_ok=True)
    num = lambda r, k: float(r[k]) if r.get(k) not in (None, "") else None; year = lambda r: int(re.sub(r"\D", "0", str(r.get("first_obs") or "0")[:4]) or 0)
    comets = []; path = lambda r, name: [r["pdes"], name.strip(), *(round(num(r, k), n) for k, n in (("q", 6), ("e", 7), ("i", 4), ("om", 4), ("w", 4), ("tp", 3))), r["class"], num(r, "diameter"), year(r)]
    whole = lambda r: None not in [num(r, k) for k in ("q", "e", "i", "om", "w", "tp")]
    raw = ask("a", o.cache); jd = float(collections.Counter(r["epoch"] for r in raw).most_common(1)[0][0]); rows, names, lost = [], {}, collections.Counter()
    for r in raw:
        a, e, i, node, w, m, t = (num(r, k) for k in ("a", "e", "i", "om", "w", "ma", "epoch")); c = code(r["pdes"])
        if e is not None and e >= 1 and whole(r): comets.append(path(r, r["pdes"] + (f"/{r['name']}" if r["name"] else ""))); continue     # 1I/'Oumuamua
        if None in (a, e, i, node, w, m, t) or not 0 <= e < 1 or not LOW < a < LOW * 1e5: lost["orbit " + str(r["class"])] += 1; continue
        if c is None: lost["designation"] += 1; print("designation", r["pdes"], file=sys.stderr); continue
        H = num(r, "H"); k = OF.get(r["class"], 9); k = 3 if k in (0, 2) and 3.7 < a < 4.2 and e < .4 else k; m = (m + .9856076686 / a ** 1.5 * (jd - t)) / 360
        rows.append((H if H is not None else 25, c, a, e, i, node, w, m, k, r["pha"] == "Y", num(r, "diameter") or SIZES.get(c, 0), year(r)))
        if r["pdes"].isdigit() and r["name"]: names[c] = r["name"]
    rows.sort(); turn = lambda x: int(round(x % 1 * 65536)) & 65535; clip = lambda x, top: max(0, min(top, int(round(x)))); u16 = lambda it: array.array("H", it).tobytes()
    for old in [*o.out.glob("orbits-*.bin"), *o.out.glob("ids-*.bin")]: old.unlink()
    chunks, called = [], []
    for at in range(0, len(rows), CHUNK):
        part = sorted(rows[at:at + CHUNK], key=lambda r: r[1]); H, c, a, e, i, node, w, m, k, pha, d, y = zip(*part)
        body = array.array("I", (clip(math.log(x / LOW) / STEP, 2 ** 32 - 1) for x in a)).tobytes() + u16(clip(x * 65535, 65535) for x in e) + u16(clip(x / 180 * 65535, 65535) for x in i) + b"".join(u16(turn(x / s) for x in col) for col, s in ((node, 360), (w, 360), (m, 1))) + bytes(x + 64 * p for x, p in zip(k, pha)) + bytes(clip(x * 8, 255) for x in H)
        more = array.array("I", (b - a for a, b in zip((0, *c), c))).tobytes() + u16(clip(math.log(x * 1000) * 4000, 65535) if x > .001 else 0 for x in d) + bytes(clip(x - 1800, 255) for x in y)
        for name, b in (("orbits", body), ("ids", more)): (o.out / f"{name}-{len(chunks)}.bin").write_bytes(gzip.compress(b, 9, mtime=0))
        chunks.append(len(part)); called.append([x for v in c if v in names for x in (v, names[v])])
    for r in ask("c", o.cache):
        if whole(r): comets.append(path(r, r["full_name"] or r["pdes"]))
        else: lost["comet"] += 1
    comets.sort(key=lambda r: r[2]); dump = lambda f, d: (o.out / f).write_text(json.dumps(d, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    dump("names.json", called); dump("comets.json", {"rows": comets}); count = collections.Counter(r[8] for r in rows)
    meta = dict(jd=jd, count=len(rows), chunks=chunks, columns=COLUMNS, kinds=KINDS, classes=[count[k] for k in range(10)], hazardous=sum(r[9] for r in rows), measured=sum(r[10] > 0 for r in rows), named=len(names), comets=len(comets), low=LOW, step=STEP, retrieved=dt.date.today().isoformat(), left=dict(lost), sources=["https://ssd-api.jpl.nasa.gov/doc/sbdb_query.html", "https://www.minorplanetcenter.net/"])
    dump("small.json", meta); print(json.dumps(meta)); print({f.name: f.stat().st_size for f in o.out.iterdir()})


if __name__ == "__main__": main()
