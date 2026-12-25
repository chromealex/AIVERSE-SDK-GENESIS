#!/usr/bin/env python3
"""Black holes that have been found -> examples/world/holes.json for the viewer of worlds.

    python3 tools/world/holes.py            writes the file
    python3 tools/world/holes.py --check    the file is the one these numbers give

Every number has a paper behind it (`sources`). What nobody has measured is made from the name, so it is the same on every
machine, and is listed in `drawn`: 'phase' where on its orbit the star stands, 'turn' how the orbit is turned on the sky,
'tilt' its inclination (or that of the disc), 'star' the companion's size and heat (from colour and brightness), 'mass' the companion's mass.
"""
import json, math, pathlib, sys

OUT = pathlib.Path(__file__).resolve().parents[2] / 'examples/world/holes.json'
RAD = math.pi / 180
DR4 = ('Gaia Collaboration, Gaia DR4: black holes in binaries (2026)', 'https://arxiv.org/abs/2612.04279')

# name, source_id, period d, eccentricity, parallax mas, mass, BP-RP, absolute G, companion's mass: table 1 of DR4
GAIA = [
    (4, 6081751760764752640, 1.877802, .031, 1.327, 8.89, .78, 4.00, 1.12), (5, 269409795101728128, 1174, .79, .704, 12.84, 1.66, 6.31, .71),
    (6, 482419939396318208, 2951, .49, 1.251, 9.80, -.08, 5.30, .45), (7, 1107730481491145216, 1821, .19, .472, 14.30, .84, 3.73, 1.11),
    (8, 1857856724589659776, 1828, .48, .656, 11.01, .70, 3.34, 1.31), (9, 1967933059893033472, 1333.3, .64, .380, 10.23, 1.31, 4.66, .92),
    (10, 2047645660063606144, 1820, .15, .439, 8.88, .17, 4.65, .45), (11, 2078568806098099840, 164.13, .66, .876, 7.87, 1.06, 5.42, .94),
    (12, 2898663433685425024, 1790.3, .426, 1.818, 9.40, .67, 3.42, 1.15), (13, 3454703849879783936, 1147, .19, .464, 6.03, 1.36, 4.65, 1.42),
    (14, 4103755493819511168, 1237.0, .21, .555, 9.74, .92, 3.01, 2.03), (15, 4144158418573343744, 2620.7, .490, .369, 37.4, 2.86, .72, .80),
    (16, 4235627310590648832, 925.48, .90, 1.235, 7.59, 1.12, 4.80, .91), (17, 4306674419080509312, 21.6491217, .002, 1.281, 7.82, .94, 3.10, 2.18),
    (18, 4631221011454900864, 1902, .06, .901, 17.23, .88, 4.32, 1.01), (19, 4649839827835173120, 621.99, .04, .821, 7.05, 1.16, 5.76, .86),
    (20, 4794771545020267136, 585.95, .43, .832, 7.82, .96, 5.98, .71), (21, 4967649197068254080, 172.78, .03, 5.019, 10.24, .32, 11.80, .37),
    (22, 5318768172295153664, 104.20, .71, 1.044, 12.14, 1.01, 4.77, .93), (23, 5370984769776187008, 2144, .85, .730, 7.49, 1.14, 6.06, .83),
    (24, 5599968713481553664, 2117, .76, .664, 9.16, .91, 5.12, .86), (25, 5842914917272391424, 1397, .32, .689, 7.37, 1.18, 4.77, .92),
    (26, 6905816175086865792, 1984.4, .340, 3.387, 8.13, 1.16, 6.01, None)]
# Where the paper itself speaks of the star, or its colour says nothing about its heat: radius, K.
STARS = {4: (None, 5750), 6: (.2, 28000), 10: (.2, 28000), 15: (49, 4431)}


