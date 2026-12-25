"""Rover and walking routes of the lunar sites, from published positions.

The LROC mapping of the Apollo 11, 12 and 14 walks stays untouched. This file
holds every other route as the published numbers and joins them into one line
from the landing to the last known position of the vehicle. It needs no
download and rewrites only its own sections:

    python3 tools/reproduce/lunar/routes.py

Field "source" of a section:

* "stations": measured stops (tables of coordinates), joined smoothly.
* "navigation": LRV odometer and gyro readings called down by the crews,
  bearing 1 degree, range 100 m, corrected to the measured stops.
* "chart": read from a published route map scaled in metres.
* "reconstructed": only parts of the way are known. The rest is a plausible
  line past the named places, not a measurement.

Between the published points every route is an interpolation. A slight weave of
1.5 m keeps it from looking ruled. "leaves" and "parks" mark the sections that
begin at a lander and end under a vehicle.

Sources:
  Haase et al. 2019, Earth and Space Science, doi:10.1029/2018EA000408 (Apollo 17 stops)
  Smith and Mastin 1973, NASA TN D-7469 (LRV navigation readings)
  Karachevtseva et al. 2017, Icarus 283, 104-121, doi:10.1016/j.icarus.2016.05.021 (Lunokhod 2)
  Stooke, route maps of Yutu (final) and Yutu-2 (through 3 March 2019), planetary.org
  LROC featured image 1168 (Yutu-2 distances through 18 October 2020)
  Stooke 2025, LPSC 56, 1025 (order of the Pragyan drives)
  IAU Gazetteer of Planetary Nomenclature (craters along Lunokhod 1)
"""
# GPU-TWIN: exempt — optional offline data preparation.
import argparse
import json
import math
from pathlib import Path

RADIUS = 1737400.0
METRE = math.radians(1) * RADIUS  # metres in a degree of latitude
SOURCES = {
    "apollo17Stations": "Haase et al. 2019, Earth and Space Science, doi:10.1029/2018EA000408, tables 5-13",
    "lrvNavigation": "Smith and Mastin 1973, NASA TN D-7469, https://ntrs.nasa.gov/citations/19740003321",
    "lunokhod2": "Karachevtseva et al. 2017, Icarus 283, 104-121, doi:10.1016/j.icarus.2016.05.021, tables 6-7",
    "yutu": "P. Stooke, https://www.planetary.org/space-images/yutu-route-map",
    "yutu2": "P. Stooke, https://www.planetary.org/space-images/yutu-2-drive-map-up-to-early; LROC https://lroc.im-ldi.com/images/1168",
    "pragyan": "Stooke 2025, 56th LPSC, abstract 1025",
    "lunokhod1": "IAU Gazetteer of Planetary Nomenclature, craters of the Lunokhod 1 site",
}

# Haase et al. (2019), tables 5-13: LRV at each Apollo 17 station (lon, lat).
A17_STATIONS = {
    1: (30.78653, 20.15690), 2: (30.53033, 20.09916), 3: (30.56556, 20.17402),
    4: (30.62427, 20.21532), 5: (30.72611, 20.18572), 6: (30.79997, 20.28993),
    7: (30.81714, 20.29104), 8: (30.87753, 20.27663), 9: (30.83264, 20.23141),
}


def readings(text):
    """'39/1.1 88/1.6=8' gives (bearing to the origin, metres, station)."""
    out = []
    for word in text.split():
        head, _, station = word.partition("=")
        bearing, distance = head.split("/")
        out.append((float(bearing), 1000 * float(distance), station or None))
    return out


