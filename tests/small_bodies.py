#!/usr/bin/env python3
"""All known asteroids and comets (examples/solar/small, tools/solar/small.py): the files agree and known bodies fly where they should."""
import array, gzip, json, math, pathlib, shutil, subprocess, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent / "examples/solar/small"; bad = []
def check(ok, text): None if ok else bad.append(text)
load = lambda f: json.loads((ROOT / f).read_text(encoding="utf8"))
def column(kind, raw, at, n): a = array.array(kind); a.frombytes(raw[at:at + n * a.itemsize]); return a, at + n * a.itemsize

meta, names, comets = load("small.json"), load("names.json"), load("comets.json")["rows"]
check(sum(meta["chunks"]) == meta["count"] == sum(meta["classes"]), "the pieces do not add up"); check(meta["count"] > 1_400_000, f"only {meta['count']} asteroids"); check(len(comets) == meta["comets"] > 3500, f"only {len(comets)} comets"); check(len(names) == len(meta["chunks"]), "names and pieces differ")
check(sum(meta["left"].values()) < .001 * meta["count"], f"left out: {meta['left']}")
# number: a (AU), e, inclination, class, larger than, smaller than (km)
KNOWN = {1: (2.766, .080, 10.6, 0, 900, 980), 136199: (67.9, .44, 44.0, 8, 2300, 2350), 4: (2.361, .089, 7.1, 0, 500, 540), 153: (3.97, .14, 7.8, 3, 150, 180), 433: (1.458, .223, 10.8, 5, 10, 25), 588: (5.21, .147, 10.3, 4, 120, 150), 99942: (.922, .191, 3.34, 5, .3, .4), 101955: (1.126, .204, 6.03, 5, .4, .6), 134340: (39.6, .25, 17.1, 8, 2300, 2400), 2060: (13.7, .38, 6.9, 7, 100, 250)}
seen, brightness, gap, total = set(), [], [0, 0, 0], 0
for k, n in enumerate(meta["chunks"]):
    raw = gzip.decompress((ROOT / f"orbits-{k}.bin").read_bytes()); check(len(raw) == n * 16, f"orbits-{k}: {len(raw)} bytes for {n} bodies"); a, at = column("I", raw, 0, n); cols = []
    for _ in range(5): c, at = column("H", raw, at, n); cols.append(c)
    kinds, H = raw[at:at + n], raw[at + n:]; more = gzip.decompress((ROOT / f"ids-{k}.bin").read_bytes()); check(len(more) == n * 7, f"ids-{k}: {len(more)} bytes"); d, at = column("I", more, 0, n); size, at = column("H", more, at, n); brightness.append(sum(H) / n)
    ids, last = [], 0
    for x in d: last += x; ids.append(last)
    check(all(x > 0 for x in d), f"ids-{k}: a body twice or out of order"); have = set(ids); check(not have & seen, f"ids-{k}: bodies of another piece"); seen |= have; check(have >= set(names[k][::2]), f"names of piece {k} belong elsewhere")
    for number, (A, e, inc, kind, lo, hi) in KNOWN.items():
        if number not in have: continue
        i = ids.index(number); got = meta["low"] * math.exp(a[i] * meta["step"]), cols[0][i] / 65535, cols[1][i] / 65535 * 180; km = math.exp(size[i] / 4000) / 1000 if size[i] else 0; total += 1
        check(abs(got[0] / A - 1) < .01 and abs(got[1] - e) < .012 and abs(got[2] - inc) < .3 and kinds[i] & 63 in ({0, 1, 2} if kind == 0 else {kind}), f"{number}: a {got[0]:.3f}, e {got[1]:.3f}, i {got[2]:.1f}, class {kinds[i] & 63}"); check(lo < km < hi, f"{number}: {km:.2f} km across")
        if number == 99942: check(kinds[i] & 64, "Apophis is not marked as hazardous")
    lo, step = meta["low"], meta["step"]
    if k < 3:
        for x in a:
            v = lo * math.exp(x * step)
            for j, at_ in enumerate((2.44, 2.50, 2.56)): gap[j] += abs(v - at_) < .012
check(total == len(KNOWN), f"{len(KNOWN) - total} well-known bodies are missing"); check(brightness == sorted(brightness), "the brightest are not first"); check(gap[1] < .35 * (gap[0] + gap[2]) / 2, "the Kirkwood gap at 2.5 AU is missing")
rows = {r[0]: r for r in comets}
for key, (q, e, inc) in {"1P": (.575, .968, 162.2), "2P": (.339, .847, 11.4), "67P": (1.243, .641, 7.04), "C/1995 O1": (.914, .995, 89.4)}.items():
    r = rows.get(key) or rows.get(key[2:]); check(r and abs(r[2] - q) < .03 and abs(r[3] - e) < .01 and abs(r[4] - inc) < .6, f"comet {key}: {r}")
check(sum(r[3] > 1.1 for r in comets) >= 3, "interstellar visitors are missing"); check(all(r[2] > 0 and r[3] >= 0 for r in comets), "a comet without an orbit")
if shutil.which("node"): r = subprocess.run(["node", str(pathlib.Path(__file__).with_suffix(".mjs"))], capture_output=True, text=True, encoding="utf8"); check(r.returncode == 0, "the page's side:\n" + r.stdout + r.stderr[-1500:])
else: print("no node: the search and the orbits of the page are not checked")
print(f"{meta['count']} asteroids ({meta['named']} named), {len(comets)} comets, {meta['retrieved']}"); print("\n".join(bad)); sys.exit(bool(bad))
