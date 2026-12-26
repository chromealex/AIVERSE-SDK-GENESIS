"""A city as a list for examples/world/found.cpp: its plan with streets, squares and walls, and the few forms its houses are built of.
   python3 tools/world/city_found.py PLAN.json CENTRE.txt FORMS_DIR OUT_DIR      then: cd OUT_DIR && world_found list.txt city.bin
PLAN.json: the last of its "plans" is taken (people, streets, squares, gates, walls, metres from the middle of the city). CENTRE.txt: its last line with a comma holds "... LAT,LON".
FORMS_DIR: places.json {forms: [[file, ...]], places: [[?, form, x, y, turn, scale]]} and the blocks of matter it names. Each block goes to OUT_DIR moved so that its walls stand round 0, as x, y of a place are the middle of its plot."""
import json, math, os, struct, sys
import numpy as np

EVER = '-99999 99999'      # the years a thing stands


def block(raw):
    """A block of matter whose walls stand round the middle."""
    b = bytearray(raw); cell, _, _, z0 = struct.unpack_from('<4d', b, 8); nx, ny, nz, runs = struct.unpack_from('<3iI', b, 40)
    w = np.frombuffer(b, '<u4', runs, 56).reshape(-1, 2); cells = np.repeat(w[:, 1], w[:, 0]).reshape(nz, ny, nx) & 255
    above = cells[max(int(round(-z0 / cell)), 0):]
    if not above[above < 255].any(): return b      # bare ground under a skin, which stands round 0 already
    _, y, x = np.nonzero((above > 0) & (above < 255))      # what lies in the ground may be wider than the house
    struct.pack_into('<2d', b, 16, -(x.min() + x.max() + 1) / 2 * cell, -(y.min() + y.max() + 1) / 2 * cell); return b


def ways(plan):
    for x0, y0, x1, y1, wide in (s[:5] for s in plan['streets']): yield f'way {wide:.2f} {2 if wide > 4 else 1} {EVER} {x0} {y0} {x1} {y1}'
    for x, y, turn, a, b in (q[:5] for q in plan['squares']):      # a square is a short way as wide as its shorter side
        c, s = (math.cos(turn), math.sin(turn)) if a >= b else (-math.sin(turn), math.cos(turn)); r = abs(a - b) / 2 + .1
        yield f'way {min(a, b):.2f} 2 {EVER} {x - c * r:.2f} {y - s * r:.2f} {x + c * r:.2f} {y + s * r:.2f}'


def walls(plan):
    gates = [f'{g[0]} {g[1]}' for g in plan['gates']]
    for w in plan['walls']:
        w = [tuple(p) for p in w]; w += [w[0]] if w[0] != w[-1] else []
        yield ' '.join([f'fence 3.6 {EVER} {len(gates)}', *gates, *(f'{x} {y}' for x, y in w)])


def main(plan, centre, forms, out):
    plan = json.load(open(plan))['plans'][-1]; at = [l for l in open(centre).read().splitlines() if ',' in l][-1].split()[1]; lat, lon = at.split(','); found = json.load(open(os.path.join(forms, 'places.json'))); os.makedirs(out, exist_ok=True)
    for k, f in enumerate(found['forms']):
        with open(os.path.join(out, f'm{k}.mass'), 'wb') as o: o.write(block(open(os.path.join(forms, f[0]), 'rb').read()))
    lines = [f'place {lat} {lon} {plan["people"]}', *(f'm{k}.mass {x} {y} {math.degrees(turn):.2f} {EVER} {scale}' for _, k, x, y, turn, scale in found['places']), *ways(plan), *walls(plan)]
    with open(os.path.join(out, 'list.txt'), 'w') as o: o.write('\n'.join(lines))
    print(f'{len(found["places"])} houses of {len(found["forms"])} forms, {len(lines)} lines')


if __name__ == '__main__': main(*sys.argv[1:5]) if len(sys.argv) == 5 else sys.exit(__doc__)