# TN D-7469: bearing from the vehicle to the navigation origin, and the range in
# kilometres. "=" marks a reading taken at a stop with a measured position.
DRIVES = [
    ("Apollo 15", 1, "A15_LM", "A15_LM", "A15_LM", """39/1.1 36/1.7 18/2.3 11/3.2 17/3.9 11/3.3 13/1.6 18/.7 34/.2"""),
    ("Apollo 15", 2, "A15_LM", "A15_LM", "A15_LM", """339/1.3 338/2.2 348/3.0 348/3.3 347/3.9 347/4.0 348/4.3
        347/4.4 346/4.7 343/5.0 347/5.0 349/4.7 350/4.3 347/3.4 350/3.3 347/2.0 340/1.5 352/.7 18/.2"""),
    ("Apollo 15", 3, "A15_ALSEP", "A15_LM", "A15_LM", """110/.2 113/.6 101/1.0 89/1.4 87/1.5 88/1.6 88/1.8 93/2.0
        90/1.4 92/.7"""),
    ("Apollo 16", 1, "A16_LM", "A16_LM", "A16_LM", """33/.1 65/.2 72/.3 89/.4 91/.5 89/.7 89/1.0 88/1.0 87/1.1
        86/1.2 87/1.4 88/1.4 89/.8 87/.8 60/.4 22/.1"""),
    ("Apollo 16", 2, "A16_LM", "A16_LM", "A16_LM", """10/.1 356/.3 350/.3 348/.8 346/.9 348/1.0 346/1.1 344/1.2
        347/1.5 348/1.6 352/1.7 355/2.0 354/2.2 354/2.5 355/2.8 355/3.0 355/3.3 354/3.4 354/3.6 355/3.7 355/4.0
        354/4.0 354/4.1 354/3.8 353/3.5 355/3.0 357/3.1 5/3.0 6/3.0 7/3.1 10/3.0 11/2.9 15/2.7 7/2.6
        8/1.9 14/1.1 28/.4 45/.12"""),
    ("Apollo 16", 3, "A16_LM", "A16_LM", "A16_LM", """162/.1 180/.3 195/.6 195/.9 189/1.2 195/1.4 193/1.7 195/1.9
        195/2.2 192/2.6 192/2.7 191/3.1 190/3.4 186/3.7 181/4.0 180/4.1 179/4.4 179/4.5 170/4.4 183/3.8 184/3.8
        186/3.7 188/3.6 191/3.1 192/1.9 194/1.4 198/.9 198/.7 196/.5 188/.1"""),
    ("Apollo 17", 2, "A17_SEP", "A17_LM", "A17_LM", """83/.5 83/1.0 81/1.4 78/2.0 80/2.6 82/2.6 80/2.9 83/3.8
        82/4.3 81/5.6 81/5.7 78/6.2 78/6.5 77/6.6 71/7.4 71/7.6=2 71/7.0 73/6.6 73/6.3 79/5.7 81/5.7 83/5.7
        87/5.9 87/6.0=3 87/5.9 90/5.3 93/5.2 94/5.1 94/5.1 94/5.0 98/4.8 99/4.7 101/4.5 102/4.4=4 102/3.8
        103/3.4 106/3.2 106/3.1 103/2.5 99/2.0 94/1.7 86/1.4=5 83/1.1 83/.7 82/.5"""),
    ("Apollo 17", 3, "A17_SEP", "A17_LM", "A17_LM", """207/.4 188/.9 187/1.1 185/1.5 184/2.3 192/3.1=6 193/3.1
        200/3.3=7 210/3.4 214/3.4 226/3.6 227/3.9 226/4.0=8 228/3.4 227/3.3 228/3.0 230/2.9 230/2.5 230/2.2=9
        236/2.1 244/1.7 250/1.4 253/1.1 252/.9 250/.9 252/.6 244/.4 252/.2"""),
]

# Karachevtseva et al. (2017), tables 6-7 (lon, lat) in driving order.
LUNOKHOD2 = [
    (30.40754, 25.99910), (30.40705, 25.99947), (30.40776, 25.99926), (30.43749, 25.97351), (30.45223, 25.90731),
    (30.45234, 25.89795), (30.45742, 25.87743), (30.44376, 25.74316), (30.45239, 25.73441), (30.47531, 25.76436),
    (30.47489, 25.76455), (30.45239, 25.73441), (30.48155, 25.79006), (30.54591, 25.80803), (30.61975, 25.79995),
    (30.72665, 25.80347), (30.84048, 25.82145), (30.89129, 25.79523), (30.87385, 25.78983), (30.89013, 25.78517),
    (30.90668, 25.79656), (30.92409, 25.78380), (30.91493, 25.82212),
]

