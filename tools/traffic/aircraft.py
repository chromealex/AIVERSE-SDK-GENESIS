#!/usr/bin/env python3
"""Where the airliners of the Earth are: a snapshot for examples/world/Traffic.h, made by .github/workflows/aircraft.yml.

    python3 tools/traffic/aircraft.py OUT [--old PREVIOUS] [--requests 5]

Source: adsb.lol, the open network of ADS-B receivers, ODbL 1.0 (https://www.adsb.lol/docs/open-data/api). It answers 500
requests a day without a key, for all runs together: 96 runs of five. One request brings every aircraft of one type in the whole world, so each run
asks for the types that have the most aircraft unseen for the longest. ADSBLOL_KEY, if set, is a key of one's own with a larger allowance.

Writes aircraft.bin, little-endian:
  header 16 bytes: 'GAIR', version 1 (u32), aircraft (u32), time of the snapshot, Unix seconds (u32);
  per aircraft 58 bytes: ICAO address (u32), callsign (8 bytes, spaces), type (4 bytes, spaces), then three fixes, newest first,
  14 bytes each: age at the snapshot, s (u16, 65535: none), lat and lon (i24, 180/2^23 degrees), altitude over the sea, 2 m steps
  (i16; on the ground -32768), course over the ground (u16, 360/65536 degrees), speed (u8, 1.5 m/s), climb (i8, 0.2 m/s).
and state.json: when each type was asked for and how many there were. Military aircraft and those whose owners asked not to be shown (LADD, PIA)
are left out, private ones are not asked for.
"""
import argparse, gzip, json, os, pathlib, struct, time, urllib.error, urllib.request

# Type designators with the number seen in the air on a December afternoon, a start for the first runs.
TYPES = {"B738": 1100, "A320": 750, "A321": 600, "A20N": 700, "A21N": 650, "B38M": 600, "B737": 300, "B739": 300, "E75L": 350, "A319": 350, "B39M": 150, "B77W": 350, "B789": 350,
         "A333": 200, "A359": 300, "B788": 180, "A332": 180, "CRJ9": 150, "CRJ7": 120, "BCS3": 200, "E190": 130, "E195": 60, "E295": 70, "AT76": 200, "DH8D": 100, "B763": 150, "B752": 100, "B772": 60,
         "B77L": 90, "B744": 60, "B748": 60, "A388": 45, "A35K": 50, "B78X": 60, "BCS1": 50, "E170": 60, "CRJ2": 80, "A339": 70}
KEEP = 3 * 3600         # a fix older than this says nothing
CODE = b"GAIR"
ROW = struct.Struct("<I8s4s42s")


def ask(kind):
    head = {"User-Agent": "genesis-site traffic snapshot (one run in 15 minutes)", "Accept-Encoding": "gzip"}
    if os.environ.get("ADSBLOL_KEY"): head["x-api-key"] = os.environ["ADSBLOL_KEY"]
    with urllib.request.urlopen(urllib.request.Request(f"https://api.adsb.lol/v2/type/{kind}", headers=head), timeout=60) as r:
        b = r.read()
        return json.loads(gzip.decompress(b) if r.headers.get("Content-Encoding") == "gzip" else b), r.headers.get("x-ratelimit-remaining")


def i24(v): return int(v).to_bytes(3, "little", signed=True)


def fix(f, now):
    if not f: return b"\xff\xff" + bytes(12)
    t, lat, lon, alt, course, speed, climb = f
    k = (1 << 23) / 180
    return (struct.pack("<H", min(65534, max(0, round(now - t)))) + i24(max(-(1 << 23), min((1 << 23) - 1, round(lat * k)))) + i24(max(-(1 << 23), min((1 << 23) - 1, round(lon * k))))
            + struct.pack("<hHBb", -32768 if alt is None else max(-500, min(32767, round(alt / 2))), round(course * 65536 / 360) & 65535, min(255, round(speed / 1.5)), max(-127, min(127, round(climb * 5)))))


