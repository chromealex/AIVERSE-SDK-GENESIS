#!/usr/bin/env python3
"""The Solar System's data (examples/solar, docs/solar.md): every body has what the page needs, and orbits stand where the sky has them."""
import base64, datetime, gzip, importlib.util, itertools, json, math, pathlib, struct, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent / "examples/solar"
bad = []
def check(ok, text): None if ok else bad.append(text)

SEEN = {"pluto": ((25, 175, 0), (10, -20, 1), (-60, 0, 1)), "charon": ((20, 0, 0), (0, 160, 1), (-60, 0, 1)), "triton": ((-20, 10, 0), (0, 170, 1))}      # Sputnik Planitia, the canyons of Charon, the cantaloupe of Triton were seen from near
bodies = {b["id"]: b for b in json.loads((ROOT / "bodies.json").read_text(encoding="utf8"))["bodies"]}
atlas = {"earth", "mars", "venus"}                       # their maps come with the atlas
for k, b in bodies.items():
    v = b["view"]; check(b["blurb"] and b["name"]["ru"] and b["name"]["en"], f"{k}: no words"); check(not b["parent"] or b["parent"] in bodies, f"{k}: unknown parent")
    if k in atlas: continue
    check(b["caption"], f"{k}: does not say what is drawn"); check((ROOT / k / "thumb.webp").exists(), f"{k}: no thumb")
    if v["type"] == "globe":
        g = json.loads((ROOT / k / "globe/globe.json").read_text(encoding="utf8")); check(abs(g["radiusKm"] / b["facts"]["radiusKm"] - 1) < .005, f"{k}: radius {g['radiusKm']} on the map, {b['facts']['radiusKm']} in the facts")
        for f in ("height.bin", "color.jpg", "life.jpg", "ground.jpg", "clouds.jpg"): check((ROOT / k / "globe" / f).exists(), f"{k}: no {f}")
        if "made" in g:                              # where the picture is drawn: 4 degrees a cell, as wide as the share says
            m = g["made"]; cells = base64.b64decode(m["bits"]); high = m["width"] // 2; there = [[cells[(y * m["width"] + x) >> 3] >> 7 - (y * m["width"] + x & 7) & 1 for x in range(m["width"])] for y in range(high)]
            cos = [math.cos(math.pi * ((y + .5) / high - .5)) for y in range(high)]; share = sum(sum(r) * c for r, c in zip(there, cos)) / sum(cos) / m["width"]; check(abs(share - m["share"]) < .03, f"{k}: {share:.2f} of the picture is marked as drawn, {m['share']} is said")
            for lat, lon, drawn in SEEN.get(k, ()): check(there[int((90 - lat) / 4)][int((lon + 180) / 4)] == drawn, f"{k}: {lat}, {lon} should be {'drawn' if drawn else 'measured'}")
        else: check(k not in SEEN, f"{k}: does not say which places are drawn")
        check((g["relief"] == "measured") == (b["source"]["relief"] == "measured"), f"{k}: the relief is {g['relief']} on the map and {b['source']['relief']} on the page")
    elif v["type"] == "rock":                            # a closed shape that turns no side inside out, with the picture it asks for
        raw = (ROOT / k / "shape.bin").read_bytes(); n, t = struct.unpack_from("<2I", raw); at = 8 + n * 7 + n % 2; end = at + t * 6; check(len(raw) in (end, end + n * 6) and n < 65536, f"{k}: broken shape")
        # Bodies that hang over themselves: places of the points on a ball after the triangles (tools/solar/fold.py).
        folded = k in ("churyumov-gerasimenko", "arrokoth", "itokawa", "toutatis", "eros", "ida", "halley", "borrelly", "wild-2", "hartley-2", "selam", "donaldjohanson", "torifune"); check((len(raw) > end) == folded, f"{k}: laid out on a ball or not")
        if folded: q = struct.unpack_from(f"<{n * 3}H", raw, end); check(all(abs(sum((q[i + j] / 32767.5 - 1) ** 2 for j in range(3)) - 1) < 1e-3 for i in range(0, len(q), 3)), f"{k}: places off the ball")
        p = [x / 32767.5 - 1 for x in struct.unpack_from(f"<{n * 3}H", raw, 8)]; ix = struct.unpack_from(f"<{t * 3}H", raw, at); edges = {}; volume = 0
        for i in range(0, t * 3, 3):
            tri = ix[i:i + 3]; (ax, ay, az), (bx, by, bz), (cx, cy, cz) = (p[j * 3:j * 3 + 3] for j in tri); volume += (ax * (by * cz - bz * cy) + ay * (bz * cx - bx * cz) + az * (bx * cy - by * cx)) / 6
            for a, c in zip(tri, tri[1:] + tri[:1]): edges[a, c] = edges.get((a, c), 0) + 1
        open_ = sum((c, a) not in edges for a, c in edges); check(open_ < t * .001, f"{k}: {open_} open edges"); check(.03 < volume < 4.19, f"{k}: volume {volume:.2f}"); check(max(sum(x * x for x in p[i:i + 3]) for i in range(0, n * 3, 3)) > .9, f"{k}: not scaled to its largest radius")
        check((ROOT / k / "color.jpg").exists() == (v.get("map", True) is not False) and ("color" in v or v.get("map", True)), f"{k}: picture and view disagree"); check((ROOT / k / "normal.webp").exists() == bool(v.get("normal")), f"{k}: map of normals")
    elif v["type"] == "craft":                           # a spacecraft of its true size, flying round a body that exists
        raw = gzip.decompress((ROOT / k / "model.bin").read_bytes()); n, two, one, half = struct.unpack_from("<3If", raw); t = (two + one) * 3; check(len(raw) == 16 + n * 32 + t * 4, f"{k}: broken model"); check(v["over"] in bodies, f"{k}: no host")
        plane = lambda at, m, w, i: bytes(x & 255 for x in itertools.accumulate(raw[at + m * i:at + m * (i + 1)])) if w else raw[at + m * i:at + m * (i + 1)]; part = lambda f: struct.unpack(f"<{n}f", bytes(itertools.chain.from_iterable(zip(*(plane(16, n, True, f + i) for i in range(4))))))
        z = [a | b << 8 | c << 16 | d << 24 for a, b, c, d in zip(*(plane(16 + n * 32, t, False, i) for i in range(4)))]; ix = list(itertools.accumulate((x >> 1) ^ -(x & 1) for x in z)); check(min(ix) >= 0 and max(ix) < n, f"{k}: a triangle outside the model")
        size = max(max(q) - min(q) for q in map(part, (0, 4, 8))); check(abs(size / b["facts"]["sizeM"] - 1) < .03, f"{k}: {size:.1f} m long, {b['facts']['sizeM']} in the facts"); look = json.loads((ROOT / k / "look.json").read_text()); check(max(plane(16, n, True, 12)) < look["wide"] + look["small"], f"{k}: a picture that is not there")
        sheets = -(-look["wide"] // 16) - (-look["small"] // 64); check(all((ROOT / k / f).exists() for f in ["shade.webp"] + [f"{w}-{i}.webp" for w in ("color", "normal") for i in range(sheets)]), f"{k}: a sheet is missing")
        for h in b["highlights"]: g = h.get("go"); check(g and max(map(abs, g["at"])) <= half and math.dist(g["at"], g["eye"]) > 1.5, f"{k}: no way to «{h['title']}»")
    elif "as" not in v: check((ROOT / k / "color.jpg").exists(), f"{k}: no map"); check("rings" not in v or (ROOT / k / "rings.png").exists(), f"{k}: no rings")
    f = b["facts"]
    if all(x in f for x in ("massKg", "radiusKm", "gravityMs2")) and k not in ("jupiter", "saturn", "uranus", "neptune"): check(abs(6.6743e-11 * f["massKg"] / (f["radiusKm"] * 1e3) ** 2 / f["gravityMs2"] - 1) < .03, f"{k}: gravity does not follow from mass and radius")
    if all(x in f for x in ("massKg", "radiusKm", "densityKgM3")): check(abs(f["massKg"] / (4 / 3 * math.pi * (f["radiusKm"] * 1e3) ** 3) / f["densityKgM3"] - 1) < .03, f"{k}: density does not follow from mass and radius")
    for h in b["highlights"]: check("lat" not in h or (-90 <= h["lat"] <= 90 and -180 <= h["lon"] <= 180 and h["distanceKm"] > 0), f"{k}: place of «{h['title']}»")

d = json.loads((ROOT / "orbits.json").read_text(encoding="utf8")); rows = {r[0]: r for h in d["hosts"].values() for r in h}; dot = lambda a, b: sum(x * y for x, y in zip(a, b)); cross = lambda a, b: [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
for r in rows.values(): P, Q = r[6:9], r[9:12]; check(abs(dot(P, P) - 1) < 1e-3 and abs(dot(Q, Q) - 1) < 1e-3 and abs(dot(P, Q)) < 1e-3 and (r[3] > 1 if r[-1] == "guest" else 0 <= r[3] < 1) and r[2] > 1, f"orbit of {r[1]}")
tilt = lambda k: math.degrees(math.acos(max(-1, min(1, cross(rows[k][6:9], rows[k][9:12])[1]))))
for k, want in dict(io=0, europa=.5, titan=.3, rhea=.4, titania=180, miranda=175.7, triton=157, charon=0, phobos=1.1, iapetus=15, phoebe=152).items(): check(abs(tilt(k) - want) < 4, f"{k}: plane {tilt(k):.1f} deg from the equator, expected {want}")   # Uranus: IAU north, its moons run backwards
AU = 149597870.7 / 695700
for host, names in d["hosts"].items():                                                              # Kepler's third law within one family
    k = [r[5] ** 2 * r[2] ** 3 for r in names if r[13] in ("major", "planet")]; check(not k or max(k) / min(k) < 1.03, f"{host}: periods and distances disagree")
for k, b in bodies.items():
    if k in rows and "distanceKm" in b["facts"]: R = 695700 if not b["parent"] else bodies[b["parent"]]["view"].get("radiusKm", {"earth": 6378.137, "mars": 3396.19, "pluto": 1188.3}.get(b["parent"], bodies[b["parent"]]["facts"]["radiusKm"])); check(abs(rows[k][2] * R / b["facts"]["distanceKm"] - 1) < .015, f"{k}: distance {rows[k][2] * R:.0f} in the orbit, {b['facts']['distanceKm']} in the facts")
def cloud(name): raw = (ROOT / name).read_bytes(); check(len(raw) % 16 == 0, name); return list(struct.iter_unpack("<f5H2B", raw))
main, kuiper, sats = cloud("main.bin"), cloud("kuiper.bin"), cloud("satellites.bin"); names = (ROOT / "satellites.txt").read_text(encoding="utf8").split("\n")
belt = [r[0] / AU for r in main if r[6] == 0]; near = lambda a: sum(abs(x - a) < .012 for x in belt); check(near(2.50) < .35 * (near(2.44) + near(2.56)) / 2 and near(2.825) < .5 * (near(2.77) + near(2.88)) / 2, "Kirkwood gaps are missing"); check(sum(38 < r[0] / AU < 49 for r in kuiper) > .5 * len(kuiper), "the Kuiper belt is not where it should be")
check(len(sats) == len(names) > 30000, "satellites and their names differ in number"); check(all(r[0] > 1 for r in sats), "a satellite inside the Earth")
def longitude(name):
    a, e, i, node, w, m, *_ = sats[next(k for k, n in enumerate(names) if n.startswith(name))]; return ((node + w + m) / 65536 * 360 - (280.46061837 + 360.98564736629 * (d["satellitesJd"] - 2451545)) + 180) % 360 - 180
for n, lon in {"ASTRA 1KR": 19.2, "INTELSAT 10-02": -1, "GOES 18": -137}.items(): check(abs(longitude(n) - lon) < .7, f"{n} stands at {longitude(n):.1f}, its slot is {lon}")
# The daily feed (tools/solar/live.py), on answers written here in the form of CelesTrak and Horizons.
spec = importlib.util.spec_from_file_location("live", ROOT.parent.parent / "tools/solar/live.py"); live = importlib.util.module_from_spec(spec); spec.loader.exec_module(live)
epoch = datetime.datetime(2026, 12, 21, 12, tzinfo=datetime.timezone.utc); head = "OBJECT_NAME,OBJECT_ID,EPOCH,MEAN_MOTION,ECCENTRICITY,INCLINATION,RA_OF_ASC_NODE,ARG_OF_PERICENTER,MEAN_ANOMALY,EPHEMERIS_TYPE,CLASSIFICATION_TYPE,NORAD_CAT_ID,ELEMENT_SET_NO,REV_AT_EPOCH,BSTAR,MEAN_MOTION_DOT,MEAN_MOTION_DDOT\n"
live.get = lambda url, tries=3: head + "ISS (ZARYA),1998-067A,2026-12-21T12:00:00,15.5,.0005,51.63,100,50,10,0,U,25544,999,1,0,0,0\n" + "".join(f"STARLINK-{i},x,2026-12-21T12:00:00,15.06,.0001,53,{i % 360},0,{i % 360},0,U,{100000 + i},999,1,0,0,0\n" for i in range(9000)) if "celestrak" in url else json.dumps(dict(result="$$SOE\n2461396.000800740, A.D. 2026-Dec-21, 1.0E-02, 1800.0, 86.0, 30.0, 270.0, 2461396.0, .05, 80.0, 81.0, 1837.0, 1870.0, .08,\n$$EOE"))
raw, words, named, about = live.satellites(live.julian(epoch) + 1); first = struct.unpack_from("<f5H2B", raw); check(about["count"] == 9001 and len(raw) == 9001 * 16 and words.startswith("ISS"), "the feed loses satellites")
check(abs(first[0] - 1.0657) < .001 and abs(first[3] / 65535 * 360 - (100 - 4.98)) < .1 and abs(first[5] / 65535 - (10 / 360 + .5)) < 1e-4 and named[0]["id"] == "iss", f"a day of drift of the ISS: {first}")   # its node goes back 5 degrees a day
at, row = live.horizons(-85, "500@301", epoch, epoch, 30)[0]; check(abs(at - 2461396) < 1e-6 and row == [1837.0, .01, 86.0, 30.0, 270.0, 80.0], f"Horizons is read wrong: {at} {row}")
print(f"{len(bodies)} bodies, {len(rows)} orbits, {len(main)} + {len(kuiper)} small bodies, {len(sats)} satellites"); print("\n".join(bad)); sys.exit(bool(bad))