# Lunokhod 1 has no published table. The International Astronomical Union
# named craters along its way. Pass each at the rim: lat, lon, diameter in
# metres, side of the passage in degrees from north.
LUNOKHOD1 = [
    (38.2282, -35.0040, 100, 90), (38.2024, -34.9840, 120, 250), (38.1994, -34.9819, 100, 160),
    (38.2024, -34.9840, 120, 60), (38.2282, -35.0040, 100, 290), (38.23764, -35.0040, 0, 0),
    (38.2536, -35.0063, 100, 100), (38.2642, -35.0203, 130, 80), (38.2687, -35.0280, 130, 45),
    (38.2700, -35.0124, 200, 330), (38.2896, -35.0185, 130, 120), (38.2839, -35.0068, 400, 20),
    (38.3130, -34.9989, 140, 230), (38.3135, -35.0072, 120, 150), (38.3167, -35.0123, 100, 200),
]

# Metres east and north of the lander, read from the route maps.
YUTU = [
    (-.2, 8), (1, 9.5), (4.5, 10.2), (8.3, 6.2), (8, -4), (-.3, -8.2), (-.4, -18.5), (-.2, -23.7), (-.8, -28.7),
    (-.7, -29.8), (-7.5, -31.2), (-9.9, -32.0), (-10.2, -33.8), (-13, -34.2), (-17.3, -29.1), (-23.9, -30.4),
    (-22, -28.4), (-16.8, -21.5), (-17.8, -15.4), (-13, -10.5),
]
YUTU2 = [
    (.2, -6.7), (-1, -13.7), (-2.8, -5.6), (-5.6, -2.5), (-5.3, 10.5), (-9.1, 15.5), (-12.3, 19.7), (-17.2, 22.5),
    (-19.7, 27.4), (-29.2, 33), (-36.2, 36.6), (-40.4, 32.3), (-42.5, 26.7), (-49.2, 18.6), (-55.2, 20.7),
    (-65, 21.8), (-68.2, 21.8),
]
# After the map ends only the distances are published: 385 m from the lander
# and 502 m driven by 18 October 2020, generally towards the north-west.
YUTU2_LATER = [
    (-88, 34), (-103, 58), (-128, 54), (-151, 40), (-178, 52), (-192, 79), (-221, 88), (-247, 74), (-275, 78),
    (-291, 104), (-318, 120), (-343, 113), (-361.8, 131.7),
]
# South, back north, the rim of South Crater, past the lander, around the 2 m
# crater B and along the larger crater to the west. 101 m were driven.
PRAGYAN = [
    (0, -5), (-.6, -10.5), (.6, -7.6), (3.6, -9.2), (5, -10.6), (2.8, -7.4), (-2.6, -4.6), (-8, -2), (-15, .4),
    (-21, .6), (-24.6, 2.3), (-26.6, .6), (-25.2, -1.5), (-23.4, -.4), (-27, 2.8), (-32, 1.2), (-36.4, 2.8),
    (-38, 7.2), (-36.4, 10.6),
]


class Frame:
    def __init__(self, at):
        self.lat, self.lon = at
        self.k = METRE * math.cos(math.radians(self.lat))

    def local(self, lat, lon):
        return (lon - self.lon) * self.k, (lat - self.lat) * METRE

    def degrees(self, p):
        return [round(self.lat + p[1] / METRE, 7), round(self.lon + p[0] / self.k, 7)]


def distance(a, b):
    return math.hypot(a[0] - b[0], a[1] - b[1])


def length(points):
    return sum(distance(a, b) for a, b in zip(points, points[1:]))


def toward(a, b, metres):
    d = max(distance(a, b), 1e-9)
    return a[0] + (b[0] - a[0]) * metres / d, a[1] + (b[1] - a[1]) * metres / d


def spline(points, step):
    """Centripetal Catmull-Rom through every point. It cannot loop or overshoot."""
    points = [p for i, p in enumerate(points) if not i or distance(p, points[i - 1]) > .05]
    first, last = points[0], points[-1]
    knots = [toward(first, points[1], -distance(first, points[1])), *points,
             toward(last, points[-2], -distance(last, points[-2]))]
    out = [first]
    for p0, p1, p2, p3 in zip(knots, knots[1:], knots[2:], knots[3:]):
        t0 = 0
        t1 = t0 + math.sqrt(distance(p0, p1))
        t2 = t1 + math.sqrt(distance(p1, p2))
        t3 = t2 + math.sqrt(distance(p2, p3))
        n = max(1, math.ceil(distance(p1, p2) / step))
        for i in range(1, n + 1):
            t = t1 + (t2 - t1) * i / n
            q = []
            for a, b, c, d in zip(p0, p1, p2, p3):
                x = a + (b - a) * (t - t0) / (t1 - t0)
                y = b + (c - b) * (t - t1) / (t2 - t1)
                z = c + (d - c) * (t - t2) / (t3 - t2)
                x, y = x + (y - x) * (t - t0) / (t2 - t0), y + (z - y) * (t - t1) / (t3 - t1)
                q.append(x + (y - x) * (t - t1) / (t2 - t1))
            out.append(tuple(q))
    return out


