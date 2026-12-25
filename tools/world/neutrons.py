#!/usr/bin/env python3
"""Neutron stars that have been found -> examples/world/neutrons.json for the viewer of worlds.

    python3 tools/world/neutrons.py            writes the file
    python3 tools/world/neutrons.py --check    the file is the one these numbers give

Every number has a paper behind it (`sources`). What nobody has measured is listed in `drawn`: 'mass' and 'radius' (1.4 suns and 12 km
stand for them), 'heat' of the surface, 'spots' where the hot spots are, 'magnet' the lean of the magnetic axis, 'axis' of the turning,
'turn' how an orbit is turned on the sky, 'tilt' its inclination, 'phase' where on it the companion stands, 'star' the companion's size
and heat, 'planet' the sizes of planets, 'nebula' the cloud: only its size and the lean of its rings are measured.
Kelvin: as seen from far away. Field: gauss, from the slowing of the spin. Orbits are those of holes.py.
"""
import json, math, pathlib, sys
import subprocess
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from holes import RAD, axis, cross, dms, dot, drawn, hms, orbit, pole, said, still

OUT = pathlib.Path(__file__).resolve().parents[2] / 'examples/world/neutrons.json'
NOW = 2461397.5                                 # orbits that turn are turned to this day, December 2026
KM = 1.476625                                   # GM/c2 of the Sun
ATNF = ('ATNF Pulsar Catalogue', 'https://www.atnf.csiro.au/research/pulsar/psrcat/')


def star(id, name, ra, dec, pc, group, ms, sources, mass=None, km=None, kelvin=None, gauss=None, lean=None, up=None, spots=None, made=(), **more):
    """ms: a turn, None: nobody has seen it turn. lean: from the axis of the turning to the magnetic one. up: that axis; None: made up."""
    d = set(made)
    if mass is None: mass = 1.4; d.add('mass')
    if km is None: km = 12.; d.add('radius')
    if kelvin is None: kelvin = 1e5; d.add('heat')
    if lean is None: lean = 25 + 40 * drawn(id + ' lean'); d.add('magnet')
    if up is None: up = pole(axis(ra, dec, math.degrees(math.acos(1 - 2 * drawn(id + ' tilt'))), 360 * drawn(id + ' turn'))); d.add('axis')
    # Hot caps where the open lines of the field leave the star: colatitude, longitude, radius in degrees, heat over that of the rest, inner radius of a ring.
    if spots is None:
        cap = max(math.degrees(math.sqrt(km / (299792.458 * (ms or 1e4) / 1e3 / (2 * math.pi)))), 3); d.add('spots')
        spots = [[lean, 0, round(cap, 2), 2.2, 0], [180 - lean, 180, round(cap, 2), 2.2, 0]]
    return dict(id=id, name=name, ra=round(ra, 6), dec=round(dec, 6), pc=pc, group=group, massSun=mass, radiusKm=km, kelvin=kelvin, ms=ms, gauss=gauss, lean=round(lean, 2), pole=up, spots=spots,
                **more, drawn=sorted(d), sources=[dict(title=t, url=u) for t, u in sources])


def round_(id, q, days, e, tilt, m, au=None, node=None, low=None, peri=None, own=None, made=()):
    """What goes round star q. low, peri: of the thing itself, not of the pulsar. The first one sets the pole of a star whose own is not known."""
    ra, dec = q['ra'], q['dec']; ds = set(made)
    if tilt is None: tilt = math.degrees(math.acos(2 * drawn(id + ' tilt') - 1)); ds.add('tilt')
    if node is None: node = 360 * drawn(q['id'] + ' node'); ds.add('turn')
    if low is None: low = 360 * drawn(id + ' apsis'); ds.add('turn')
    p, v = orbit(ra, dec, tilt, node, low)
    if q['pole'] is None: q['pole'] = pole(cross(p, v))
    ax = still(q['pole']); n = 360 / days
    if peri is None: ds.add('phase'); phase = 360 * drawn(id + ' phase')
    else: phase = (2451545 - peri) * n % 360
    if au is None: au = ((q['massSun'] + m) * (days / 365.25) ** 2) ** (1 / 3)
    q['drawn'] = sorted(set(q['drawn']) | ds)
    return dict(id=id, au=round(au, 7), e=e, days=days, tilt=round(tilt, 2), phase=round(phase, 4), p=[round(dot(a, p), 8) for a in ax], q=[round(dot(a, v), 8) for a in ax], **(own or {}))


