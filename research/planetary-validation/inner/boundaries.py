"""Laboratory boundary tests plus dimensionless screens. No inferred climate."""
import csv
from io import StringIO
from math import exp
from pathlib import Path
import subprocess
import sys


def melt_ih(t):
    if not 251.165 <= t <= 273.16:
        raise ValueError('IAPWS Ih range')
    terms = [(1195393.37, 3), (80818.3159, 25.75), (3338.26860, 103.75)]
    return 611.657 * (1 + sum(a*(1-(t/273.16)**b) for a,b in terms))


def inverse(p):
    lo, hi = 251.165, 273.16
    assert melt_ih(hi) <= p <= melt_ih(lo)
    for _ in range(60):
        mid = (lo+hi)/2
        if melt_ih(mid) > p:
            lo = mid
        else:
            hi = mid
    return (lo+hi)/2


def nist(t):
    if not 154.26 <= t <= 195.89:
        raise ValueError('Antoine outside fitted range')
    return 1e5*10**(6.81228-1301.679/(t-3.494))


def span(t):
    if not 154.26 <= t <= 216.592:
        raise ValueError('Outside selected range')
    x = 1-t/216.592
    return 517950*exp(216.592/t*(-14.740846*x+2.4327015*x**1.9-5.3061778*x**2.9))


def table(exe):
    buf = StringIO()
    w = csv.writer(buf, lineterminator='\n')
    w.writerow(['test','input','input_unit','reference','result','unit','error','error_unit',
                'ref_min_K','ref_max_K'])
    pressures = (101325, 1000000, 5000000, 10000000)
    query = ''.join(f'4 {p}\n' for p in pressures)
    values = subprocess.check_output([exe], input=query, text=True).splitlines()
    for p, out in zip(pressures, values, strict=True):
        t = inverse(p)
        w.writerow(['H2O SDK-IAPWS', p, 'Pa', f'{t:.7f}', int(out)/1000, 'K',
                    f'{int(out)/1000-t:.7f}', 'K', f'{inverse(p/.98):.7f}', f'{inverse(p/1.02):.7f}'])
    for t in (155,160,170,180,190,195):
        w.writerow(['CO2 Span-Antoine', t, 'K', f'{nist(t):.4f}', f'{span(t):.4f}', 'Pa',
                    f'{100*(span(t)/nist(t)-1):.7f}', 'percent', '', ''])
    return buf.getvalue()


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('Assertions required')
    assert abs(melt_ih(260)/1e6-138.268) < 0.001  # IAPWS verification Table 3
    assert abs(span(194.6855)-101325) < 1
    try:
        nist(150)
    except ValueError:
        pass
    else:
        raise AssertionError('unsafe extrapolation')
    trial = table(sys.argv[1])
    assert trial == table(sys.argv[2])
    if sys.argv[3:] == ['--write']:
        Path('boundaries.csv').write_text(trial)
    assert Path('boundaries.csv').read_text() == trial
    with open('facts.csv') as f:
        objects = {row['name']:row for row in csv.DictReader(f)}
    m, v, r = (objects[k] for k in ('Mercury','Venus','Mars'))
    day = 2*float(m['period_d'])*24
    print('Mercury solar day [h], minus sheet [h]', day, day-float(m['solar_day_h']))
    with open('phases.csv') as f:
        co2 = next(row for row in csv.DictReader(f) if row['name']=='CO2')
    print('Venus T/Tc, P/Pc (pure CO2 screen only)',
          float(v['mean_K'])/float(co2['critical_K']), float(v['P_Pa'])/float(co2['critical_Pa']))
    ps = [float(r['CO2_fraction'])*float(r[k]) for k in ('P_low_Pa','P_Pa','P_high_Pa')]
    assert max(ps) < nist(154.26)
    print('Mars pCO2 [Pa]', ps, 'below NIST fit floor [Pa]', nist(154.26))