def weave(points, seed, amplitude=1.5):
    """Small steering corrections, fading out towards both ends."""
    total, s, out = length(points), 0, [points[0]]
    for i in range(1, len(points) - 1):
        s += distance(points[i - 1], points[i])
        a, b = points[i - 1], points[i + 1]
        d = max(distance(a, b), 1e-9)
        fade = min(1, max(0, s - 14) / 40, max(0, total - s - 4) / 40)
        side = amplitude * fade * (.62 * math.sin(s / 13.7 + seed) + .38 * math.sin(s / 6.1 + 2.3 * seed))
        out.append((points[i][0] - (b[1] - a[1]) / d * side, points[i][1] + (b[0] - a[0]) / d * side))
    return [*out, points[-1]]


def thin(points, tolerance):
    """Douglas-Peucker, without recursion."""
    keep, stack = {0, len(points) - 1}, [(0, len(points) - 1)]
    while stack:
        i, j = stack.pop()
        a, b = points[i], points[j]
        dx, dy = b[0] - a[0], b[1] - a[1]
        d2 = max(dx * dx + dy * dy, 1e-12)
        worst, at = 0, 0
        for k in range(i + 1, j):
            x, y = points[k][0] - a[0], points[k][1] - a[1]
            t = min(1, max(0, (x * dx + y * dy) / d2))
            e = math.hypot(x - t * dx, y - t * dy)
            if e > worst:
                worst, at = e, k
        if worst > tolerance:
            keep.add(at)
            stack += [(i, at), (at, j)]
    return [points[k] for k in sorted(keep)]


def widen(points, radius=5.):
    """Turn back around a stop on a loop a vehicle can drive."""
    out = [points[0]]
    for a, p, b in zip(points, points[1:], points[2:]):
        u, v = toward((0, 0), (p[0] - a[0], p[1] - a[1]), 1), toward((0, 0), (b[0] - p[0], b[1] - p[1]), 1)
        turn = math.atan2(u[0] * v[1] - u[1] * v[0], u[0] * v[0] + u[1] * v[1])
        if abs(turn) < 2 or min(distance(a, p), distance(p, b)) < 6 * radius:
            out.append(p)
            continue
        ahead = toward((0, 0), (u[0] - v[0], u[1] - v[1]), radius)
        side = (ahead[1], -ahead[0]) if turn > 0 else (-ahead[1], ahead[0])
        out += [(p[0] + side[0], p[1] + side[1]), (p[0] + ahead[0], p[1] + ahead[1]), (p[0] - side[0], p[1] - side[1])]
    return [*out, points[-1]]


def straight(points, metres):
    """Begin with a straight run: a ramp, or the wheels of a parked rover."""
    a, b = points[0], points[1]
    if distance(a, b) <= 1.2 * metres:
        raise ValueError("The first stop is too close for a straight run")
    return [a, *(toward(a, b, metres * t) for t in (.35, .7, 1)), *points[1:]]


def ends(points, leave=0., park=0.):
    if leave:
        points = straight(points, leave)
    if park:
        points = straight(points[::-1], park)[::-1]
    return points


def line(points, seed=0., large=True):
    if large:
        points = widen(points)
    fine = spline(points, 1.5 if large else .3)
    return thin(weave(fine, seed), .03) if large else thin(fine, .012)