def ecliptic(lon, lat):
    e = 23.4392911 * RAD; l, b = lon * RAD, lat * RAD; x, y, z = math.cos(b) * math.cos(l), math.cos(b) * math.sin(l), math.sin(b)
    y, z = y * math.cos(e) - z * math.sin(e), y * math.sin(e) + z * math.cos(e)
    return math.degrees(math.atan2(y, x)) % 360, math.degrees(math.asin(z))


def neutrons():
    out = []; both = said
    # Young ones, each in what its supernova left.
    ra, dec = hms(5, 34, 31.93357), dms(1, 22, 0, 52.1927)
    out.append(star('crab', both('Пульсар Краб', 'Crab Pulsar'), ra, dec, 1900, 'young', 33.7, [('Lin et al.: distance (2023)', 'https://arxiv.org/abs/2306.01617'), ('Ng, Romani: rings of the wind (2004)', 'https://arxiv.org/abs/astro-ph/0310155'),
        ('Weisskopf et al.: heat (2011)', 'https://arxiv.org/abs/1106.3270'), ('Martin, Milisavljevic, Drissen: the nebula in 3D (2021)', 'https://arxiv.org/abs/2101.02709'), ATNF], kelvin=1.5e6, gauss=3.8e12, lean=45, up=pole(axis(ra, dec, 61.3, 124)),
        made=('heat', 'magnet', 'nebula'), born=1054, nebula=dict(kind='crab', pc=[2.0, 1.35], ring=.144, torus=.38)))
    ra, dec = hms(8, 35, 20.65525), dms(-1, 45, 10, 35.1545)
    out.append(star('vela', both('Пульсар в Парусах', 'Vela Pulsar'), ra, dec, 287, 'young', 89.33, [('Dodson et al.: distance (2003)', 'https://arxiv.org/abs/astro-ph/0302374'), ('Ng, Romani: rings of the wind (2004)', 'https://arxiv.org/abs/astro-ph/0310155'),
        ('Pavlov et al.: heat (2001)', 'https://arxiv.org/abs/astro-ph/0103171'), ATNF], kelvin=6.8e5, gauss=3.4e12, lean=43, up=pole(axis(ra, dec, 63.6, 130.63)), made=('magnet', 'nebula'), nebula=dict(kind='rings', pc=[.12, .12], ring=.0296, torus=.05)))
    out.append(star('cas-a', both('Нейтронная звезда в Кассиопее A', 'Neutron star in Cassiopeia A'), hms(23, 23, 27.9), dms(1, 58, 48, 42), 3330, 'young', None, [('Ho, Heinke: atmosphere of carbon (2009)', 'https://arxiv.org/abs/0911.0672'),
        ('Holland-Ashford et al.: distance and age (2024)', 'https://arxiv.org/abs/2310.19879')], kelvin=1.61e6, spots=[], lean=0, made=('nebula',), born=1680, nebula=dict(kind='shell', pc=[2.5, 2.5], ring=0, torus=0)))
    # Those everybody has heard of, and the one that keeps planets.
    out.append(star('psr-b1919-21', both('PSR B1919+21, первый пульсар', 'PSR B1919+21, the first pulsar'), hms(19, 21, 44.815), dms(1, 21, 53, 2.25), 300, 'known', 1337.302, [('PSR B1919+21', 'https://en.wikipedia.org/wiki/PSR_B1919%2B21'), ATNF], gauss=1.4e12, rough=True))
    q = star('psr-b1257-12', both('PSR B1257+12, пульсар с планетами', 'PSR B1257+12, the pulsar with planets'), hms(13, 0, 3.1075), dms(1, 12, 40, 55.155), 710, 'known', 6.21853, [('Konacki, Wolszczan: masses and orbits (2003)', 'https://arxiv.org/abs/astro-ph/0305536'),
        ('PSR B1257+12', 'https://en.wikipedia.org/wiki/PSR_B1257%2B12'), ATNF], gauss=5e8); q['pole'] = None; made = ('planet',)
    q['planets'] = [round_('psr-b1257-12-c', q, 66.5419, .0186, 53, 0, .36, low=250.4 + 180, peri=2449768.6, made=made, own=dict(name=both('Полтергейст', 'Poltergeist'), massEarth=4.3, radiusEarth=1.4 * 4.3 ** .27 / 1.25)),
                    round_('psr-b1257-12-d', q, 98.2114, .0252, 47, 0, .46, low=108.3 + 180, peri=2449767.0, made=made, own=dict(name=both('Фобетор', 'Phobetor'), massEarth=3.9, radiusEarth=1.4 * 3.9 ** .27 / 1.25)),
                    round_('psr-b1257-12-b', q, 25.262, 0, 50, 0, .19, low=0, peri=2449765.6, made=made, own=dict(name=both('Драугр', 'Draugr'), massEarth=.02, radiusEarth=.33))]
    for p in q['planets']: p['radiusEarth'] = round(p['radiusEarth'], 2)
    q['planets'].sort(key=lambda p: p['au']); out.append(q)
    out.append(star('geminga', both('Геминга', 'Geminga'), hms(6, 33, 54.15), dms(1, 17, 46, 12.9), 250, 'known', 237.1, [('Kargaltsev et al.: heat (2005)', 'https://arxiv.org/abs/astro-ph/0502076'), ('Geminga', 'https://en.wikipedia.org/wiki/Geminga')], kelvin=4.9e5, gauss=1.6e12))
    out.append(star('rx-j1856', both('RX J1856.5−3754', 'RX J1856.5−3754'), hms(18, 56, 35.795), dms(-1, 37, 54, 35.4), 123, 'known', 7055.217, [('De Grandis et al.: twenty years of X-rays (2022)', 'https://arxiv.org/abs/2209.03874')], kelvin=7.2e5, gauss=1.47e13, dim=True))
    # Weighed and measured.
    ra, dec = ecliptic(103.759135, 44.102478); q = star('psr-j0740-6620', both('PSR J0740+6620', 'PSR J0740+6620'), ra, dec, 1140, 'measured', 2.88574, [('Salmi et al.: radius (2024)', 'https://arxiv.org/abs/2406.14466'), ('Fonseca et al.: mass (2021)', 'https://arxiv.org/abs/2104.00880'),
        ('Beronya et al.: the white dwarf (2019)', 'https://arxiv.org/abs/1902.11150')], mass=2.08, km=12.49, massError=.07, kmError=1.0, gauss=1.2e8); q['pole'] = None
    q['mate'] = round_('psr-j0740-6620-b', q, 4.766944, 0, 87.5, .253, made=('star',), own=dict(name=both('Белый карлик', 'White dwarf'), kind='dwarf', massSun=.253, radiusSun=.026, kelvin=3500)); out.append(q)
    q = star('psr-j0437-4715', both('PSR J0437−4715', 'PSR J0437−4715'), hms(4, 37, 15.81476), dms(-1, 47, 15, 8.6242), 156.98, 'measured', 5.7574, [('Choudhury et al.: radius (2024)', 'https://arxiv.org/abs/2407.06789'), ('Kargaltsev et al.: heat (2004)', 'https://arxiv.org/abs/astro-ph/0310854')],
        mass=1.418, km=11.36, massError=.037, kmError=.8, kelvin=1.21e5, gauss=5.8e8, spots=[[12, 0, 22, 5, 14], [122, 190, 16, 4, 0], [118, 196, 5, 9, 0]], lean=12, made=('spots', 'magnet')); q['pole'] = None
    q['mate'] = round_('psr-j0437-4715-b', q, 5.741046, 0, 137.506, .224, own=dict(name=both('Белый карлик', 'White dwarf'), kind='dwarf', massSun=.224, radiusSun=.025, kelvin=4000)); out.append(q)
    out.append(star('psr-j0030-0451', both('PSR J0030+0451', 'PSR J0030+0451'), hms(0, 30, 27.43), dms(1, 4, 51, 39.7), 325, 'measured', 4.86545, [('Riley et al.: map of the hot spots (2019)', 'https://arxiv.org/abs/1912.05702'), ('NASA: first map of a pulsar', 'https://svs.gsfc.nasa.gov/13240')],
        mass=1.34, km=12.71, massError=.16, kmError=1.2, gauss=2.3e8, spots=[[128, 0, 6.5, 9, 0], [160, 165, 30, 8, 25]], lean=52, made=('spots', 'magnet')))
    # Pairs.
    i = 89.35; since = lambda mjd: (NOW - 2400000.5 - mjd) / 365.25
    q = star('psr-j0737-3039', both('Двойной пульсар J0737−3039', 'Double pulsar J0737−3039'), hms(7, 37, 51.248), dms(-1, 30, 39, 40.7), 735, 'pair', 22.6994, [('Kramer et al.: sixteen years of timing (2021)', 'https://arxiv.org/abs/2112.06795')], mass=1.338185, gauss=6.4e9); q['pole'] = None
    q['mate'] = round_('psr-j0737-3039-b', q, .1022515592973, .087777, i, 1.248868, low=204.753686 + 180 + 16.899 * since(55700.233), peri=2455700.733017540, own=dict(name=both('Второй пульсар', 'The second pulsar'), kind='neutron', massSun=1.248868, radiusKm=12., kelvin=1e5, ms=2773.46, gauss=1.6e12)); out.append(q)
    q = star('psr-b1913-16', both('Пульсар Халса — Тейлора', 'Hulse–Taylor pulsar'), hms(19, 15, 27.99942), dms(1, 16, 6, 27.0039), 4100, 'pair', 59.03, [('Weisberg, Huang: masses and orbit (2016)', 'https://arxiv.org/abs/1606.02744'), ('Deller et al.: distance (2018)', 'https://arxiv.org/abs/1806.10265')], mass=1.438, gauss=2.3e10); q['pole'] = None
    q['mate'] = round_('psr-b1913-16-b', q, .322997448918, .617134, math.degrees(math.asin(.7327)), 1.390, low=292.5445 + 180 + 4.2266 * since(52144.901), peri=2452145.40097849, own=dict(name=both('Вторая нейтронная звезда', 'The second neutron star'), kind='neutron', massSun=1.390, radiusKm=12., kelvin=1e5, ms=None, gauss=None)); out.append(q)
    q = star('psr-b1957-20', both('Чёрная вдова', 'Black Widow'), hms(19, 59, 36.764), dms(1, 20, 48, 14.9), 2000, 'pair', 1.6074, [('van Kerkwijk et al.: mass and the companion (2011)', 'https://arxiv.org/abs/1009.5427'), ('Reynolds et al.: light of the companion (2007)', 'https://arxiv.org/abs/0705.2514')], mass=2.4, massError=.12, gauss=1.7e8, rough=True); q['pole'] = None
    q['mate'] = round_('psr-b1957-20-b', q, 33001.91484 / 86400, 0, 65, .035, made=('star',), own=dict(name=both('Звезда, которую он испаряет', 'The star it evaporates'), kind='star', massSun=.035, radiusSun=.25, kelvin=5000)); out.append(q)
    q = star('psr-j1748-2446ad', both('PSR J1748−2446ad, самый быстрый', 'PSR J1748−2446ad, the fastest'), hms(17, 48, 4.9), dms(-1, 24, 46, 4), 5500, 'pair', 1.39595482, [('Hessels et al.: 716 turns a second (2006)', 'https://arxiv.org/abs/astro-ph/0601337')], rough=True); q['pole'] = None
    q['mate'] = round_('psr-j1748-2446ad-b', q, 1.09443034, 0, None, .14, made=('star',), own=dict(name=both('Звезда-спутник', 'Companion star'), kind='star', massSun=.14, radiusSun=.8, kelvin=4500)); out.append(q)
    # The strongest magnets known.
    mc = ('McGill Magnetar Catalog (2014)', 'https://doi.org/10.1088/0067-0049/212/1/6'); keV = 11.6045e6
    out.append(star('sgr-1806-20', both('Магнетар SGR 1806−20', 'Magnetar SGR 1806−20'), hms(18, 8, 39.337), dms(-1, 20, 24, 39.85), 8700, 'magnetar', 7547.728, [mc, ('Hurley et al.: the giant flare (2005)', 'https://arxiv.org/abs/astro-ph/0502329')], kelvin=round(.55 * keV, -4), gauss=2e15))
    out.append(star('4u-0142-61', both('Магнетар 4U 0142+61', 'Magnetar 4U 0142+61'), hms(1, 46, 22.407), dms(1, 61, 45, 3.19), 3600, 'magnetar', 8688.329, [mc, ('Taverna et al.: polarised X-rays (2022)', 'https://arxiv.org/abs/2205.08898')], kelvin=round(.41 * keV, -4), gauss=1.3e14))
    # Those that keep planets, or what is counted as such: hosts of the NASA Exoplanet Archive, ids as on the page. Jupiter: 317.83 Earths, 11.209 radii.
    J = 317.83; planet = lambda name, m, r, **k: dict(name=both(name, name), massEarth=round(m, 2), radiusEarth=round(r, 2), **k)
    gas = lambda m, r, flux, warm, hours, locked=False, **k: dict(massEarth=round(m, 1), gravityG=round(m / r ** 2, 2), fluxEarth=flux, teqK=warm, locked=locked, hours=hours, estimated=['radius'], **k)
    # Its heat comes with the gamma rays: 9e25 W as seen from the planet. The hot side glows, 2000 K, the far one is 900 K; helium and carbon above, no hydrogen to speak of.
    q = star('psr-j2322-2650', both('PSR J2322−2650', 'PSR J2322−2650'), hms(23, 22, 34.64004), dms(-1, 26, 50, 58.3171), 630, 'planets', 3.46309918, [('Zhang et al.: the planet with Webb (2025)', 'https://arxiv.org/abs/2509.04558'), ('Spiewak et al.: timing (2018)', 'https://arxiv.org/abs/1712.04445')], mass=2.0, gauss=4e7); q['pole'] = None
    q['planets'] = [round_('psr-j2322-2650-b', q, .3229640004, 0, 31, 0, low=180, peri=2459693.4699957, own=planet('PSR J2322−2650 b', 1.9 * J, 1.1 * 11.209, glow=[.9, .085, .006, .012], tint=[1, .42, .2], gas=gas(1.9 * J, 1.1 * 11.209, 2256., 1900., .3229640004 * 24, True)), made=('planet',))]; out.append(q)
    # Denser than 23 g/cm3: no gas, what is left of a white dwarf. So is the next one, 11 g/cm3.
    q = star('psr-j1719-1438', both('PSR J1719−1438', 'PSR J1719−1438'), hms(17, 19, 10.073), dms(-1, 14, 38, .96), 1200, 'planets', 5.7901517, [('Bailes et al.: a star turned into a planet (2011)', 'https://arxiv.org/abs/1108.5201')], gauss=2e8, rough=True); q['pole'] = None
    q['planets'] = [round_('psr-j1719-1438-b', q, .090706293, 0, None, 0, own=planet('PSR J1719−1438 b', 382.8, 4.4), made=('planet',))]; out.append(q)
    q = star('m62h', both('PSR J1701−3006H', 'PSR J1701−3006H'), hms(17, 1, 13.8), dms(-1, 30, 6, 24), 6030, 'planets', 3.70, [('Vleeschower et al.: pulsars of the cluster M62 (2024)', 'https://arxiv.org/abs/2403.12137')]); q['pole'] = None
    q['planets'] = [round_('m62h-b', q, .132935, 0, None, 0, own=planet('PSR J1701−3006H b', 3 * J, 7.8), made=('planet',))]; out.append(q)
    # An old gas giant in the cluster M4, far around a pulsar and a white dwarf.
    q = star('psr-b1620-26', both('PSR B1620−26', 'PSR B1620−26'), hms(16, 23, 38.2218), dms(-1, 26, 31, 53.769), 1850, 'planets', 11.0757509, [('Sigurdsson et al.: a young white dwarf companion (2003)', 'https://arxiv.org/abs/astro-ph/0307339'), ('PSR B1620−26', 'https://en.wikipedia.org/wiki/PSR_B1620%E2%88%9226'), ATNF], mass=1.35, gauss=3e9); q['pole'] = None
    q['mate'] = round_('psr-b1620-26-a', q, 191.44, .025, 55, .34, made=('star',), own=dict(name=both('Белый карлик', 'White dwarf'), kind='dwarf', massSun=.34, radiusSun=.017, kelvin=25200))
    q['planets'] = [round_('psr-b1620-26-b', q, 365.25 * (23 ** 3 / 1.69) ** .5, 0, 55, .34, au=23., own=planet('PSR B1620−26 b', 2.5 * J, 13.3, gas=gas(2.5 * J, 13.3, 2e-4, 33., 10., ownK=75.)), made=('planet',))]; out.append(q)
    # One planet that is still argued about.
    q = star('psr-b0329-54', both('PSR B0329+54', 'PSR B0329+54'), hms(3, 32, 59.368), dms(1, 54, 34, 43.57), 1640, 'planets', 714.5197, [('Starovoit, Rodin: is there a planet (2017)', 'https://arxiv.org/abs/1710.01153'), ('PSR B0329+54', 'https://en.wikipedia.org/wiki/PSR_B0329%2B54'), ATNF], gauss=1.2e12); q['pole'] = None
    q['planets'] = [round_('psr-b0329-54-b', q, 10140, .236, None, 0, au=10.26, own=planet('PSR B0329+54 b', 1.97, 1.22), made=('planet',))]; out.append(q)
    # Swallows its companion's gas; the disc of it is not drawn. The third body goes round both.
    q = star('mxb-1658-298', both('MXB 1658−298', 'MXB 1658−298'), 255.52725, -29.945583, 11000, 'planets', 1e3 / 567, [('Jain et al.: a third body (2017)', 'https://arxiv.org/abs/1703.04433'), ('Iaria et al.: the orbit (2018)', 'https://arxiv.org/abs/1703.05294')], mass=1.48, kelvin=1e6, rough=True, dim=True); q['pole'] = None
    q['mate'] = round_('mxb-1658-298-a', q, .296504619, 0, 72, .6, made=('star',), own=dict(name=both('Звезда-спутник', 'Companion star'), kind='star', massSun=.6, radiusSun=.7, kelvin=4200))
    q['planets'] = [round_('mxb-1658-298-b', q, 760, 0, 72, .6, own=planet('MXB 1658−298 b', 23.7 * J, 11.5, gas=gas(23.7 * J, 11.5, .03, 115., 6., ownK=800.)), made=('planet',))]; out.append(q)
    return out


