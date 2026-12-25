"""Puts the parts of cars.py and things.py together: OUT/things.bin for examples/world/Street.h, in the order of `Thing` in examples/planet/Street.h.

    python3 tools/street/assemble.py PARTS OUT
    python3 tools/street/assemble.py --patch OUT name [name ...]
"""
import pickle
import re
import shutil
import struct
import sys
import zlib
from pathlib import Path

import numpy as np

from pack import METAL, WHEEL, write
from cars import CARS
from things import THINGS, size_of

ROOT = Path(__file__).resolve().parents[2]


def patch(out, names):
    """Makes the named things anew inside OUT/things.bin, or puts them at its end; the rest stays as it is, no parts are needed."""
    file = Path(f'{out}/things.bin')
    raw = zlib.decompress(file.read_bytes())
    n = struct.unpack_from('<I', raw, 4)[0]
    at = 8 + 44 * n
    all_ = []
    for i in range(n):
        h = raw[8 + 44 * i:52 + 44 * i]
        size = sum(a * 20 + (b * 2 + 3 & ~3) for a, b in struct.iter_unpack('<2I', h[12:]))
        all_.append((h, raw[at:at + size]))
        at += size
    order = list(CARS) + [k for k, _ in THINGS]
    for k in names:
        details = [dict(THINGS)[k](d) for d in range(4)]
        h, data = struct.pack('<3f', *size_of(details[0])), b''
        for m in details:
            a, b, points, corners = m.packed()
            h += struct.pack('<2I', points, corners)
            data += a + b + b'\0' * (-len(b) % 4)
        i = order.index(k)
        if i > len(all_):
            raise SystemExit(f'{k} comes after things that are not there yet')
        all_[i:i + 1] = [(h, data)]
        print(k, [round(v, 2) for v in size_of(details[0])], [len(m) for m in details])
    file.write_bytes(zlib.compress(b'GST2' + struct.pack('<I', len(all_)) + b''.join(h for h, _ in all_) + b''.join(d for _, d in all_), 9))
    print(len(all_), 'models', file.stat().st_size // 1024, 'KB')


def main(parts, out):
    names = list(CARS) + [n for n, _ in THINGS]
    code = re.search(r'enum Thing[^{]*\{([^}]*)\}', (ROOT / 'examples/planet/Street.h').read_text()).group(1)
    there = [n.strip().lower() for n in code.split(',') if '=' not in n][:-1]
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
    patch(sys.argv[2], sys.argv[3:]) if sys.argv[1] == '--patch' else main(*sys.argv[1:3])
