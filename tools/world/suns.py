#!/usr/bin/env python3
"""Stars unlike the Sun -> examples/world/suns.json for the viewer of worlds.

    python3 tools/world/suns.py            writes the file
    python3 tools/world/suns.py --check    the file is the one these numbers give

Every number has a paper behind it (`sources`). What nobody has measured is listed in `drawn`: 'radius', 'heat', 'mass', 'phase' where on its
orbit a star stands, 'turn' how the orbit is turned on the sky, 'tilt' its inclination, 'axis' of the turning, 'disc' the size and the heat of
the disc of gas, 'clouds' where the clouds of a brown dwarf lie. A system is a list of bodies; the first one stands in the middle, `parent` of
the others is a number in the list. A body with `gas` is a planet: `status` 'candidate' is one that nobody has confirmed. `guests`: whole systems of
the catalogue (systems.json, the page) that go round star `parent` of this one, and their orbit: the nested dolls of docs/odd-stars.md. `odd`: what the layers of the scene are told, see Odd.h and docs/odd-stars.md. Orbits are those of holes.py.
"""
import json, math, pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from holes import RAD, axis, cross, dms, dot, drawn, hms, orbit, pole, said, still

OUT = pathlib.Path(__file__).resolve().parents[2] / 'examples/world/suns.json'
AU, SUN, JUP = 149597870700., 695700e3, 9.5459e-4        # m, m, mass of Jupiter in Suns
NOW = 2461397.5                                          # December 2026
year = lambda y: 2451544.5 + (y - 2000) * 365.25


def star(id, name, mass, radius, kelvin, **more):
    return dict(id=id, name=name, parent=-1, massSun=round(mass, 5), radiusSun=radius, kelvin=kelvin, **more)


def system(first, ra, dec, pc, group, sources, up=None, made=()):
    """up: the axis the first star turns about; None: that of its first companion's orbit, or made up."""
    d = set(made); first['pole'] = up
    return dict(id=first['id'], name=first['name'], ra=round(ra, 6), dec=round(dec, 6), pc=pc, group=group, bodies=[first], drawn=d, sources=[dict(title=t, url=u) for t, u in sources])


def weight(q, i):
    """Star i of q with all that goes round it, Suns."""
    return q['bodies'][i].get('massSun', 0) + sum(weight(q, k) for k, b in enumerate(q['bodies']) if b['parent'] == i)


def apart(q, body, ra, dec, pc):
    """A star that people name together with those of q, but nobody has shown that they are bound: at its own measured place, without an orbit."""
    body.update(ra=round(ra, 6), dec=round(dec, 6), pc=pc, pole=None); q['bodies'].append(body); return q


def mate(q, body, days=None, au=None, e=0, tilt=None, node=None, low=None, peri=None, parent=0, faces=False, own=0):
    """What goes round star `parent` of q and all that goes round it already: the inner orbits first. low, peri: of the thing itself; own: the mass it brings along."""
    ra, dec, id = q['bodies'][parent].get('ra', q['ra']), q['bodies'][parent].get('dec', q['dec']), body['id']
    guess = set(body.get('drawn', [])) if q['group'] == 'multiple' else q['drawn']      # where some orbits are measured and some are not, each star says it for itself
    if days is None and q['group'] == 'multiple': guess.add('orbit')
    if tilt is None: tilt = math.degrees(math.acos(1 - 2 * drawn(id + ' tilt'))); guess.add('tilt')
    if node is None: node = 360 * drawn(id + ' node'); guess.add('turn')
    if low is None: low = 360 * drawn(id + ' apsis')
    p, v = orbit(ra, dec, tilt, node, low); host = q['bodies'][parent]
    if host['pole'] is None: host['pole'] = pole(cross(p, v))
    heavy = weight(q, parent) + body['massSun'] + own
    if days is None: days = 365.25 * (au ** 3 / heavy) ** .5
    if au is None: au = (heavy * (days / 365.25) ** 2) ** (1 / 3)
    if peri is None: phase = 360 * drawn(id + ' phase'); guess.add('phase')
    else: phase = (2451545 - peri) * 360 / days % 360
    ax = still(host['pole']); body.update(parent=parent, pole=[*pole(cross(p, v))[:2], 0, 0], faces=faces, au=round(au, 8), e=e, days=days, tilt=round(tilt, 2), phase=round(phase, 4), p=[round(dot(a, p), 8) for a in ax], q=[round(dot(a, v), 8) for a in ax])
    if q['group'] == 'multiple' and guess: body['drawn'] = sorted(guess)
    q['bodies'].append(body); return q