def unfix(b, now):
    age, = struct.unpack_from("<H", b)
    if age == 65535: return None
    alt, course, speed, climb = struct.unpack_from("<hHBb", b, 8); k = 180 / (1 << 23)
    return now - age, int.from_bytes(b[2:5], "little", signed=True) * k, int.from_bytes(b[5:8], "little", signed=True) * k, None if alt == -32768 else alt * 2, course * 360 / 65536, speed * 1.5, climb / 5


def read(path):
    b = path.read_bytes() if path.exists() else b""
    if b[:4] != CODE: return {}
    _, version, count, now = struct.unpack_from("<4sIII", b); out = {}
    if version != 1: return {}
    for i in range(count):
        icao, call, kind, fixes = ROW.unpack_from(b, 16 + i * ROW.size)
        out[icao] = [call, kind, [f for f in (unfix(fixes[k * 14:k * 14 + 14], now) for k in range(3)) if f]]
    return out


def take(seen, answer):
    """Adds the aircraft of one answer, returns how many there were."""
    now, n = answer["now"] / 1000, 0
    for a in answer.get("ac") or []:
        if a.get("dbFlags", 0) & 13 or a.get("hex", "~").startswith("~") or "lat" not in a or "lon" not in a or a.get("seen_pos", 1e9) > 300: continue
        ground = a.get("alt_baro") == "ground"
        course = a.get("track", a.get("true_heading")); height = a.get("alt_geom", a.get("alt_baro"))
        if course is None or not ground and (height is None or "gs" not in a): continue
        n += 1
        t = now - a["seen_pos"]; new = (t, a["lat"], a["lon"], None if ground else height * .3048, course, a.get("gs", 0) * .514444, 0 if ground else a.get("geom_rate", a.get("baro_rate", 0)) * .00508)
        icao = int(a["hex"], 16); row = seen.setdefault(icao, [b"", b"", []])
        row[0] = (a.get("flight") or a.get("r") or "").strip().encode("ascii", "replace")[:8].ljust(8); row[1] = a.get("t", "").encode("ascii", "replace")[:4].ljust(4)
        if not row[2] or t - row[2][0][0] > 30: row[2] = [new] + row[2][:2]
    return n


def write(path, seen, now):
    rows = []
    for icao, (call, kind, fixes) in sorted(seen.items()):
        fixes = [f for f in fixes if now - f[0] < KEEP]
        if fixes: rows.append(ROW.pack(icao, call, kind, b"".join(fix(fixes[k] if k < len(fixes) else None, now) for k in range(3))))
    path.write_bytes(struct.pack("<4sIII", CODE, 1, len(rows), now) + b"".join(rows))
    return len(rows)


def main():
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0]); p.add_argument("out", type=pathlib.Path); p.add_argument("--old", type=pathlib.Path); p.add_argument("--requests", type=int, default=5)
    o = p.parse_args(); old = o.old or o.out; o.out.mkdir(parents=True, exist_ok=True)
    seen = read(old / "aircraft.bin"); state = json.loads((old / "state.json").read_text()) if (old / "state.json").exists() else {}
    now = time.time()
    weight = lambda k: state.get(k, {}).get("count", TYPES[k]) * min(now - state.get(k, {}).get("at", 0), 7200)
    got = 0
    for kind in sorted(TYPES, key=weight, reverse=True)[:o.requests]:
        try: answer, left = ask(kind)
        except (urllib.error.URLError, OSError, ValueError) as e:
            print(f"{kind}: {e}")
            if getattr(e, "code", 0) == 429: break          # the day's allowance is spent: the page flies on with what it has
            continue
        n = take(seen, answer); state[kind] = {"at": round(time.time()), "count": n}; got += 1
        print(f"{kind}: {n} aircraft, {left} requests left"); time.sleep(1)
    if not got: raise SystemExit("no answer from adsb.lol")
    print(write(o.out / "aircraft.bin", seen, round(time.time())), "aircraft in the snapshot,", (o.out / "aircraft.bin").stat().st_size, "bytes")
    (o.out / "state.json").write_text(json.dumps(state, sort_keys=True))


if __name__ == "__main__": main()