# How fast a hole turns, a share of the greatest spin: value, lowest and highest of what is published, how it is known, paper.
# measured: from the gravitational wave itself; estimate: from the light of the gas or the power of the jet, every way of it leans on a model and
# they often disagree, so low and high are the whole spread. No row: nobody has measured it, 0 is taken (assumed) and the page says so.
SPIN = {
    # .90+-.06 by its outflow (Daly et al. 2024); models of the EHT like .5 and .94 best.
    'sgr-a': (.9, .5, .96, 'estimate', 'Daly et al., spin of Sgr A* (2024)', 'https://arxiv.org/abs/2310.12108'),
    # "a ~ .8 ... a lower limit"; earlier ones "span the range of ~.1 to .98".
    'm87': (.8, .1, .98, 'estimate', 'New estimates of the spin of M87* (2025)', 'https://arxiv.org/abs/2505.17035'),
    # Table 3: j .38, and the spread .19 of log F stated for these sources, F=j/(1+sqrt(1-j2)).
    'ngc-4258': (.38, .25, .56, 'estimate', 'Daly, spins of more than 750 active galaxies (2019)', 'https://arxiv.org/abs/1905.11319'),
    # The same table gives 1.00, over the greatest one before it is cut; gas cannot spin a hole up beyond .998 (Thorne 1974).
    'perseus-a': (.998, .9, .998, 'estimate', 'Daly, spins of more than 750 active galaxies (2019)', 'https://arxiv.org/abs/1905.11319'),
    'gw150914': (.68, .63, .73, 'measured', 'GWTC-2.1: GW150914', 'https://gwosc.org/eventapi/html/GWTC-2.1-confident/GW150914/v4/'),
    # .87 with a free colour of the disc, over .9985 with a fixed one, under .1 with a warm skin on the disc.
    'cyg-x-1': (.87, 0, .9985, 'estimate', 'Zdziarski et al., what is the spin of Cyg X-1 (2024)', 'https://arxiv.org/abs/2402.12325'),
    'grs-1915-105': (.863, .6, .995, 'estimate', 'Mills et al., the spin of GRS 1915+105 revisited (2024)', 'https://arxiv.org/abs/2101.11655'),
    # Over .92 (99%) by the light its disc throws back, .97+-.02 by its jet (Daly 2019).
    'v404-cyg': (.97, .92, .99, 'estimate', 'Walton et al., V404 Cyg (2017)', 'https://arxiv.org/abs/1609.01293'),
    # .12+-.19 by the heat of its disc, .98+-.07 by its jet (Daly 2019).
    'a0620-00': (.12, 0, .98, 'estimate', 'Gou et al., the spin of A0620-00 (2010)', 'https://arxiv.org/abs/1002.2211')}