def ellipse(q, r, v, mass):
    """The orbit of something round the first star of q from where it is, au, and how it moves, au a year, axes of space: a, e, days, p, q, phase."""
    pull = 4 * math.pi ** 2 * mass; far = math.sqrt(dot(r, r)); a = 1 / (2 / far - dot(v, v) / pull); rv = dot(r, v)
    low = [((dot(v, v) - pull / far) * x - rv * y) / pull for x, y in zip(r, v)]; e = math.sqrt(dot(low, low)); p = [x / e for x in low]
    up = cross(r, v); up = [x / math.sqrt(dot(up, up)) for x in up]; ahead = cross(up, p); days = 365.25 * math.sqrt(a ** 3 / mass)
    deep = math.atan2(dot(r, ahead) / math.sqrt(1 - e * e), dot(r, p) + a * e); ax = still(q['bodies'][0]['pole'])
    now = (deep - e * math.sin(deep)) / math.pi * 180
    return dict(au=round(a, 3), e=round(e, 6), days=round(days, 1), phase=round((now - (NOW - 2451545) * 360 / days) % 360, 6), p=[round(dot(x, p), 8) for x in ax], q=[round(dot(x, ahead), 8) for x in ax])


# From the axes of the Galaxy (towards its middle, along its turning, its north) to those of the equator: the Hipparcos catalogue, volume 1, 1.5.11.
GALAXY = ((-.0548755604, -.8734370902, -.4838350155), (.4941094279, -.4448296300, .7469822445), (-.8676661490, -.1980763734, .4559837762))
equator = lambda v: [sum(k * row[i] for k, row in zip(v, GALAXY)) for i in range(3)]


def candidate(q, id, name, parent, massEarth, radiusEarth, kelvin, au, e, lean):
    """A planet of gas that nobody has confirmed. lean: degrees between its orbit and that of the first two stars."""
    host = q['bodies'][parent]; days = 365.25 * math.sqrt(au ** 3 / host['massSun']); n, up, z = still(host['pole']); w, o = (2 * math.pi * drawn(id + k) for k in (' node', ' apsis')); i = math.radians(lean)
    line, side = [math.cos(w), 0, math.sin(w)], [-math.sin(w) * math.cos(i), math.sin(i), math.cos(w) * math.cos(i)]; along = lambda k, m: [round(k * x + m * y, 8) for x, y in zip(line, side)]
    q['bodies'].append(dict(id=id, name=name, parent=parent, status='candidate', drawn=['mass', 'phase', 'radius', 'turn'], radiusEarth=radiusEarth, kelvin=kelvin, au=au, e=e, days=round(days, 2), phase=round(360 * drawn(id + ' phase'), 3), p=along(math.cos(o), math.sin(o)), q=along(-math.sin(o), math.cos(o)),
                            pole=[*host['pole'][:2], 0, 0], gas=dict(massEarth=massEarth, gravityG=round(massEarth / radiusEarth ** 2, 3), fluxEarth=round(host['radiusSun'] ** 2 * (host['kelvin'] / 5772) ** 4 / au ** 2, 3), teqK=kelvin, locked=False, hours=None, estimated=['radius', 'mass'])))
    return q


def done(q):
    for b in q['bodies']:
        if b.get('gas'): continue
        if b['pole'] is None: b['pole'] = pole(axis(q['ra'], q['dec'], math.degrees(math.acos(1 - 2 * drawn(b['id'] + ' tilt'))), 360 * drawn(b['id'] + ' turn'))); q['drawn'].add('axis')
        if b.get('turnHours') and not b.get('faces') and not (b.get('odd') or {}).get('faceTurn'): b['pole'] = [*b['pole'][:2], 0, round(360 / (b['turnHours'] / 24), 4)]
    q['drawn'] = sorted(q['drawn']); return q


def whole(q):
    """The first look at a close pair shows both stars."""
    a, b = q['bodies'][:2]; a['fit'] = round(1.3 * b['au'] * AU / (a['radiusSun'] * SUN), 2); return q


def pair(q, disc=0, **more):
    """The first star of q gains the gas of the second. disc: outer radius, Suns."""
    a, b = q['bodies'][:2]; apart = b['au'] * AU; feed = {k: v for k, v in more.items()}
    if disc: feed['disc'] = round(disc * SUN); q['drawn'].add('disc')
    a['odd'] = {**a.get('odd', {}), 'mate': 1, 'wide': round(apart * 1.15), 'pair': feed}
    b['odd'] = {**b.get('odd', {}), 'mate': 0, 'drop': True}; b['faces'] = True; return whole(q)


