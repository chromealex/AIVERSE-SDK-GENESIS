"""Prespecified common-support scoring, independent of the forward solver."""
import argparse
from bisect import bisect_right
from collections import defaultdict
import csv
from functools import lru_cache
import math
from pathlib import Path
import random
from statistics import median

from sections import HERE, observations, save, table

BOUNDS = (0, 50, 100, 1000, 3500, 6000)
BANDS = list(zip(BOUNDS, BOUNDS[1:]))
LARGE = [(0, 6000), (0, 100), (1000, 6000)]
MODELS = [f"B{i:02}" for i in range(1, 11)]
FIELDS = ["phosphateUmolKg", "silicateUmolKg"]


def mean(v):
    return math.fsum(v) / len(v)


def profiles(rows):
    by_model = defaultdict(list)
    for r in rows:
        a, b = float(r["top_dbar"]), float(r["bottom_dbar"])
        values = tuple(float(r[k]) for k in FIELDS)
        if not all(math.isfinite(x) and x >= 0 for x in values):
            raise ValueError("invalid prediction")
        by_model[r["model"]].append((a, b, values))
    if set(by_model) != set(MODELS):
        raise ValueError("missing or unregistered model")
    out = {}
    for m in MODELS:
        expected = [(0, 6000)] if m == "B01" else [(0, 100), (100, 6000)] if m == "B02" else BANDS
        entries = sorted(by_model[m])
        if [(a, b) for a, b, _ in entries] != expected:
            raise ValueError("unexpected layer support " + m)
        out[m] = [next(v for lo, hi, v in entries if lo <= a and b <= hi) for a, b in BANDS]
    return out


def pearson(x, y):
    # Discard numerical gradients of a few ulps in homogeneous controls.
    if max(x)-min(x) < 1e-12 or max(y)-min(y) < 1e-12:
        return None
    mx, my = mean(x), mean(y)
    u, v = [[t-m for t in s] for s, m in ((x, mx), (y, my))]
    num = math.fsum(a*b for a, b in zip(u, v))
    den = math.sqrt(math.fsum(a*a for a in u) * math.fsum(b*b for b in v))
    return num/den


@lru_cache(maxsize=3)
def draws(n):
    rng = random.Random(944)
    return [[rng.randrange(n) for _ in range(n)] for _ in range(500)]


def interval(stations, delta):
    groups = defaultdict(list)
    for s, d in zip(stations, delta):
        groups[s].append(d)
    amounts = [(math.fsum(groups[s]), len(groups[s])) for s in sorted(groups)]
    errors = []
    for selection in draws(len(groups)):
        total, count = 0., 0
        for i in selection:
            value, n = amounts[i]
            total += value
            count += n
        errors.append(total / count)
    errors.sort()
    return errors[12], errors[487]


def within(x, y):
    return abs(y-x) <= .25*abs(x)


def metrics(name, n_stations, band, stations, many):
    if not stations:
        return
    for m in MODELS:
        values = many[m]
        joint = sum(all(within(r[i], r[i+2]) for i in range(2)) for r in values) / len(values)
        for i, element in enumerate(("P", "Si")):
            obs, pred = [[row[j] for row in values] for j in (i, i+2)]
            d = [y-x for x, y in zip(obs, pred)]
            mag = list(map(abs, d))
            changes = [abs(r[i+2]-r[i])-v for r, v in zip(many["B01"], mag)]
            ns = len(set(stations))
            # Comparing the sign of a concentration is only useful for differences.
            signs = None
            if band == "gradient":
                def sign(y):
                    return (y > 1e-12) - (y < -1e-12)
                signs = sum(sign(x) == sign(y) for x, y in zip(obs, pred))/len(d)
            yield [name, band, element, m, len(d), ns, ns/n_stations, mean(obs), mean(pred),
                   mean(d), mean(mag), math.sqrt(mean([x*x for x in d])), median(mag),
                   pearson(obs, pred), signs, joint, *interval(stations, d),
                   sum(x > 1e-12 for x in changes), sum(abs(x) <= 1e-12 for x in changes),
                   sum(x < -1e-12 for x in changes)]


def gradient(rows):
    # rows carry paired measurements and model values, in the same order.
    return tuple(mean([r[i] for r in rows if r[4] >= 1000]) -
                 mean([r[i] for r in rows if r[4] < 100]) for i in range(4))


def column(rows):
    terms = [[], [], [], []]
    for a, b in BANDS:
        layer = [r for r in rows if a <= r[4] < b]
        kg_m2 = 1e4 * (b-a) / 9.81
        for i in range(4):
            terms[i].append(mean([r[i] for r in layer]) * kg_m2 * 1e-6)
    return tuple(map(math.fsum, terms))


