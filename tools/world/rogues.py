#!/usr/bin/env python3
"""Planets that belong to no star -> examples/world/rogues.json for the viewer of worlds.

    python3 tools/world/rogues.py              writes the file
    python3 tools/world/rogues.py --check      the file is the one these numbers give
    python3 tools/world/rogues.py --bin BUILD  asks genesis_globe in BUILD for the numbers of the solid ones first, tools/world/rogues/<id>.json

Every number has a paper behind it (`sources`). What nobody has measured is listed in `drawn`: 'radius', 'heat', 'turn' the length of a day,
'axis' how the turning is leaned on the sky, 'clouds' their pattern, 'ground', 'place' the distance.
Jupiter: 317.83 Earths, 11.209 Earth radii. `dim`: light of the Milky Way as the picture shows it, against sunlight; a planet that glows needs none.
`gas`: what examples/world/gas.js works the air out from. fluxEarth is no sunlight here: it is the light next to which the glow is drawn as
bright as white paper, as an eye used to the dark or a camera left open would have it. docs/rogue-planets.md.
"""
import json, math, pathlib, subprocess, sys, tempfile
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from holes import RAD, axis, dms, drawn, hms, pole

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT, GROUND = ROOT / 'examples/world/rogues.json', pathlib.Path(__file__).resolve().parent / 'rogues'
MJ, RJ, G = 317.83, 11.209, 6.674e-11
DIM = .25


def planck(kelvin, wave):
    return 1 / (math.exp(.0143878 / (wave * kelvin)) - 1)


def eye(kelvin):
    """The sunlight, the Earth's is 1, beside which red light of a body as hot as that looks like nine tenths of white: gas.js, colours()."""
    return planck(kelvin, 610e-9) / planck(5772, 610e-9) / 2.1646e-5 / .9


def rogue(id, name, ra, dec, pc, mass, sources, *, year, radius=None, kelvin=None, hours=None, lean=None, off=None, massOff=None, solid=False, made=(), **more):
    """mass, radius: Earths. off, massOff: how far the distance and the mass may be out, [less, more]. lean: of the axis to the line of sight, degrees."""
    d = set(made)
    if radius is None: d.add('radius'); radius = mass ** .279 if solid else 9.
    if kelvin is None: d.add('heat')
    if hours is None: d.add('turn'); hours = 24. if solid else 10.
    d.add('axis'); d.add('ground' if solid else 'clouds')
    n = axis(ra, dec, lean if lean is not None else 40 + 50 * drawn(id + ' tilt'), 360 * drawn(id + ' turn'))
    q = dict(id=id, name=dict(ru=name[0], en=name[1]), ra=round(ra, 6), dec=round(dec, 6), pc=pc, year=year, massEarth=round(mass, 3), radiusEarth=round(radius, 3), hours=hours, pole=[*pole(n)[:2], 0, round(8640 / hours, 5)])
    if off: q['pcOff'] = off
    if massOff: q['massOff'] = [round(v, 2) for v in massOff]
    if lean is not None: q['lean'] = lean
    if kelvin: q['kelvin'] = kelvin
    if solid: q['dim'] = 1.8 * DIM      # its soil is darker than clouds, its ice is not
    else:
        own = kelvin or round(100 * math.sqrt(mass / MJ)); glows = own > 700; q['dim'] = .001 if glows else DIM
        q['gas'] = dict(massEarth=round(mass, 1), gravityG=round(mass / radius ** 2, 2), fluxEarth=float(f'{eye(own):.4g}') if glows else 1., teqK=3, ownK=own, locked=False, hours=hours)
    return {**q, **more, 'drawn': sorted(d), 'sources': [dict(title=t, url=u) for t, u in sources]}