def suns():
    out = []; add = lambda q: out.append(done(q))
    wiki = lambda t: (t, 'https://en.wikipedia.org/wiki/' + t.replace(' ', '_'))
    # Sun-like stars close by. The nearest system of all, a doll in a doll: two stars, round both of them Proxima, round Proxima its planets.
    q = system(star('alpha-centauri-a', said('Альфа Центавра A', 'Alpha Centauri A'), 1.0788, 1.2175, 5795, turnHours=381.6), hms(14, 39, 36.49400), dms(-1, 60, 50, 2.3737), 1.3319, 'multiple', [
        ('Akeson et al.: orbit, masses, sizes and distance (2021)', 'https://arxiv.org/abs/2104.10086'), ('Kervella et al.: Proxima’s orbit around Alpha Centauri (2017)', 'https://arxiv.org/abs/1611.03495'),
        ('Beichman et al.: a candidate planet at Alpha Centauri A (2025)', 'https://arxiv.org/abs/2508.03814'), ('How fast Alpha Centauri A turns (2026)', 'https://arxiv.org/abs/2605.24288'), ('DeWarf et al.: how fast Alpha Centauri B turns (2010)', 'https://arxiv.org/abs/1009.1652')])
    mate(q, star('alpha-centauri-b', said('Альфа Центавра B', 'Alpha Centauri B'), .9092, .8591, 5231, turnHours=868.8), days=79.762 * 365.25, e=.51947, tilt=79.2430, node=205.073, low=231.519, peri=year(1955.564))
    candidate(q, 'alpha-centauri-s1', said('Кандидат S1', 'Candidate S1'), 0, 120, 11.8, 225, 1.66, .37, 54)
    q['guests'] = [dict(id='proxima-cen', parent=0, **ellipse(q, [x * 206264.806 for x in equator((-.05622, -.00198, -.02785))], [x / 4.740470 for x in equator((-.099, .173, .187))], 2.1651))]      # table B.1 of Kervella et al., their masses
    add(q)
    # Stars that go round one another, near and known: those with a doll in a doll first.
    q = system(star('procyon', said('Процион', 'Procyon'), 1.478, 2.043, 6582, turnHours=552), hms(7, 39, 18.1195), dms(1, 5, 13, 29.955), 3.51, 'multiple', [('Bond et al.: orbit and masses with Hubble (2015)', 'https://arxiv.org/abs/1510.00485'), wiki('Procyon')])
    add(mate(q, star('procyon-b', said('Процион B', 'Procyon B'), .592, .01232, 7740), days=40.84 * 365.25, e=.39785, tilt=31.408, node=100.683, low=89.23, peri=year(1968.076)))
    q = system(star('61-cygni-a', said('61 Лебедя A', '61 Cygni A'), .6771, .667, 4398, turnHours=853), hms(21, 6, 53.9396), dms(1, 38, 44, 57.902), 3.4965, 'multiple', [('Kervella et al.: the sizes of both stars (2008)', 'https://arxiv.org/abs/0806.4049'), wiki('61 Cygni')])
    add(mate(q, star('61-cygni-b', said('61 Лебедя B', '61 Cygni B'), .6289, .594, 4174, turnHours=829), days=707.1 * 365.25, e=.4424, tilt=52.99, node=355.73, low=330.61, peri=2596496))
    q = system(star('capella', said('Капелла Aa', 'Capella Aa'), 2.5687, 11.98, 4970, turnHours=2496, part='A'), hms(5, 16, 41.36), dms(1, 45, 59, 52.8), 13.159, 'multiple', [('Torres et al.: orbit, masses, sizes (2015)', 'https://arxiv.org/abs/1505.07461'), wiki('Capella')])
    mate(q, star('capella-ab', said('Капелла Ab', 'Capella Ab'), 2.4828, 8.83, 5730, turnHours=204), days=104.02128, e=.00089, tilt=137.156, node=40.522, low=162.6, peri=2448147.6)
    mate(q, star('capella-h', said('Капелла H', 'Capella H'), .57, .54, 3700), au=10000, own=.53); mate(q, star('capella-l', said('Капелла L', 'Capella L'), .53, .5, 3600, drawn=['heat', 'radius']), days=300 * 365.25, e=.75, tilt=52, parent=2); add(q)
    q = system(star('castor', said('Кастор Aa', 'Castor Aa'), 2.371, 2.089, 10286, part='A'), hms(7, 34, 35.863), dms(1, 31, 53, 17.79), 15.0703, 'multiple', [('Torres et al.: the six stars of Castor weighed (2022)', 'https://arxiv.org/abs/2210.16322'), wiki('Castor (star)')])
    cool = dict(drawn=['heat', 'radius'])
    mate(q, star('castor-ab', said('Кастор Ab', 'Castor Ab'), .3859, .38, 3450, **cool), days=9.2127496, e=.48769, tilt=35, node=95.1, low=84.968, peri=2455817.7868)
    mate(q, star('castor-ba', said('Кастор Ba', 'Castor Ba'), 1.789, 1.648, 8842, part='B'), days=459.1 * 365.25, e=.3382, tilt=115.107, node=41.304, low=251.84, peri=year(1959.59), own=.3865)
    mate(q, star('castor-bb', said('Кастор Bb', 'Castor Bb'), .3865, .38, 3450, **cool), days=2.92835083, tilt=110.5, node=106.47, low=180, peri=2456705.4942, parent=2)
    mate(q, star('castor-ca', said('Кастор Ca', 'Castor Ca'), .5992, .6191, 3820, turnHours=19.543, part='C'), au=1100, own=.5992)
    mate(q, star('castor-cb', said('Кастор Cb', 'Castor Cb'), .5992, .6191, 3820, turnHours=19.543), days=.814282, tilt=86.29, parent=4); add(q)
    q = system(star('mizar', said('Мицар Aa', 'Mizar Aa'), 2.2224, 2.4, 9000, part='A'), hms(13, 23, 55.54), dms(1, 54, 55, 31.27), 25.4, 'multiple', [('Mamajek et al.: is Alcor bound to Mizar? (2010)', 'https://arxiv.org/abs/0911.5028'), wiki('Mizar')])
    mate(q, star('mizar-ab', said('Мицар Ab', 'Mizar Ab'), 2.2381, 2.4, 9000), days=20.5386, e=.5415, tilt=60.5, node=106, low=105.27, peri=2454536.9904)
    mate(q, star('mizar-ba', said('Мицар Ba', 'Mizar Ba'), 1.85, 1.8, 8280, part='B'), au=480, own=.25); mate(q, star('mizar-bb', said('Мицар Bb', 'Mizar Bb'), .25, .26, 3300, **cool), days=175.06, e=.56, low=353.1, peri=2458175.9, parent=2)
    apart(q, star('alcor', said('Алькор A', 'Alcor A'), 1.8, 1.85, 8030, drawn=['radius']), *(hms(13, 25, 13.54), dms(1, 54, 59, 16.65)), 25.06); mate(q, star('alcor-b', said('Алькор B', 'Alcor B'), .3, .3, 3437, drawn=['radius']), au=27.8, parent=4); add(q)
    q = system(star('epsilon-lyrae', said('Эпсилон Лиры A', 'Epsilon Lyrae A'), 2.03, 2.78, 7943), hms(18, 44, 20.35), dms(1, 39, 40, 12.45), 49, 'multiple', [('WDS 18443+3940: the orbit of A and B', 'https://www.stelledoppie.it/index2.php?iddoppia=76721'), ('The orbit of C and D', 'https://alcyone.de/SIT/mainstars/SIT000596.htm'), wiki('Epsilon Lyrae')])
    mate(q, star('epsilon-lyrae-b', said('Эпсилон Лиры B', 'Epsilon Lyrae B'), 1.61, 1.6, 7047, drawn=['radius']), days=1725 * 365.25, e=.243, tilt=118.6, node=198, low=198, peri=year(190))
    mate(q, star('epsilon-lyrae-c', said('Эпсилон Лиры C', 'Epsilon Lyrae C'), 2.11, 2.08, 7816), au=10500, own=2.15)
    mate(q, star('epsilon-lyrae-d', said('Эпсилон Лиры D', 'Epsilon Lyrae D'), 2.15, 2.04, 7852), days=585 * 365.25, e=.49, tilt=120.5, node=17.4, low=267, peri=year(1644.5), parent=2); add(q)      # low: from where D stands now
    q = system(star('albireo', said('Альбирео Aa', 'Albireo Aa'), 5.2, 58.69, 4358), hms(19, 30, 43.286), dms(1, 27, 57, 34.84), 111.9, 'multiple', [('Drimmel et al.: a celestial matryoshka (2021)', 'https://arxiv.org/abs/2012.01277'), ('Bastian and Anton: the nature of Albireo AB (2018)', 'https://www.aanda.org/10.1051/0004-6361/201834351'), wiki('Albireo')])
    mate(q, star('albireo-ac', said('Альбирео Ac', 'Albireo Ac'), 2.7, 3, 10000), days=121.65 * 365.25, e=.2, tilt=156.15, node=84.43, low=54.72, peri=year(2026.36))
    add(apart(q, star('albireo-b', said('Альбирео B', 'Albireo B'), 3.7, 2.59, 13200), hms(19, 30, 45.3962), dms(1, 27, 57, 54.989), 121.3))
    # Heavy ones: these end in explosions.
    q = system(star('spica', said('Спика A', 'Spica A'), 10, 7.47, 25300, turnHours=45.6), hms(13, 25, 11.579), dms(-1, 11, 9, 40.75), 77, 'multiple', [('Harrington et al.: the orbit of Spica (2016)', 'https://doi.org/10.1051/0004-6361/201526507'), wiki('Spica')])
    add(whole(mate(q, star('spica-b', said('Спика B', 'Spica B'), 6.4, 3.74, 20900), days=4.0145, e=.108, tilt=63.1, low=232, peri=2454189.4)))
    q = system(star('mintaka', said('Минтака Aa1', 'Mintaka Aa1'), 17.8, 13.12, 31385), hms(5, 32, .4), dms(-1, 0, 17, 56.74), 382, 'multiple', [('Oplištilová et al.: three stars of Mintaka weighed (2023)', 'https://arxiv.org/abs/2301.10290')])
    mate(q, star('mintaka-aa2', said('Минтака Aa2', 'Mintaka Aa2'), 8.52, 4.17, 24515), days=5.732436, e=.081); add(whole(mate(q, star('mintaka-ab', said('Минтака Ab', 'Mintaka Ab'), 8.79, 12.05, 27906), days=55453, e=.565)))
    q = system(star('wr-20a', said('WR 20a A', 'WR 20a A'), 82.2, 14.1, 43000), hms(10, 23, 58.002), dms(-1, 57, 45, 48.99), 6300, 'multiple', [('Antokhin and Antokhina: the light of WR 20a (2025)', 'https://arxiv.org/abs/2510.16902')])
    add(whole(mate(q, star('wr-20a-b', said('WR 20a B', 'WR 20a B'), 81.4, 14, 41840), days=3.68475, tilt=74.9)))
    # Red supergiants and giants.
    q = system(star('betelgeuse', said('Бетельгейзе', 'Betelgeuse'), 17.5, 764, 3600, odd=dict(kind='supergiant', cells=10, lump=.035, mist=.035, turnover=400)), hms(5, 55, 10.3053), dms(1, 7, 24, 25.43), 168, 'super', [
        ('Joyce et al.: size, mass and distance (2020)', 'https://arxiv.org/abs/2006.09837'), ('MacLeod et al.: the companion (2024)', 'https://arxiv.org/abs/2409.11332'), ('Betelgeuse’s wake (2026)', 'https://arxiv.org/abs/2601.00470')])
    add(mate(q, star('siwarha', said('Сиварха, спутник Бетельгейзе', 'Siwarha, companion of Betelgeuse'), .6, 2, 12000, drawn=['radius', 'heat']), days=2109, tilt=98, node=60, low=270, peri=year(2023.12)))
    q = system(star('antares', said('Антарес', 'Antares'), 15, 680, 3660, odd=dict(kind='supergiant', cells=11, lump=.04, mist=.04, turnover=400)), hms(16, 29, 24.46), dms(-1, 26, 25, 55.2), 170, 'super', [
        ('Ohnaka et al.: size and heat (2013)', 'https://arxiv.org/abs/1304.4800'), wiki('Antares')])
    add(mate(q, star('antares-b', said('Антарес B', 'Antares B'), 6.7, 4.8, 18200), au=529, tilt=88, node=277, low=0, peri=NOW)); out[-1]['drawn'] = sorted({*out[-1]['drawn'], 'phase', 'tilt'})
    add(system(star('r-doradus', said('R Золотой Рыбы', 'R Doradus'), .85, 298, 2710, odd=dict(kind='supergiant', cells=16, lump=.03, mist=.045, turnover=33)), hms(4, 36, 45.59), dms(-1, 62, 4, 37.8), 55, 'super', [
        ('Vlemmings et al.: a month of boiling cells (2024)', 'https://arxiv.org/abs/2409.06785')]))
    q = system(star('mira', said('Мира', 'Mira'), 1.0, 370, 3000, odd=dict(kind='supergiant', cells=9, lump=.05, mist=.055, turnover=150, pulse=.09, period=332)), hms(2, 19, 20.79), dms(-1, 2, 58, 39.5), 92, 'super', [
        ('Vlemmings et al.: Mira with ALMA (2015)', 'https://arxiv.org/abs/1503.07647'), wiki('Mira')])
    add(mate(q, star('mira-b', said('Мира B', 'Mira B'), .5, .0175, 14000), days=276.5 * 365.25, e=.665, tilt=126.6, node=149.9, low=212.6, peri=year(2076.54)))
    # Hot giants and stars that spin so fast that they are flat.
    add(system(star('rigel', said('Ригель', 'Rigel'), 21, 74.1, 12100), hms(5, 14, 32.27210), dms(-1, 8, 12, 5.8981), 264, 'blue', [wiki('Rigel')]))
    ra, dec = hms(1, 37, 42.85), dms(-1, 57, 14, 12.3)
    add(system(star('achernar', said('Ахернар', 'Achernar'), 6.1, 8.14, 15000, polarSun=6.78, equatorSun=9.16, poleK=17124, equatorK=12673, turnHours=37.25, odd=dict(spin=37.25 * 3600)), ra, dec, 42.75, 'blue', [
        ('Domiciano de Souza et al.: the flattest star (2014)', 'https://doi.org/10.1051/0004-6361/201424144'), ('Dalla Vedova et al.: a picture of Achernar (2017)', 'https://arxiv.org/abs/1703.02839')], up=pole(axis(ra, dec, 60.6, 216.9))))
    ra, dec = hms(18, 36, 56.33635), dms(1, 38, 47, 1.2802)
    add(system(star('vega', said('Вега', 'Vega'), 2.15, 2.62, 9600, polarSun=2.418, equatorSun=2.726, poleK=10070, equatorK=8910, turnHours=17.04, odd=dict(spin=17.04 * 3600)), ra, dec, 7.68, 'blue', [
        ('Monnier et al.: size, heat, turning (2012)', 'https://arxiv.org/abs/1211.6055')], up=pole(axis(ra, dec, 6.2, 302))))
    add(system(star('r136a1', said('R136a1, самая массивная', 'R136a1, the most massive'), 291, 42.7, 46000), hms(5, 38, 42.39), dms(-1, 69, 6, 2.9), 49970, 'blue', [wiki('R136a1')])); out[-1]['galaxy'] = 'lmc'      # key of galaxies.json: a star beyond ours
    # White dwarfs.
    q = system(star('sirius', said('Сириус', 'Sirius'), 2.063, 1.7144, 9845), hms(6, 45, 8.917), dms(-1, 16, 42, 58.02), 2.639, 'white', [('Bond et al.: orbit and masses with Hubble (2017)', 'https://arxiv.org/abs/1703.10625')])
    add(mate(q, star('sirius-b', said('Сириус B', 'Sirius B'), 1.018, .008098, 25369), days=50.1284 * 365.25, e=.59142, tilt=136.336, node=45.4, low=149.161, peri=year(1994.5715)))
    add(system(star('ztf-j2033', said('Янус, белый карлик с двумя лицами', 'Janus, the two-faced white dwarf'), 1.24, .00489, 35800, turnHours=14.97 / 60, odd=dict(face=.22, faceTurn=898.2)), hms(20, 33, 49.8), dms(1, 32, 29, 1.1), 408, 'white', [
        ('Caiazzo et al.: hydrogen on one side, helium on the other (2023)', 'https://arxiv.org/abs/2308.07430')]))
    add(system(star('ztf-j1901', said('ZTF J1901+1458, размером с Луну', 'ZTF J1901+1458, the size of the Moon'), 1.31, .00378, 28015, turnHours=416.24 / 3600, gauss=7.21e8, odd=dict(face=.08, faceTurn=416.24)), 285.386, 14.968, 41.39, 'white', [
        ('ZTF J1901+1458 with Hubble (2025)', 'https://arxiv.org/abs/2509.03216')]))
    # Brown dwarfs.
    q = system(star('luhman-16-a', said('Луман 16 A', 'Luhman 16 A'), 35.27 * JUP, .102, 1305, turnHours=6.94, odd=dict(kind='dwarf', gaps=.30, belts=6, wind=300)), hms(10, 49, 18.771), dms(-1, 53, 19, 9.88), 1.996, 'brown', [
        ('Bedin et al.: orbit and masses (2024)', 'https://arxiv.org/abs/2403.08865'), ('Crossfield et al.: a map of the clouds (2014)', 'https://arxiv.org/abs/1401.8145'), ('Apai et al.: belts and winds (2021)', 'https://arxiv.org/abs/2101.02253')], made=['clouds'])
    add(mate(q, star('luhman-16-b', said('Луман 16 B', 'Luhman 16 B'), 29.48 * JUP, .102, 1320, turnHours=5.28, odd=dict(kind='dwarf', gaps=.48, belts=5, wind=300)), days=25.508 * 365.25, e=.3262, tilt=79.804, node=130.143, low=135.13, peri=year(2018.009)))
    add(system(star('wise-0855', said('WISE 0855−0714, самый холодный', 'WISE 0855−0714, the coldest'), 6 * JUP, .1074, 285, turnHours=11, odd=dict(kind='dwarf', gaps=.20, belts=7, wind=100, ice=True)), hms(8, 55, 10.83), dms(-1, 7, 14, 42.5), 2.28, 'brown', [
        ('Kühnle et al.: the air with Webb (2025)', 'https://arxiv.org/abs/2410.10933')], made=['clouds', 'mass']))
    # Close pairs.
    q = system(star('algol', said('Алголь A', 'Algol A'), 3.17, 2.73, 13000), hms(3, 8, 10.13245), dms(1, 40, 57, 20.328), 28.8, 'pair', [('Baron et al.: three stars in one picture (2012)', 'https://arxiv.org/abs/1205.0754')], made=['disc'])
    mate(q, star('algol-b', said('Алголь B', 'Algol B'), .70, 3.48, 4500), days=2.867328, tilt=98.7, node=43.43, low=0, peri=2441771.353)
    mate(q, star('algol-c', said('Алголь C', 'Algol C'), 1.76, 1.73, 7500), days=680.168, e=.227, tilt=83.66, node=132.66, low=310.02, peri=2446927.22); add(pair(q, gas=5200, spot=14000, stream=.035))
    n = math.floor((NOW - 2408247.968) / 12.94); n = next(k for k in range(n - 400, n + 400) if 2408247.968 + 12.913779 * k + 3.87265e-6 * k * k > NOW)
    q = system(star('beta-lyrae', said('Бета Лиры A', 'Beta Lyrae A'), 13.05, 5.987, 30000), hms(18, 50, 4.795), dms(1, 33, 21, 45.6), 324, 'pair', [('Mourard et al.: the thick disc (2018)', 'https://arxiv.org/abs/1807.04789'), ('Beta Lyrae (2025)', 'https://arxiv.org/abs/2509.12139')])
    add(pair(mate(q, star('beta-lyrae-b', said('Бета Лиры B', 'Beta Lyrae B'), 2.9, 15.2, 13300), days=round(12.913779 + 2 * 3.87265e-6 * n, 6), tilt=93.5, node=253.7, low=90, peri=round(2408247.968 + 12.913779 * n + 3.87265e-6 * n * n, 3)),
             disc=30.5, high=.213, hot=26000, cool=10500, spot=16000, gas=12000, stream=.05))
    q = system(star('w-uma', said('W Большой Медведицы A', 'W Ursae Majoris A'), 1.139, 1.092, 6170), hms(9, 43, 45.4705), dms(1, 55, 57, 9.067), 51.87, 'pair', [('Gazeas et al.: both stars weighed, how deep they share gas (2021)', 'https://arxiv.org/abs/2101.10680'), ('Stępień: how the gas flows from one to the other (2009)', 'https://arxiv.org/abs/0902.1063')], made=['streams'])      # the lighter star is the hotter one
    mate(q, star('w-uma-b', said('W Большой Медведицы B', 'W Ursae Majoris B'), .551, .792, 6450), days=.3336352, tilt=88.4); w = q['bodies']; w[1]['faces'] = True
    w[0]['odd'], w[1]['odd'] = dict(mate=1, drop=True, fill=.22), dict(mate=0, drop=True, fill=.22); w[0]['turns'] = 1; add(whole(q))
    q = system(star('ss-cygni', said('SS Лебедя A', 'SS Cygni A'), .94, .0085, 35000, drawn=['heat']), hms(21, 42, 42.8034), dms(1, 43, 35, 9.864), 114, 'pair', [('Hill et al.: both stars weighed (2017)', 'https://arxiv.org/abs/1709.01349')], made=['turn'])
    add(pair(mate(q, star('ss-cygni-b', said('SS Лебедя B', 'SS Cygni B'), .59, .696, 4750), days=.27512973, tilt=45, low=270, peri=2456190.6277), disc=.62, high=.045, hot=22000, cool=3900, spot=11000, gas=4700))
    q = system(star('t-crb', said('T Северной Короны A', 'T Coronae Borealis A'), 1.37, .0033, 60000, drawn=['radius', 'heat']), hms(15, 59, 30.16), dms(1, 25, 55, 12.6), 887, 'pair', [('Hinkle et al.: orbit and masses (2025)', 'https://arxiv.org/abs/2502.20664')], made=['turn'])
    add(pair(mate(q, star('t-crb-b', said('T Северной Короны B', 'T Coronae Borealis B'), .69, 63.5, 3561), days=227.545, tilt=55.1, low=270, peri=2455029.0), disc=62, high=.05, hot=30000, cool=3700, spot=9000, gas=3900))
    q = system(star('hm-cancri', said('HM Рака A', 'HM Cancri A'), 1.0, .0079, 42500), hms(8, 6, 22.95), dms(1, 15, 27, 31), 1900, 'pair', [('Munday et al.: two decades of timing (2023)', 'https://arxiv.org/abs/2211.09834')], made=['disc', 'radius'])
    add(pair(mate(q, star('hm-cancri-b', said('HM Рака B', 'HM Cancri B'), .17, .0254, 18600), days=321.529 / 86400), gas=16000, spot=60000, stream=.02))
    return out


