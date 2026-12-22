#!/usr/bin/env python3
"""The snapshot of aircraft: what is written comes back, hidden aircraft stay hidden. No network."""
import importlib.util, pathlib, sys, tempfile
spec = importlib.util.spec_from_file_location("aircraft", pathlib.Path(__file__).parents[1] / "tools/traffic/aircraft.py")
A = importlib.util.module_from_spec(spec); spec.loader.exec_module(A)
base = {"hex": "4ca87c", "flight": "RYR1  ", "t": "B738", "lat": -33.9461, "lon": 179.9999, "alt_geom": 37000, "gs": 450, "track": 359.9, "seen_pos": 2, "baro_rate": -1500}
answer = lambda now, *ac: {"now": now * 1000, "ac": list(ac)}
seen = {}
hidden = [{**base, "hex": h, "dbFlags": f} for h, f in (("a00001", 1), ("a00002", 4), ("a00003", 8))]
assert A.take(seen, answer(1000000, base, *hidden, {**base, "hex": "~12345"}, {"hex": "a00004"})) == 1 and list(seen) == [0x4ca87c]
A.take(seen, answer(1000900, {**base, "lat": -32, "alt_baro": "ground", "gs": 0}))
A.take(seen, answer(1000901, {**base, "lat": -32}))         # a second later: not a new fix
with tempfile.TemporaryDirectory() as d:
    p = pathlib.Path(d) / "aircraft.bin"
    assert A.write(p, seen, 1001000) == 1 and p.stat().st_size == 16 + A.ROW.size
    call, kind, fixes = A.read(p)[0x4ca87c]
    assert call == b"RYR1    " and kind == b"B738" and len(fixes) == 2 and fixes[0][3] is None
    t, lat, lon, alt, course, speed, climb = fixes[1]
    assert abs(t - 999998) < 1 and abs(lat + 33.9461) < 3e-5 and abs(abs(lon) - 179.9999) < 3e-5 and abs(alt - 11277.6) <= 1 and abs(course - 359.9) < .01 and abs(climb + 7.6) < .11 and abs(speed - 231.5) < 1
    assert A.write(p, seen, 1001000 + A.KEEP) == 0
print("ok"); sys.exit(0)
