"""Puts the parts of cars.py and things.py together: OUT/things.bin for examples/world/Street.h, in the order of `Thing` in examples/planet/Street.h.

    python3 tools/street/assemble.py PARTS OUT
"""
import pickle
import re
import shutil
import sys
import zlib
from pathlib import Path

import numpy as np

from pack import METAL, WHEEL, write
from cars import CARS
from things import THINGS, size_of

ROOT = Path(__file__).resolve().parents[2]


def main(parts, out):
    names = list(CARS) + [n for n, _ in THINGS]
    code = re.search(r'enum Thing[^{]*\{([^}]*)\}', (ROOT / 'examples/planet/Street.h').read_text()).group(1)
    there = [n.strip().lower() for n in code.split(',')][:-1]
    mine = [{'signalus': 'signalarm'}.get(n.lower(), n.lower()) for n in names]
    if there != mine:
        raise SystemExit(f'the order differs: {[(a, b) for a, b in zip(there, mine) if a != b]}')
    models = []
    for n in names:
        size, details = pickle.load(open(f'{parts}/{n}.part', 'rb'))
        if n in CARS:                         # the axle a corner of a wheel turns about: ((x + 8) / 16, radius)
            r = CARS[n]['wheel'][0]
            for m in details:
                for a in m.parts:
                    p = a['at'] / 1000.
                    for x in CARS[n]['axles']:
                        near = np.hypot(p[..., 0] - x, p[..., 2] - r).max(1) < r * 1.03
                        near &= np.isin(a['made'][:, 0], (WHEEL, METAL)) & (np.abs(p[..., 1]).min(1) > .45)
                        a['made'][near] = WHEEL
                        a['uv'][near] = np.round(np.array([(x + 8) / 16, r]) * 65535)
        models.append((size_of(details[0]), details))
    Path(out).mkdir(parents=True, exist_ok=True)
    write(f'{out}/things.bin', models)
    raw = Path(f'{out}/things.bin').read_bytes()
    Path(f'{out}/things.bin').write_bytes(zlib.compress(raw, 9))       # the page's worker opens it
    for i in range(12):
        shutil.copy(f'{parts}/cars_{i}.webp', f'{out}/{i}.webp')
    print(len(models), 'models', sum(f.stat().st_size for f in Path(out).iterdir()) // 1024, 'KB', Path(f'{out}/things.bin').stat().st_size // 1024, 'KB of models')


if __name__ == '__main__':
    main(*sys.argv[1:3])
