"""Rebuild independent equation-of-state controls, never fit to SDK output."""
import csv
from pathlib import Path
import re
import sys

import CoolProp
from CoolProp.CoolProp import PropsSI
import gsw

assert CoolProp.__version__ == '7.2.0' and gsw.__version__ == '3.6.20'
assert sys.argv[1:] in ([], ['--write'])
fluids = {
    "H2O": ("Water", "1.1461829"),
    "CO2": ("CarbonDioxide", "1.555991"),
    "CH4": ("Methane", "1.555898"),
    "NH3": ("Ammonia", "5.0128269"),
    "N2": ("Nitrogen", "1.1349047"),
    "H2": ("Hydrogen", "1.3160306"),
    "C2H6": ("Ethane", "1.1859286"),
}


def store(path, rows):
    if sys.argv[1:]:
        with open(path, 'w', newline='') as f:
            w = csv.DictWriter(f, fieldnames=rows[0], lineterminator='\n')
            w.writeheader()
            w.writerows(rows)
    with open(path) as f:
        previous = list(csv.DictReader(f))
    assert len(previous) == len(rows)
    for a, b in zip(previous, rows):
        assert a.keys() == b.keys()
        for k, v in b.items():
            if k.endswith(('_K', '_Pa')):
                assert abs(float(a[k])-float(v)) <= 2e-8*float(v), (k, a[k], v)
            else:
                assert a[k] == str(v)
    print(path, len(rows))


phase = []
for gas, (fluid, doi) in fluids.items():
    tt, pt, tc, pc = [PropsSI(key, fluid) for key in ('Ttriple', 'ptriple', 'Tcrit', 'pcrit')]
    if gas == "H2O":
        pt = 611.657  # IAPWS R14-08 rather than the computed EOS coexistence pressure
    phase.append(dict(name=gas, triple_K=f'{tt:.6f}', triple_Pa=f'{pt:.6f}',
                      critical_K=f'{tc:.6f}', critical_Pa=f'{pc:.3f}', fluid=fluid,
                      source='https://doi.org/10.1063/'+doi,
                      version='CoolProp 7.2.0' + (' + IAPWS R14-08(2011)' if gas=='H2O' else ''),
                      uncertainty='EOS constants, no per-point error supplied by API'))
store('phases.csv', phase)

code = Path('../../../src/Solvents.cpp').read_text()
rows = []
for gas in ('H2O', 'NH3', 'CH4'):
    fluid = fluids[gas][0]
    table = code.split('Point ' + fluid.lower() + '[] = {')[1].split('};')[0]
    grid = [int(x) for x in re.findall(r'\{(\d+),', table)]
    assert len(grid) == {'H2O': 44, 'NH3': 33, 'CH4': 27}[gas]
    for lo, hi in zip(grid, grid[1:]):
        mk = (lo+hi)//2
        p = PropsSI('P', 'T', mk/1000, 'Q', 0, fluid)
        rows.append(dict(name=gas, temperature_mK=mk, saturation_Pa=f'{p:.6f}'))
store('saturation.csv', rows)

ice = []
for p in (0, 100, 250, 500):
    for sp in ((4, 10, 20, 27, 30, 35, 40) if p == 0 else (27, 30, 35)):
        sr = gsw.SR_from_SP(sp)
        k = gsw.t_freezing(sr, p, 0) + 273.15
        ice.append(dict(SP=sp, sea_dbar=p, freezing_K=f'{k:.9f}'))
store('seawater.csv', ice)
