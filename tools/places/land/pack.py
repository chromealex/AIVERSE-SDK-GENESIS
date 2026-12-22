"""Writes a place for the viewer: pack.py NAME OUT_FOLDER [details]. Every square of the ground becomes a model of the Landmarks layer, <name><n>-<detail>.bin
(the format is in tools/landmarks/pack.py), and the table of squares goes to examples/planet/<Name>Squares.inc."""
import importlib
import json
import math
import os
import sys
import time
from concurrent.futures import ProcessPoolExecutor

from lay import HERE, Lay

sys.path.insert(0, str(HERE.parent.parent / 'landmarks'))
import models  # noqa: E402


def grow(job):
    name, folder, d = job; t = time.time(); M = importlib.import_module(name); L = Lay(d); M.grown(L, M.survey()); out = {}
    for k, a in L.parts(M.GROUND()):
        out[k] = models.write(f'{folder}/{name}.{k[0]}.{k[1]}-{d}.bin', *a, coarse=True)
    print(name, d, len(out), 'squares', sum(v[1] for v in out.values()), 'triangles', '%.1f MB' % (sum(v[2] for v in out.values()) / 1e6), '%.0f s' % (time.time() - t), flush=True); return d, sorted(out), L.square


if __name__ == '__main__':
    name, folder = sys.argv[1:3]; details = [int(v) for v in sys.argv[3:]] or [0, 1, 2, 3, 4]; os.makedirs(folder, exist_ok=True)
    with ProcessPoolExecutor(3) as pool:
        done = {d: (k, s) for d, k, s in pool.map(grow, [(name, folder, d) for d in details])}
    if len(details) == 5:
        M = importlib.import_module(name); keys = sorted(set.intersection(*(set(k) for k, _ in done.values()))); side = done[0][1]
        for p in os.listdir(folder):      # numbers instead of squares; what has not all five details goes
            if p.startswith(name + '.'):
                k = tuple(int(v) for v in p[:-6].split('.')[1:]); os.replace(f'{folder}/{p}', f'{folder}/{name}{keys.index(k)}-{p[-5]}.bin') if k in keys else os.remove(f'{folder}/{p}')
        for p in os.listdir(folder):
            n = p[len(name):-6]
            if p.startswith(name) and n.isdigit() and int(n) >= len(keys):
                os.remove(f'{folder}/{p}')
        rows = []
        for i, k in enumerate(keys):
            x, y = (k[0] + .5) * side, (k[1] + .5) * side; la = M.PLACE[0] + y / M.KY; rows.append(f'    Landmark{{"{name}{i}",{la:.7f},{M.PLACE[1] + x / M.KX:.7f},0,0,-1.f}},')
        (HERE / f'../../../examples/planet/{name.capitalize()}Squares.inc').write_text(f'    // tools/places/land/pack.py {name}\n' + '\n'.join(rows) + '\n'); print(len(keys), 'squares')
