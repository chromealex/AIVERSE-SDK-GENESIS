"""Run offline native probes in both modes. Keep complete per-point errors."""
from collections import Counter
import csv
from io import StringIO
import math
from pathlib import Path
import statistics
import subprocess
import sys


def read(name):
    with open(name) as f:
        return list(csv.DictReader(f))


def experiment(executable):
    controls = []
    queries = []
    for r in read('saturation.csv'):
        gas = r['name']
        index = ['H2O', 'NH3', 'CH4'].index(gas)
        t = r['temperature_mK']
        queries.append(f'{index} {t}')
        controls.append((gas, t, '', '', 'Pa', r['saturation_Pa']))
    for r in read('seawater.csv'):
        sp, p = r['SP'], r['sea_dbar']
        queries.append(f'3 {sp} {p}')
        controls.append(('sea', '', sp, p, 'K', r['freezing_K']))
    queries.extend(['3 3.999 0', '3 35.001 100', '3 35 500.001'])
    result = subprocess.check_output([executable], input='\n'.join(queries)+'\n',
                                     text=True).splitlines()
    assert result[-3:] == ['rejected']*3
    stream = StringIO()
    w = csv.writer(stream, lineterminator='\n')
    w.writerow(['name','temperature_mK','SP','sea_dbar','unit','reference','sdk','error','error_unit'])
    for row, output in zip(controls, result[:-3], strict=True):
        gas, t, sp, p, unit, reference = row
        x, y = float(reference), float(output)
        assert x > 0 and math.isfinite(y) and y > 0
        delta = y-x if unit == 'K' else 100*(y-x)/x
        w.writerow([gas, t, sp, p, unit, reference, output, f'{delta:.9f}',
                    'K' if unit == 'K' else 'percent'])
    return stream.getvalue()


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('Assertions required')
    assert sys.argv[3:] in ([], ['--write'])
    phases = read('phases.csv')
    assert Counter(r['name'] for r in phases) == Counter('H2O CO2 CH4 NH3 N2 H2 C2H6'.split())
    for r in phases:
        for unit in ('K', 'Pa'):
            assert 0 < float(r['triple_'+unit]) < float(r['critical_'+unit])
    trial = experiment(sys.argv[1])
    assert trial == experiment(sys.argv[2])
    path = Path('phase_errors.csv')
    if sys.argv[3:]:
        path.write_text(trial)
    assert path.read_text() == trial
    rows = read(path)
    expected = dict(H2O=43, NH3=32, CH4=26, sea=16)
    assert Counter(r['name'] for r in rows) == expected
    for name in expected:
        errors = [float(r['error']) for r in rows if r['name']==name]
        print(name, len(errors), 'bias MAE maxAbs', *(round(v, 7) for v in
              [statistics.mean(errors), statistics.mean(map(abs, errors)), max(map(abs, errors))]))