def drive(row, by_id):
    """One LRV traverse as (east, north) metres from its starting stop."""
    mission, eva, origin, start, end, text = row
    frame = Frame(by_id[start])
    zero = frame.local(*by_id[origin])
    nav, anchor = [], {}
    for bearing, metres, station in readings(text):
        a = math.radians(bearing + 180)
        p = zero[0] + metres * math.sin(a), zero[1] + metres * math.cos(a)
        if station:
            lon, lat = A17_STATIONS[int(station)]
            q = frame.local(lat, lon)
            anchor[len(nav)] = q[0] - p[0], q[1] - p[1]
        nav.append(p)
    # The readings advance in steps of 100 m and 1 degree. Average that stair
    # and leave the stops where they are.
    for _ in range(3):
        nav = [p if i in anchor or i in (0, len(nav) - 1) else
               tuple(.25 * a + .5 * b + .25 * c for a, b, c in zip(nav[i - 1], p, nav[i + 1]))
               for i, p in enumerate(nav)]
    marks = sorted({-1: (0, 0), len(nav): (0, 0), **anchor}.items())
    way = []
    for (i, a), (j, b) in zip(marks, marks[1:]):
        for k in range(max(i, 0), min(j, len(nav))):
            t = (k - i) / (j - i)
            way.append(tuple(p + u + (v - u) * t for p, u, v in zip(nav[k], a, b)))
    # Keep readings that are far enough apart to carry a direction.
    clean = [way[0]]
    for k, p in enumerate(way[1:], 1):
        if k in anchor and clean and distance(p, clean[-1]) < 90 and len(clean) > 1 and k - 1 not in anchor:
            clean.pop()
        if k in anchor or distance(p, clean[-1]) > 90:
            clean.append(p)
    return frame, clean


def section(mission, kind, source, frame, points, **extra):
    return {"mission": mission, "kind": kind, "source": source, **extra,
            "points": [frame.degrees(p) for p in points]}


def build(objects):
    by_id = {o["id"]: (o["lat"], o["lon"]) for o in objects}
    out = []

    # Apollo 17, first drive: the readings of this leg were not published.
    frame = Frame(by_id["A17_LM"])
    lon, lat = A17_STATIONS[1]
    stops = [frame.local(*by_id["A17_ALSEP"]), frame.local(lat, lon), frame.local(*by_id["A17_SEP"])]
    # Leave and return beside the module. The crew parked clear of its legs.
    first = [toward((0, 0), stops[0], 9), toward(stops[0], (0, 0), 9), (-60, -210), stops[1],
             toward(stops[2], stops[1], 6), toward((0, 0), stops[2], 9)]
    out.append(section("Apollo 17", "lrv", "stations", frame, line(first, 1.7), eva=1,
                       stations=["LM", "ALSEP", "1", "SEP", "LM"]))
    for seed, row in enumerate(DRIVES):
        frame, way = drive(row, by_id)
        way = [toward((0, 0), way[0], 9), *way, toward((0, 0), way[-1], 9)]
        if row[:2] == ("Apollo 15", 3):  # by way of the experiment package
            package = frame.local(*by_id["A15_ALSEP"])
            way.insert(1, toward(package, (0, 0), 12))
        out.append(section(row[0], "lrv", "navigation", frame, line(way, seed + .4), eva=row[1]))
        after = DRIVES[seed + 1][0] if seed + 1 < len(DRIVES) else None
        if row[0] != after:
            # The last leg: park where the camera could watch the ascent.
            ship = row[0].replace("Apollo ", "A")
            rover = frame.local(*by_id[ship + "_LRV"])
            begin = way[-1]
            a = math.atan2(begin[1], begin[0])
            turn = math.remainder(math.atan2(rover[1], rover[0]) - a, 2 * math.pi)
            around = [(11 * math.cos(a + turn * t), 11 * math.sin(a + turn * t)) for t in (.33, .66)]
            out.append(section(row[0], "lrv", "reconstructed", frame, line(ends([begin, *around, rover], park=3), large=False),
                               eva=row[1], parks=True))
            # On foot: to the experiment package and back, then back from the rover.
            package = frame.local(*by_id[ship + "_ALSEP"])
            for bow, reverse in ((6, False), (-5, True)):
                near, far = toward((0, 0), package, 6), toward(package, (0, 0), 3.5)
                d = distance(near, far)
                mid = ((near[0] + far[0]) / 2 - (far[1] - near[1]) / d * bow,
                       (near[1] + far[1]) / 2 + (far[0] - near[0]) / d * bow)
                way = [far, mid, near] if reverse else [near, mid, far]
                out.append(section(row[0], "boots", "reconstructed", frame, line(way, large=False), eva=1))
            back = [toward(rover, (0, 0), 2.2), toward((0, 0), rover, 6)]
            d = distance(*back)
            mid = tuple((a + b) / 2 for a, b in zip(*back))
            back.insert(1, (mid[0] + (back[1][1] - back[0][1]) / d * 4, mid[1] - (back[1][0] - back[0][0]) / d * 4))
            out.append(section(row[0], "boots", "reconstructed", frame, line(back, large=False), eva=row[1]))

    frame = Frame(by_id["Luna17"])
    way = [(0, 0), (24, -40)]
    for lat, lon, size, side in LUNOKHOD1:
        e, n = frame.local(lat, lon)
        r = size / 2 + 12 if size else 0
        way.append((e + r * math.sin(math.radians(side)), n + r * math.cos(math.radians(side))))
    way.append(frame.local(*by_id["Lunokhod1"]))
    out.append(section("Luna 17", "lunokhod", "reconstructed", frame, line(ends(way, 14, 4), 5.), leaves=True, parks=True))

    frame = Frame(by_id["Luna21"])
    # The table uses the laser-ranging frame. Tie its landing point to LROC.
    way = [frame.local(lat, lon) for lon, lat in LUNOKHOD2]
    shift = way[0]
    way = [(e - shift[0], n - shift[1]) for e, n in way] + [frame.local(*by_id["Lunokhod2"])]
    out.append(section("Luna 21", "lunokhod", "stations", frame, line(ends(way, 14, 4), 2.), leaves=True, parks=True))

    frame = Frame(by_id["ChangE3"])
    # The map and the LROC position of the parked rover differ by 8 m, within
    # the 12.9 m uncertainty. Spread the difference after the first night.
    end = frame.local(*by_id["Yutu1"])
    dx, dy = end[0] - YUTU[-1][0], end[1] - YUTU[-1][1]
    first = 9
    way = [(0, 0)]
    for i, (e, n) in enumerate(YUTU):
        t = max(0, i - first) / (len(YUTU) - 1 - first)
        way.append((e + t * dx, n + t * dy))
    out.append(section("Chang'e 3", "yutu", "chart", frame, line(ends(way, 5, 1.8), large=False), leaves=True, parks=True))

    frame = Frame(by_id["ChangE4"])
    # One spline through both parts, so the wheel marks join without a corner.
    joined = ends([(0, 0), *YUTU2, *YUTU2_LATER], 4.6, 2)
    fine = spline(joined, .3)
    cut = min(range(len(fine)), key=lambda i: distance(fine[i], YUTU2[-1]))
    out.append(section("Chang'e 4", "yutu", "chart", frame, thin(fine[:cut + 1], .012), leaves=True))
    out.append(section("Chang'e 4", "yutu", "reconstructed", frame, thin(fine[cut:], .012), parks=True))

    frame = Frame(by_id["Vikram2"])
    out.append(section("Chandrayaan-3", "pragyan", "reconstructed", frame,
                       line(ends([(0, 0), *PRAGYAN], 3.6, 1), large=False), leaves=True, parks=True))
    return out