def evaluate(name, total, pairs, predictions, locations):
    for a, b in LARGE + BANDS:
        used = [(s, x, y, bisect_right(BOUNDS, p)-1) for s, p, x, y, _, _ in pairs if a <= p < b]
        yield from metrics(name, total, f"{a}-{b}", [u[0] for u in used], {
            m: [(x, y, *predictions[m][k]) for s, x, y, k in used] for m in MODELS})
    station = defaultdict(list)
    for s, p, x, y, lat, lon in pairs:
        station[s].append((p, x, y, lat, lon))
    for label, fn in (("gradient", gradient), ("inventory", column)):
        by_model = defaultdict(list)
        ids = []
        for s in sorted(station):
            rows = station[s]
            levels = {bisect_right(BOUNDS, p)-1 for p, *_ in rows}
            if label == "gradient":
                if not (levels & {0, 1} and levels & {3, 4}):
                    continue
            elif len(levels) != 5:
                continue
            ids.append(s)
            for m in MODELS:
                seq = [(x, y, *predictions[m][bisect_right(BOUNDS, p)-1], p)
                       for p, x, y, _, _ in rows]
                by_model[m].append(fn(seq))
            if label == "gradient":
                locations.append([name, s, rows[0][3], rows[0][4], *by_model["B10"][-1]])
        yield from metrics(name, total, label, ids, by_model)


def map_svg(rows):
    # Cylindrical equidistant station maps, identical scales in each column.
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1080" height="780" viewBox="0 0 1080 780">',
           '<rect width="1080" height="780" fill="#fafcfc"/>',
           '<g fill="#132f4a" font-family="sans-serif" font-size="15">',
           '<text x="32" y="35" font-size="21">Deep minus surface · matched stations · µmol/kg solution</text>']
    palette = ["#b64036", "#baeaec", "#63b8bd", "#187f91", "#063651"]
    for i, (species, edges) in enumerate((("Phosphate", [0, 1, 2, 3]), ("Silicate", [0, 40, 80, 120]))):
        for j in range(2):
            x0, y0 = 58+530*i, 113+320*j
            svg.append(f'<text x="{x0}" y="{y0-17}">{species} · {"observed" if j == 0 else "B10"}</text>')
            svg.append(f'<rect x="{x0}" y="{y0}" width="448" height="216" fill="#eaf0f3"/>')
            for lon in (-120, -60, 0, 60):
                x = x0+2*(lon+128)
                svg.append(f'<path d="M{x} {y0}v216" stroke="white"/><text x="{x}" y="{y0+235}" text-anchor="middle">{lon}°</text>')
            for lat in (-60, -30, 0, 30):
                y = y0+2*(32-lat)
                svg.append(f'<path d="M{x0} {y}h448" stroke="white"/><text x="{x0-6}" y="{y+5}" text-anchor="end">{lat}°</text>')
            for name, lon in (("P18",-106), ("A13.5",-2), ("I07N", 58)):
                svg.append(f'<text x="{x0+2*(lon+128)}" y="{y0+255}" text-anchor="middle">{name}</text>')
            for name, s, lat, lon, *v in rows:
                value = v[i+2*j]
                color = palette[bisect_right(edges, value)]
                x, y = x0+2*(lon+128), y0+2*(32-lat)
                svg.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="2.4" fill="{color}"><title>{name} {s} · {value:.3f}</title></circle>')
        for k, color in enumerate(palette):
            label = "&lt;0" if not k else f"≥{edges[k-1]}"
            x = 58+i*530+90*k
            svg.append(f'<rect x="{x}" y="716" width="19" height="16" fill="{color}"/><text x="{x+25}" y="730">{label}</text>')
    svg.append('<text x="32" y="765">Longitude × latitude. First accepted position per station. No interpolation. A13.5 is a replay.</text></g></svg>')
    return ("\n".join(svg)+"\n").encode()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=Path, help="directory with the three CCHDO originals")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    data = observations(args.write, args.source)
    with (HERE.parent/"profiles.csv").open() as f:
        pred = profiles(csv.DictReader(f))
    locations, scores = [], []
    for name, (total, pairs) in data.items():
        scores.extend(evaluate(name, total, pairs, pred, locations))
    header = ("section,band,element,model,n,stations,coverage,observed,predicted,bias,mae,rmse,"
              "medianAbsError,pearson,signMatch,joint25,biasLo,biasHi,improved,tied,worse")
    table("scores.csv", header.split(","), scores, args.write)
    table("stations.csv", "section station lat lon observedP observedSi B10P B10Si".split(),
          locations, args.write)
    save("maps.svg", map_svg(locations), args.write)
    print(f"{len(scores)} score rows, {len(locations)} matched stations")


if __name__ == "__main__":
    main()