def rogues():
    return [
        rogue('pso-j318', ('PSO J318.5−22', 'PSO J318.5−22'), hms(21, 14, 8.0256), dms(-1, 22, 51, 35.838), 22.2, 8.3 * MJ, [
            ('Liu et al.: found with Pan-STARRS (2013)', 'https://arxiv.org/abs/1310.0457'), ('Biller et al.: clouds and the turning (2018)', 'https://arxiv.org/abs/1712.03746')],
            year=2013, radius=1.464 * RJ, kelvin=1127, hours=8.45, lean=56, off=[.8, .8], massOff=[.5 * MJ, .5 * MJ], ageMyr=23),
        rogue('simp-j0136', ('SIMP J0136+0933', 'SIMP J0136+0933'), hms(1, 36, 56.56), dms(1, 9, 33, 47.3), 6.12, 12.7 * MJ, [
            ('Gagné et al.: a planetary mass (2017)', 'https://arxiv.org/abs/1705.01625'), ('Kao et al.: its magnetic field (2018)', 'https://arxiv.org/abs/1808.02485'),
            ('McCarthy et al.: clouds and spots with Webb (2024)', 'https://arxiv.org/abs/2411.16577'), ('Nasedkin et al.: heat and aurora (2025)', 'https://arxiv.org/abs/2507.07772')],
            year=2006, radius=1.22 * RJ, kelvin=1243, hours=2.406, lean=80, massOff=[1. * MJ, 1. * MJ], ageMyr=200),
        rogue('kmt-2024-blg-0792', ('KMT-2024-BLG-0792', 'KMT-2024-BLG-0792'), hms(17, 53, 35.82), dms(-1, 29, 51, 55.2), 3050., .219 * MJ, [
            ('Dong et al.: mass and distance from the Earth and from Gaia (2026)', 'https://arxiv.org/abs/2601.00057')],
            year=2024, off=[430., 580.], massOff=[.046 * MJ, .075 * MJ]),
        rogue('ogle-2016-blg-1928', ('OGLE-2016-BLG-1928', 'OGLE-2016-BLG-1928'), hms(18, 1, 31.25), dms(-1, 29, 7, 46.2), 4400., .3, [
            ('Mróz et al.: the shortest microlensing event (2020)', 'https://arxiv.org/abs/2009.12377')],
            year=2016, massOff=[0, 1.7], solid=True, made=('place',)),
    ]


def ground(bin, q):
    """The numbers a solid planet is made from in the page (examples/planet/Imagine.h): a frozen body so far from a star that it gets nothing."""
    ask = {'id': q['id'], 'exoplanet': {'massEarth': q['massEarth'], 'radiusEarth': q['radiusEarth'], 'semiMajorAU': 60, 'rotationHours': q['hours'], 'starTemperatureK': 3000, 'starMassSun': .1, 'starLuminositySun': .001, 'ageGyr': 5, 'pressurePa': 0, 'waterOceans': .3}}
    with tempfile.NamedTemporaryFile('w', suffix='.txt') as f:
        f.write(json.dumps(ask) + '\n'); f.flush()
        run = subprocess.run([str(bin / 'genesis_globe'), '--numbers', f.name], capture_output=True, text=True, encoding='utf-8')
    if not run.stdout.strip(): sys.exit(run.stderr)
    n = json.loads('{' + run.stdout.strip().rstrip(',') + '}')[q['id']]; n['name'] = q['name']['en']
    GROUND.mkdir(exist_ok=True); (GROUND / (q['id'] + '.json')).write_text(json.dumps(n, ensure_ascii=False) + '\n', encoding='utf-8')


def check(all):
    assert len({q['id'] for q in all}) == len(all)
    for q in all:
        assert q['sources'] and q['massEarth'] < 13 * MJ + 60, q['id']                 # heavier ones burn deuterium: brown dwarfs
        if 'gas' in q: assert abs(q['gas']['gravityG'] * 9.80665 / (G * q['massEarth'] * 5.972e24 / (q['radiusEarth'] * 6.371e6) ** 2) - 1) < .02 and q['hours'] > 2, q['id']
        else: assert q['numbers']['make'], q['id']


if __name__ == '__main__':
    all = rogues()
    for q in all:
        if 'gas' in q: continue
        if '--bin' in sys.argv: ground(pathlib.Path(sys.argv[sys.argv.index('--bin') + 1]), q)
        q['numbers'] = json.loads((GROUND / (q['id'] + '.json')).read_text(encoding='utf-8'))
    check(all)
    text = '{"source": "tools/world/rogues.py", "retrieved": "2026-12-23", "rogues": [\n' + ',\n'.join(json.dumps(q, ensure_ascii=False) for q in all) + '\n]}\n'
    if '--check' in sys.argv: sys.exit(0 if OUT.read_text(encoding='utf-8') == text else 'examples/world/rogues.json is not what tools/world/rogues.py gives')
    OUT.write_text(text, encoding='utf-8'); print(len(all), 'planets without a star')