def envelope(k, fill):
    """Mean radius of a star that shares its envelope with one k times as heavy, in distances between them. As Drop::contact of Star.h."""
    psi = lambda x, y, z: 1 / math.sqrt(x * x + y * y + z * z) + k * (1 / math.sqrt((x - 1) ** 2 + y * y + z * z) - x) + .5 * (1 + k) * (x * x + z * z)
    neck = min((i / 2000 for i in range(200, 1800)), key=lambda x: psi(x, 0, 0))
    far = [1.1 + i / 1000 for i in range(900)] if k < 1 else [-.1 - i / 1000 for i in range(1400)]; back = min(far, key=lambda x: psi(x, 0, 0)); level = psi(neck, 0, 0) + fill * (psi(back, 0, 0) - psi(neck, 0, 0)); v = 0; n = 14
    for i in range(n):
        for j in range(2 * n):
            y = (i + .5) * 2 / n - 1; c = math.sqrt(1 - y * y); t = (j + .5) * math.pi / n; d = (c * math.cos(t), y, c * math.sin(t)); lo = .05; hi = min(1, neck / d[0] if d[0] > 0 else 1)
            for _ in range(30): m = (lo + hi) / 2; lo, hi = (m, hi) if psi(*(x * m for x in d)) > level else (lo, m)
            v += lo ** 3
    return (v / (2 * n * n)) ** (1 / 3)


