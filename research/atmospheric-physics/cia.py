"""Spectral CIA controls for two independent opacities, outside the coupled RCE."""
import bisect
import csv
import hashlib
import math
from pathlib import Path
import sys

cache = Path(sys.argv[1])
h, c, k = 6.62607015e-34, 299792458., 1.380649e-23


def load(name, count, expected):
    digest = hashlib.sha256()
    spectra = {}
    with (cache / name).open('rb') as f:
        def line():
            b = f.readline()
            digest.update(b)
            return b.split()
        for _ in range(count):
            species, start, end, size, t, *rest = line()
            assert name.startswith(species.decode())
            pairs = [tuple(map(float, line())) for i in range(int(size))]
            nu, alpha = zip(*pairs)
            assert all(a < b for a, b in zip(nu, nu[1:])) and min(alpha) >= 0
            spectra[float(t)] = (nu, alpha)
    if digest.hexdigest() != expected:
        raise ValueError(f'{name} first {count} records SHA256 {digest.hexdigest()}')
    return spectra


def interp(x, grid, values):
    assert grid[0] <= x <= grid[-1]
    i = max(1, bisect.bisect_left(grid, x))
    return values[i-1]+(values[i]-values[i-1])*(x-grid[i-1])/(grid[i]-grid[i-1])


def coefficient(t, nu, data):
    values = [interp(nu, *v) for v in data.values()]
    return interp(t, list(data), values)


def blackbody(t, nu):
    # Flux density per cm^-1. nu is a wavenumber in cm^-1.
    v = nu*100
    return 100*2*math.pi*h*c*c*v**3/math.expm1(h*c*v/(k*t))


def scan(t, pa, hydrogen, spacing):
    molar = 28.0134*(1-hydrogen)+2.016*hydrogen
    scale_cm = 100*8314.462618*t/(9.80665*molar)
    pairs = (pa/(k*t)*1e-6)**2 * scale_cm/2
    total = [0.]*4
    for i in range(round(449/spacing)):
        nu = 1+(i+.5)*spacing
        a = coefficient(t, nu, nn)*pairs*(1-hydrogen)**2
        b = coefficient(t, nu, nh)*pairs*(1-hydrogen)*hydrogen
        surf, air = blackbody(280, nu), blackbody(t, nu)
        for j, tau in enumerate((0, a, b, a+b)):
            total[j] += spacing*(air+(surf-air)*math.exp(-tau))
    bare, n, x, both = total
    assert 0 < both <= min(x, n) <= bare and bare-n-x+both >= -1e-10
    return [*total, n-both, bare-n-x+both]


nh = load('N2-H2_2024.cia', 10, '41b5d57bf0b4982ee9c7d88e274231ea982071e4641dd6ee1a95654c4dca3ef9')
nn = load('N2-N2_2021.cia', 18, '9368e78a1b6cbabd741dfc441bb5b404c3b2410cb5473598bd426df7eefe7510')
output = Path(sys.argv[2])
with (output / 'cia.csv').open('w', newline='') as stream:
    writer = csv.writer(stream, lineterminator='\n')
    writer.writerow('T_K P_Pa x_H2 spacing_cm-1 bare N2_N2 N2_H2 both marginal_H2 overlap'.split())
    for args in [(240, 100000, .01, .1), (240, 100000, .01, .05),
                 (240, 100000, 0, .1), (240, 100000, .05, .1),
                 (240, 50000, .01, .1), (240, 200000, .01, .1),
                 (200, 100000, .01, .1), (220, 100000, .01, .1)]:
        writer.writerow([*args, *(f'{x:.9f}' for x in scan(*args))])