def place(source):
    """Right ascension and declination, degrees, of a Gaia source: the first bits of its number are a HEALPix cell of level 12, a minute of arc wide."""
    cell, side = source >> 35, 1 << 12
    face, k = divmod(cell, side * side)
    x = sum((k >> 2 * i & 1) << i for i in range(12))
    y = sum((k >> 2 * i + 1 & 1) << i for i in range(12))
    ring = (face // 4 + 2) * side - x - y - 1
    if ring < side: n, z, shift = ring, 1 - ring * ring / (3 * side * side), 0
    elif ring > 3 * side: n = 4 * side - ring; z, shift = n * n / (3 * side * side) - 1, 0
    else: n, z, shift = side, (2 * side - ring) * 2 / (3 * side), ring - side & 1
    turn = [1, 3, 5, 7, 0, 2, 4, 6, 1, 3, 5, 7][face]
    p = (turn * n + x - y + 1 + shift) // 2
    p = (p - 1) % (4 * n) + 1
    return (p - (shift + 1) * .5) * 90 / n, math.asin(z) / RAD


def drawn(name):
    """As drawn() of world.js: a share 0..1 that belongs to a name."""
    h = 2166136261
    for c in name: h = (h ^ ord(c)) * 16777619 & 0xffffffff
    h = (h ^ h >> 15) * 2246822519 & 0xffffffff
    return (h ^ h >> 13) / 4294967296


def hms(h, m, s): return (h + m / 60 + s / 3600) * 15
def dms(sign, d, m, s): return sign * (d + m / 60 + s / 3600)
def dot(a, b): return sum(x * y for x, y in zip(a, b))
def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
def mix(*terms): return [sum(k * v[i] for k, v in terms) for i in range(3)]


def sky(ra, dec):
    """North, east and away from us at a place of the sky, in axes of the equator."""
    a, d = ra * RAD, dec * RAD
    return ([-math.sin(d) * math.cos(a), -math.sin(d) * math.sin(a), math.cos(d)], [-math.sin(a), math.cos(a), 0],
            [math.cos(d) * math.cos(a), math.cos(d) * math.sin(a), math.sin(d)])


def pole(v): return [round(math.atan2(v[1], v[0]) / RAD % 360, 5), round(math.asin(max(-1, min(1, v[2]))) / RAD, 5), 0, 0]


def still(p):
    """Space::still(): the axes of a body in space that do not turn with it."""
    a, d = p[0] * RAD, p[1] * RAD
    n, up = [-math.sin(a), math.cos(a), 0], [math.cos(d) * math.cos(a), math.cos(d) * math.sin(a), math.sin(d)]
    return n, up, [-x for x in cross(up, n)]


def orbit(ra, dec, tilt, node, low):
    """Of the star round the hole: directions of the pericentre and of the motion there."""
    n, e, away = sky(ra, dec); i, o, w = tilt * RAD, node * RAD, low * RAD
    line, up = mix((math.cos(o), n), (math.sin(o), e)), mix((-math.sin(o) * math.cos(i), n), (math.cos(o) * math.cos(i), e), (math.sin(i), away))
    return mix((math.cos(w), line), (math.sin(w), up)), mix((-math.sin(w), line), (math.cos(w), up))


def axis(ra, dec, tilt, turn):
    """An axis so far from the line to us, its near end towards this position angle."""
    n, e, away = sky(ra, dec)
    return mix((-math.cos(tilt * RAD), away), (math.sin(tilt * RAD) * math.cos(turn * RAD), n), (math.sin(tilt * RAD) * math.sin(turn * RAD), e))


def light(colour, g):
    """Radius and heat of an ordinary star from its colour BP-RP and absolute G; the Sun: .82, 4.66."""
    kelvin = 5040 / (.4929 + .5092 * colour - .0353 * colour * colour)
    return 10 ** (.2 * (4.66 - g)) * (5772 / kelvin) ** 2, kelvin


def binary(id, name, ra, dec, pc, mass, days, e, star, drawn_, sources, tilt=None, node=None, low=None, peri=None, au=None, **more):
    """star: mass, radius, K, its name."""
    ds = list(drawn_)
    if tilt is None: tilt = math.degrees(math.acos(2 * drawn(id + ' tilt') - 1)); ds.append('tilt')
    if node is None: node = 360 * drawn(id + ' node'); ds.append('turn')
    if low is None: low = 360 * drawn(id + ' apsis'); 'turn' in ds or ds.append('turn')
    p, q = orbit(ra, dec, tilt, node, low); up = pole(cross(p, q)); ax = still(up)
    m, r, k, called = star
    if m is None: m = 1; ds.append('mass')
    if au is None: au = ((mass + m) * (days / 365.25) ** 2) ** (1 / 3)
    n = 360 / days
    phase = 360 * drawn(id + ' phase') if peri is None else (2451545 - peri) * n % 360
    if peri is None: ds.append('phase')
    return dict(id=id, name=name, ra=round(ra, 6), dec=round(dec, 6), pc=round(pc, 2), massSun=mass, tilt=round(tilt, 2), pole=up, **more,
                star=dict(id=id + '-star', name=called, massSun=m, radiusSun=round(r, 3), kelvin=round(k), au=round(au, 5), e=e, days=days, phase=round(phase, 4),
                          p=[round(dot(a, p), 8) for a in ax], q=[round(dot(a, q), 8) for a in ax]),
                drawn=sorted(set(ds)), sources=[dict(title=t, url=u) for t, u in sources])


def lone(id, name, ra, dec, pc, mass, tilt, turn, drawn_, sources, **more):
    return dict(id=id, name=name, ra=round(ra, 6), dec=round(dec, 6), pc=pc, massSun=mass, tilt=tilt, pole=pole(axis(ra, dec, tilt, turn)), **more,
                drawn=sorted(drawn_), sources=[dict(title=t, url=u) for t, u in sources])


def said(ru, en): return dict(ru=ru, en=en)


def holes():
    star = said('Звезда-спутник', 'Companion star'); out = []
    # The middle of our Galaxy. S2 goes round it in sixteen years and gave its mass away.
    out.append(binary('sgr-a', said('Стрелец A*', 'Sagittarius A*'), hms(17, 45, 40.0409), dms(-1, 29, 0, 28.118), 8277, 4.297e6, 16.0518 * 365.25, .88466, (14, 7, 25000, said('S2', 'S2')), ['disc', 'gas', 'crowd', 'star'],
        [('GRAVITY Collaboration: mass and distance (2023)', 'https://arxiv.org/abs/2302.02431'), ('Event Horizon Telescope: Sgr A* (2023)', 'https://arxiv.org/abs/2311.08680'), ('S2: orbit', 'https://en.wikipedia.org/wiki/S2_(star)')],
        tilt=133.818, node=227.85, low=66.13, peri=2451544.5 + (2018.37974 - 2000) * 365.25, au=.12540 * 8277, massError=1.3e4, gas='hot', outer=22, crowd=.06, group='giant'))
    # The disc of gas is not in the plane of S2: the ring seen by the telescope is nearly face on.
    s = out[0]; ra, dec = s['ra'], s['dec']; new = pole(axis(ra, dec, 30, 360 * drawn('sgr-a turn'))); a, b = still(s['pole']), still(new)
    for k in 'pq': v = mix(*((s['star'][k][i], a[i]) for i in range(3))); s['star'][k] = [round(dot(x, v), 8) for x in b]
    s['pole'], s['tilt'], s['tiltMost'] = new, 30, 50
    # The jet comes at us; the gas goes round clockwise, so its axis points away.
    ra, dec = hms(12, 30, 49.42338), dms(1, 12, 23, 28.0439); m87 = lone('m87', said('M87*', 'M87*'), ra, dec, 16.8e6, 6.5e9, 17, 288, ['gas', 'crowd'],
        [('Event Horizon Telescope: M87* (2019)', 'https://arxiv.org/abs/1906.11243'), ('Jet of M87', 'https://arxiv.org/abs/2010.11303')], massError=7e8, gas='hot', outer=30, crowd=.03, group='giant')
    m87['pole'] = pole([-x for x in axis(ra, dec, 17, 288)]); out.append(m87)
    out.append(lone('m31', said('M31*, Туманность Андромеды', 'M31*, Andromeda Galaxy'), hms(0, 42, 44.3), dms(1, 41, 16, 9), 765e3, 1.4e8, 50, 360 * drawn('m31 turn'), ['disc', 'gas', 'crowd'],
        [('Bender et al., nucleus of M31 (2005)', 'https://arxiv.org/abs/astro-ph/0509839')], gas='hot', outer=16, crowd=.06, group='giant'))
    out.append(lone('cen-a', said('Центавр A*', 'Centaurus A*'), hms(13, 25, 27.615), dms(-1, 43, 1, 8.806), 3.8e6, 5.5e7, 45, 360 * drawn('cen-a turn'), ['disc', 'gas', 'crowd'],
        [('Cappellari et al., Centaurus A (2009)', 'https://arxiv.org/abs/0812.1000')], massError=3e7, gas='hot', outer=26, crowd=.04, group='giant'))
    out.append(lone('ngc-4258', said('NGC 4258*', 'NGC 4258*'), hms(12, 18, 57.5), dms(1, 47, 18, 14), 7.576e6, 3.98e7, 87.05, 88.43 - 90, ['gas', 'crowd'],
        [('Reid, Pesce, Riess: NGC 4258 (2019)', 'https://arxiv.org/abs/1908.05625')], massError=4e5, gas='hot', outer=24, crowd=.04, group='giant'))
    # The light has been on its way for 10.8 billion years; the place is where it stands now.
    out.append(lone('ton-618', said('TON 618', 'TON 618'), hms(12, 28, 24.9), dms(1, 31, 28, 38), 5.58e9, 4.07e10, 30, 360 * drawn('ton-618 turn'), ['disc', 'gas', 'crowd'],
        [('Ge et al., mass from C IV (2019)', 'https://arxiv.org/abs/1903.08830')], massMost=6.6e10, gas='thin', watts=4e40, outer=600, crowd=.02, group='quasar', quasar={}))
    # The first quasar whose distance became known, the brightest on the sky. Mass and tilt from the clouds round the hole, seen by GRAVITY; its near side goes with the
    # jet, whose way on the sky, length and tilt are measured (Meyer et al.). The places of the knots along it are near those of the pictures of Hubble, no more.
    # Kiloparsecs are across the sky, 2.7 a second of arc. Redshift .158339, the place is where it stands now.
    out.append(lone('3c-273', said('3C 273', '3C 273'), hms(12, 29, 6.6997), dms(1, 2, 3, 8.598), 6.47e8, 2.6e8, 12, 222, ['gas', 'knots'],
        [('GRAVITY Collaboration, clouds round the hole (2018)', 'https://arxiv.org/abs/1811.11195'), ('Meyer et al., the large jet (2016)', 'https://arxiv.org/abs/1601.03687'), ('Punsly, Kharb, light and power (2016)', 'https://arxiv.org/abs/1610.00658')],
        massError=1.1e8, gas='thin', watts=8.9e39, outer=1500, crowd=.02, group='quasar', quasar={'jet': {'turn': 222, 'tilt': 6, 'fromKpc': 32, 'toKpc': 62, 'knotsKpc': [34.5, 38.5, 42, 45.5, 48.5, 52, 55.5, 59]}}))
    # The middle of the Perseus cluster of galaxies. Its tilt is that of the gas fifty parsecs out, that of the hot cloud at the hole is not known;
    # the jet that comes at us goes south, across the disc. Farther than its angular size says by 1 + z.
    out.append(lone('perseus-a', said('NGC 1275*, скопление Персея', 'NGC 1275*, Perseus Cluster'), hms(3, 19, 48.1601), dms(1, 41, 30, 42.103), 77.5e6, 8e8, 45, 158, ['disc', 'gas', 'crowd'],
        [('Scharwächter et al., mass from the disc of gas (2013)', 'https://arxiv.org/abs/1211.6750'), ('Paraschos et al., jet and distance (2022)', 'https://arxiv.org/abs/2205.10281')], massError=2e8, massMost=1.5e9, gas='hot', outer=26, crowd=.04, group='giant'))
    # Born on 14 September 2015 as seen from here. Its place is known only as an arc of 600 square degrees in the southern sky: it stands at the likeliest of
    # the points of the arc in the second source. Which galaxy it is in nobody knows, so the sky around it is drawn.
    out.append(lone('gw150914', said('GW150914, первое слияние', 'GW150914, first merger'), 83.98, -72.85, 4.27e8, 61.5, 90, 0, ['place', 'crowd'],
        [('GWTC-2.1: mass and distance', 'https://gwosc.org/eventapi/html/GWTC-2.1-confident/GW150914/v4/'), ('Connaughton et al., arc on the sky (2016)', 'https://arxiv.org/abs/1602.03920'), ('LIGO: properties of the merger (2016)', 'https://arxiv.org/abs/1602.03840')],
        massError=3.4, gas='none', crowd=.06, group='born'))
    # Holes that drink from their star.
    out.append(binary('cyg-x-1', said('Лебедь X-1', 'Cygnus X-1'), hms(19, 58, 21.67574), dms(1, 35, 12, 5.7845), 2220, 21.2, 5.599829, .0189, (40.6, 22.3, 31100, star), ['gas'],
        [('Miller-Jones et al. (2021)', 'https://arxiv.org/abs/2102.09091')], tilt=27.5, au=.244, massError=2.2, gas='thin', watts=2e30, outer=3e4, group='fed'))
    out.append(binary('grs-1915-105', said('GRS 1915+105', 'GRS 1915+105'), hms(19, 15, 11.6), dms(1, 10, 56, 44), 9400, 12.4, 33.85, 0, (.5, 17, 4800, star), ['gas', 'star'],
        [('Reid et al. (2014)', 'https://arxiv.org/abs/1409.2453'), ('Reid, Miller-Jones (2023)', 'https://arxiv.org/abs/2309.15027')], tilt=60, massError=2, gas='thin', watts=5e31, outer=1e5, group='fed'))
    out.append(binary('v404-cyg', said('V404 Лебедя', 'V404 Cygni'), hms(20, 24, 3.82), dms(1, 33, 52, 2), 2390, 9.0, 6.47129, 0, (.7, 6.0, 4800, star), [],
        [('Khargharia et al. (2010)', 'https://arxiv.org/abs/1004.5358'), ('Miller-Jones et al. (2009)', 'https://arxiv.org/abs/0910.5253')], tilt=67, massError=.6, gas='none', group='fed'))
    out.append(binary('a0620-00', said('A0620-00', 'A0620-00'), hms(6, 22, 44.542), dms(-1, 0, 20, 44.29), 1060, 6.6, 7.7523 / 24, 0, (.4, .67, 5000, star), ['star'],
        [('Cantrell et al. (2010)', 'https://arxiv.org/abs/1001.0261')], tilt=51, massError=.25, gas='none', group='fed'))
    # Quiet ones: only the sway of the star gives them away.
    old = said
    out.append(binary('gaia-bh1', old('Gaia BH1', 'Gaia BH1'), hms(17, 28, 41.0966), dms(-1, 0, 34, 51.52), 478, 9.62, 185.387, .4323, (.93, .99, 5850, star), [], [('El-Badry et al. (2023)', 'https://arxiv.org/abs/2209.06833'), DR4], tilt=126.8, au=1.40, massError=.18, gas='none', group='quiet'))
    out.append(binary('gaia-bh2', old('Gaia BH2', 'Gaia BH2'), hms(13, 50, 16.748), dms(-1, 59, 14, 20.33), 1160, 8.94, 1276.7, .5176, (1.17, 8.55, 4604, star), [], [('El-Badry et al. (2023)', 'https://arxiv.org/abs/2302.07880'), DR4], tilt=34.87, au=4.96, massError=.34, gas='none', group='quiet'))
    out.append(binary('gaia-bh3', old('Gaia BH3', 'Gaia BH3'), hms(19, 39, 18.71), dms(1, 14, 55, 54), 590.6, 32.7, 11.57 * 365.25, .728, (.76, 4.936, 5212, star), [], [('Gaia Collaboration, Panuzzo et al. (2024)', 'https://arxiv.org/abs/2404.10486'), DR4], tilt=110.6, au=16.55, massError=.82, gas='none', group='quiet'))
    for n, source, days, e, mas, mass, colour, g, m in GAIA:
        r, k = light(colour, g); known = STARS.get(n, (None, None)); r, k = known[0] or r, known[1] or k
        ra, dec = place(source)
        out.append(binary(f'gaia-bh{n}', old(f'Gaia BH{n}', f'Gaia BH{n}'), ra, dec, 1000 / mas, mass, days, e, (m, r, k, star), ['star'], [DR4], gas='none', group='quiet', gaia=str(source)))
    for q in out:
        a, low, high, kind, title, url = SPIN.get(q['id'], (0, 0, 0, 'assumed', '', ''))
        q['spin'] = dict(a=a, low=low, high=high, kind=kind) if url else dict(a=a, kind=kind)
        if url and all(s['url'] != url for s in q['sources']): q['sources'].append(dict(title=title, url=url))
    return out


def check(all):
    # The number of a source gives its place to a minute of arc: tried on three whose places are published.
    for id, source in (('gaia-bh1', 4373465352415301632), ('gaia-bh2', 5870569352746779008), ('gaia-bh3', 4318465066420528000)):
        q = next(q for q in all if q['id'] == id); ra, dec = place(source)
        assert math.hypot((ra - q['ra']) * math.cos(dec * RAD), dec - q['dec']) < 1.2 / 60, (id, ra, dec, q['ra'], q['dec'])
    assert len({q['id'] for q in all}) == len(all) == 39
    assert set(SPIN) <= {q['id'] for q in all}
    for q in all:
        t = q['spin']; assert 0 <= t.get('low', 0) <= t['a'] <= t.get('high', 0) < 1, q['id']
        s = q.get('star')
        if not s: continue
        assert abs(dot(s['p'], s['q'])) < 1e-6 and abs(dot(s['p'], s['p']) - 1) < 1e-6, q['id']
        if q['id'] != 'sgr-a': assert abs(s['p'][1]) < 1e-5 and s['p'][2] * s['q'][0] - s['p'][0] * s['q'][2] > .999, q['id']      # round the pole
        third = s['au'] ** 3 / (s['days'] / 365.25) ** 2 / (q['massSun'] + (s['massSun'] if q['massSun'] < 1e6 else 0))
        assert .9 < third < 1.1, (q['id'], third)
        assert s['au'] * (1 - s['e']) * 215 > s['radiusSun'], q['id']


if __name__ == '__main__':
    all = holes(); check(all)
    text = '{"source": "tools/world/holes.py", "retrieved": "2026-12-22", "holes": [\n' + ',\n'.join(json.dumps(q, ensure_ascii=False) for q in all) + '\n]}\n'
    if '--check' in sys.argv: sys.exit(0 if OUT.read_text(encoding='utf-8') == text else 'examples/world/holes.json is not what tools/world/holes.py gives')
    OUT.write_text(text, encoding='utf-8'); print(len(all), 'holes')
