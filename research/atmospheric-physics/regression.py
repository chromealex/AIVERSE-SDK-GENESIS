"""Numerical reproducibility is distinct from agreement with observations."""
import csv
import hashlib
from math import isclose, isfinite
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

here = Path(__file__).resolve().parent
reference = here / 'results'
fresh = Path(sys.argv[1])


def verify(ok, msg):
    if not ok:
        raise ValueError(msg)


for line in (here / 'observations/SHA256SUMS').read_text().splitlines():
    sha, name = line.split()
    verify(hashlib.sha256((here / 'observations' / name).read_bytes()).hexdigest() == sha, name)


def table(file):
    with file.open() as stream:
        return list(csv.reader(stream))


names = ('cases column conservation edges feedback grids height height_errors history '
         'latitude metrics pressure profile seasonal toa').split()
for name in names:
    old, new = [table(root / (name+'.csv')) for root in (reference, fresh)]
    verify(len(new) == len(old) and new[0] == old[0], name)
    for i, (a, b) in enumerate(zip(old[1:], new[1:]), 2):
        verify(len(a) == len(b), name)
        for key, x, y in zip(old[0], a, b):
            if x == y:
                continue
            # Maximum cancellation in a difference of two column enthalpies.
            tol = .0002 if key == 'maxConv_J_m2' else 1e-6
            verify(isclose(float(x), float(y), rel_tol=1e-8, abs_tol=tol), (name, i, key, x, y))
for name in ('profiles', 'energy'):
    ET.parse(fresh / (name+'.svg'))
    verify((fresh / (name+'.svg')).read_bytes() == (reference / (name+'.svg')).read_bytes(), name)
timing = table(fresh / 'timing.csv')[1:]
verify(len(timing) == 40, 'timed experiments')
for name, steps, seconds, micros in timing:
    verify(all(isfinite(float(x)) and float(x) > 0 for x in (steps, seconds, micros)), name)
    verify(isclose(float(micros), float(seconds)*1e6/int(steps), rel_tol=1e-6), name)
print('Verified', len(names), 'numerical tables, two SVGs, observation hashes and timing units')