def merge(doc):
    """Replace every section except the mapped walks, which keep their order."""
    mapped = [t for t in doc["tracks"] if t["source"] == "mapped"]
    doc["tracks"] = mapped + build(doc["objects"])
    doc["sources"].update(SOURCES)
    return doc


def kilometres(track):
    frame = Frame(track["points"][0])
    return length([frame.local(*p) for p in track["points"]]) / 1000


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--sites", type=Path,
                        default=Path(__file__).resolve().parents[3] / "docs/lunar/sites.json")
    args = parser.parse_args()
    doc = merge(json.loads(args.sites.read_text()))
    # Two rovers have no surveyed position. Stand them at the end of the track.
    extra = args.sites.with_name("extra-sites.json")
    rows = json.loads(extra.read_text())
    for key, mission, kind in (("Yutu2", "Chang'e 4", "yutu"), ("Pragyan", "Chandrayaan-3", "pragyan")):
        row = next(r for r in rows if r["id"] == key)
        row["lat"], row["lon"] = next(t for t in doc["tracks"] if t["mission"] == mission and t.get("parks"))["points"][-1]
        row["kind"] = kind
    extra.write_text(json.dumps(rows, ensure_ascii=False, indent=2) + "\n")
    args.sites.write_text(json.dumps(doc, ensure_ascii=False, separators=(",", ":")) + "\n")
    for t in doc["tracks"]:
        if t["source"] != "mapped":
            print(f'{t["mission"]:14}{t["kind"]:9} {t["source"]:14}{len(t["points"]):6} points {kilometres(t):8.3f} km')


if __name__ == "__main__":
    main()