def check(all):
    ids = [x['id'] for q in all for x in [q, *q.get('planets', []), *([q['mate']] if q.get('mate') else [])]]
    assert len(set(ids)) == len(ids) and len(all) == 22
    for q in all:
        assert q['radiusKm'] > 3 * KM * q['massSun'] and q['sources'], q['id']           # wider than its circle of light
        if q['ms']: assert 2 * math.pi * q['radiusKm'] / (q['ms'] / 1e3) < .3 * 299792, q['id']
        for s in [*q.get('planets', []), *([q['mate']] if q.get('mate') else [])]:
            assert abs(dot(s['p'], s['q'])) < 1e-6 and abs(dot(s['p'], s['p']) - 1) < 1e-6, s['id']
            third = s['au'] ** 3 / (s['days'] / 365.25) ** 2 / (q['massSun'] + (q.get('mate') or {}).get('massSun', 0)); assert .9 < third < 1.1, (s['id'], third)
    a = next(q for q in all if q['id'] == 'psr-j0740-6620'); assert abs(a['ra'] - 115.19) < .01 and abs(a['dec'] - 66.3426) < .01, (a['ra'], a['dec'])


def globes(exe, all):
    """Grounds of the planets of a pulsar, examples/world/neutrons/<id>/: genesis_globe draws bare rock without air. Only the size is known."""
    for q in all:
        for i, p in enumerate(q.get('planets', [])):
            if 'gas' in p: continue
            ask = {'exoplanet': {'massEarth': p['massEarth'], 'radiusEarth': min(p['radiusEarth'], 5), 'semiMajorAU': p['au'], 'rotationHours': [30, 22, 27][i % 3], 'starTemperatureK': 9000, 'starMassSun': q['massSun'],
                                 'starLuminositySun': .02, 'ageGyr': 5, 'pressurePa': 0, 'waterOceans': 0, 'oceanPermille': 0}}
            out = OUT.parent / 'neutrons' / p['id']; subprocess.run([exe, json.dumps(ask), str(out), '--width', '1024', '--seed', str(101 * (i + 1) if q['id'] == 'psr-b1257-12' else 1000 + int(1e4 * drawn(p['id'])))], check=True)
            for n in ['clouds.jpg']: (out / n).unlink(missing_ok=True)
            g = out / 'globe.json'; told = json.loads(g.read_text(encoding='utf-8')); told['radiusKm'] = round(p['radiusEarth'] * 6371, 1); g.write_text(json.dumps(told, ensure_ascii=False, separators=(',', ':')) + '\n', encoding='utf-8')      # the model knows no larger world without air than five Earths


if __name__ == '__main__':
    all = neutrons(); check(all)
    if '--globes' in sys.argv: globes(sys.argv[sys.argv.index('--globes') + 1], all); sys.exit()
    text = '{"source": "tools/world/neutrons.py", "retrieved": "2026-12-23", "neutrons": [\n' + ',\n'.join(json.dumps(q, ensure_ascii=False) for q in all) + '\n]}\n'
    if '--check' in sys.argv: sys.exit(0 if OUT.read_text(encoding='utf-8') == text else 'examples/world/neutrons.json is not what tools/world/neutrons.py gives')
    OUT.write_text(text, encoding='utf-8'); print(len(all), 'neutron stars')