def check(all):
    ids = [b['id'] for q in all for b in q['bodies']]; assert len(set(ids)) == len(ids) and len(all) == 30, len(all)
    neck = lambda k: .49 * k ** (2 / 3) / (.6 * k ** (2 / 3) + math.log(1 + k ** (1 / 3)))       # Eggleton (1983)
    for q in all:
        assert q['sources'] and q['id'] == q['bodies'][0]['id'] and q['pc'] > 1, q['id']; heavy = q['bodies'][0]['massSun']
        for g in q.get('guests', []): assert abs(dot(g['p'], g['q'])) < 1e-6 and abs(dot(g['p'], g['p']) - 1) < 1e-6 and g['id'] not in ids, g['id']
        for b in q['bodies'][1:]:
            if b.get('gas'): third = b['au'] ** 3 / (b['days'] / 365.25) ** 2 / q['bodies'][b['parent']]['massSun']; assert .99 < third < 1.01 and abs(dot(b['p'], b['q'])) < 1e-6, b['id']; continue
            if b['parent'] < 0: assert b['pc'] > 1 and 'au' not in b, b['id']; continue
            i = q['bodies'].index(b); near = [k for k, x in enumerate(q['bodies']) if x['parent'] == b['parent'] and x.get('au', 1e99) < b['au'] and 'massSun' in x]; heavy = weight(q, i) + q['bodies'][b['parent']]['massSun'] + sum(weight(q, k) for k in near); assert abs(dot(b['p'], b['q'])) < 1e-6 and abs(dot(b['p'], b['p']) - 1) < 1e-6, b['id']
            third = b['au'] ** 3 / (b['days'] / 365.25) ** 2 / heavy; assert .97 < third < 1.03, (b['id'], third)
            if (b.get('odd') or {}).get('drop'):          # it cannot be much wider than the neck of the pair lets it, and has to come near it
                full = neck(b['massSun'] / q['bodies'][0]['massSun']) * b['au'] * AU / SUN; assert .75 < b['radiusSun'] / full < 1.12, (b['id'], b['radiusSun'] / full)
    for q in all:          # one envelope: its size follows from the masses and the filling, and has to be the measured one
        if not (q['bodies'][0].get('odd') or {}).get('fill'): continue
        a, b = q['bodies'][:2]; k = b['massSun'] / a['massSun']; apart = b['au'] * AU / SUN
        for body, r in ((a, envelope(k, a['odd']['fill'])), (b, envelope(1 / k, b['odd']['fill']))): assert abs(r * apart / body['radiusSun'] - 1) < .05, (body['id'], r * apart)
    at = {b['id']: b for q in all for b in q['bodies']}
    apart = lambda id, arc: at[id]['au'] / next(q['pc'] for q in all if any(b['id'] == id for b in q['bodies'])) / arc
    g = next(g for q in all for g in q.get('guests', []) if g['id'] == 'proxima-cen'); assert 8300 < g['au'] < 9400 and .41 < g['e'] < .58 and 507e3 < g['days'] / 365.25 < 613e3, g      # Kervella et al., table 3
    assert abs(apart('alpha-centauri-b', 17.4930) - 1) < .005
    assert abs(apart('sirius-b', 7.4957) - 1) < .01 and abs(apart('algol-b', .00215) - 1) < .02 and abs(apart('mira-b', .5329) - 1) < .03, [apart('sirius-b', 7.4957), apart('algol-b', .00215), apart('mira-b', .5329)]


if __name__ == '__main__':
    all = suns(); check(all)
    text = '{"source": "tools/world/suns.py", "retrieved": "2026-12-23", "suns": [\n' + ',\n'.join(json.dumps(q, ensure_ascii=False) for q in all) + '\n]}\n'
    if '--check' in sys.argv: sys.exit(0 if OUT.read_text(encoding='utf-8') == text else 'examples/world/suns.json is not what tools/world/suns.py gives')
    OUT.write_text(text, encoding='utf-8'); print(len(all), 'systems')
