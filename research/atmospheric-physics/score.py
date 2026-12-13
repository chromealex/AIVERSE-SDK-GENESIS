"""Reproduce the registered comparisons from the supplied observational tables."""
import csv
import math
import sys
from pathlib import Path
from statistics import mean

HERE = Path(__file__).resolve().parent
OUT = Path(sys.argv[1])
OBS = HERE / 'observations'


def rows(path):
    with path.open() as stream:
        return list(csv.DictReader(stream))


def write(name, header, data):
    with (OUT / (name + '.csv')).open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow(header.split())
        for record in data:
            writer.writerow([f'{x:.8f}' if isinstance(x, float) else x for x in record])


def weighted(series):
    return sum(x*w for x, w in series) / sum(w for _, w in series)


def average(group, field):
    return weighted([(float(r[field]), float(r['days'])) for r in group])


def key(row):
    return int(row['month']), int(row['zone'])


cases = rows(OUT / 'cases.csv')
zonal = rows(OUT / 'seasonal.csv')
sources = rows(OBS / 'zones.csv')
glob = rows(OBS / 'global.csv')
ceres = next(r for r in rows(HERE.parent / 'radiative-benchmark' / 'ceres.csv')
             if r['edition'] == '4.1' and r['sky'] == 'all')
groups = {name: [r for r in zonal if r['test'] == name]
          for name in sorted(set(r['test'] for r in zonal))}
model = {key(r): r for r in groups['zones12']}
obs = {key(r): r for r in sources}
months = range(1, 13)
bands = range(12)
assert set(model) == set(obs) == {(m, i) for m in months for i in bands}
assert len(glob) == 12 and sum(int(r['days']) for r in glob) == 3652
grid = []
for name, group in groups.items():
    values = [average(group, k) for k in
              'S_W_m2 R_W_m2 L_W_m2 N_W_m2 CREsw CRElw skin_K lowest_K height_m ice_ocean'.split()]
    assert abs(values[0]-340) < 1e-7 and abs(values[0]-sum(values[1:4])) < 1e-7
    grid.append([name, *values])
write('grids', 'test S R OLR N CREsw CRElw skin_K lowest_K height_m ice_ocean', grid)
earth = cases[0]
assert earth['test'] == 'earth'
simple = [float(earth[k]) for k in 'S_W_m2 R_W_m2 L_W_m2 N_W_m2 CREsw CRElw'.split()]
errors = []
for name, *values in [['earth', *simple], *grid]:
    pairs = list(zip('SWdown SWup LWup netDown CRE_SW CRE_LW'.split(), values[:6]))
    for field, value in pairs + [('CRE_net', sum(values[4:6]))]:
        ref = float(ceres[field])
        errors.append([name, field, value, ref, value-ref])
write('toa', 'test flux model_W_m2 CERES_W_m2 bias_W_m2', errors)

metrics = []


def score(field, source, scale, pairs, missing=0):
    bias, mae, mse = [weighted([(fn(x-y), w) for x, y, w in pairs])
                      for fn in (float, abs, lambda x: x*x)]
    metrics.append([field, source, scale, len(pairs), missing,
                    weighted([(x, w) for x, _, w in pairs]),
                    weighted([(y, w) for _, y, w in pairs]), bias, mae, math.sqrt(mse)])


lat = []
for field, target in [('skin_K', 'skin_K'), ('lowest_K', 'air2m_K')]:
    score(field, 'NCEP', 'month_zone', [
        (float(model[k][field]), float(o[target]), int(o['days'])) for k, o in obs.items()])
    annual, ranges = [], []
    for i in bands:
        mrows, orows = [[src[m, i] for m in months] for src in (model, obs)]
        tm, to = [[float(r[k]) for r in group] for k, group in ((field, mrows), (target, orows))]
        x, y = [weighted(list(zip(series, [int(r['days']) for r in orows]))) for series in (tm, to)]
        a, b = max(tm)-min(tm), max(to)-min(to)
        annual.append((x, y, 1))
        ranges.append((a, b, 1))
        lat.append([field, i, math.degrees(math.asin((i+.5)/6-1)), x, y, x-y, a, b, a-b])
    score(field, 'NCEP', 'annual_zone', annual)
    score(field, 'NCEP', 'range_zone', ranges)
    for source, ref in [('NCEP', target)] + ([('ERA5', 'era5_2m_K')] if field == 'lowest_K' else []):
        pairs = [(mean(float(model[int(r['month']), i][field]) for i in bands),
                  float(r[ref]), int(r['days'])) for r in glob]
        score(field, source, 'month_global', pairs)
        x, y, _ = zip(*pairs)
        score(field, source, 'range_global', [(max(x)-min(x), max(y)-min(y), 1)])
write('latitude', 'field zone lat_deg model_K NCEP_K bias_K range_model_K range_NCEP_K range_bias_K', lat)

profiles = {k: [] for k in model}
for r in rows(OUT / 'pressure.csv'):
    profiles[key(r)].append((float(r['p_Pa'])/100, float(r['air_K'])))
assert all(len(p) == 24 and all(a[0] > b[0] for a, b in zip(p, p[1:])) for p in profiles.values())


def interpolate(profile, p):
    for (p0, t0), (p1, t1) in zip(profile, profile[1:]):
        if p0 >= p >= p1:
            return t0 + (t1-t0)*math.log(p/p0)/math.log(p1/p0)
    return None


refprof = rows(OBS / 'profile.csv')
curve, pairs = [], []
levels = sorted({int(r['pressure_hPa']) for r in refprof}, reverse=True)
assert len(levels) == 17
for p in levels:
    ref = [r for r in refprof if int(r['pressure_hPa']) == p]
    assert len(ref) == 12
    y = weighted([(float(r['air_K']), float(r['days'])*float(r['coverage'])) for r in ref])
    calc = [(interpolate(profiles[int(r['month']), i], p), int(r['days'])) for r in ref for i in bands]
    valid = [(x, w) for x, w in calc if x is not None]
    x = delta = ''
    if len(valid) == 144:
        x = weighted(valid)
        pairs.append((x, y, 1))
        delta = x-y
    curve.append([p, len(valid), average(ref, 'coverage'), x, y, delta])
score('air_K', 'NCEP', 'profile_level', pairs, len(levels)-len(pairs))
write('profile', 'hPa month_zone_pairs NCEP_coverage model_K NCEP_K bias_K', curve)
write('metrics', 'field source scale n missing model_K reference_K bias_K MAE_K RMSE_K', metrics)

# Secondary sensitivity after inspecting the height. Do not replace the
# preregistered lowest-level comparison or estimate roughness from errors.
diagnostic = []
for r in groups['zones12']:
    z, skin, air = [float(r[k]) for k in ('height_m', 'skin_K', 'lowest_K')]
    assert z > 2
    for z0 in (.0001, .01, .1):
        ratio = math.log1p(2/z0)/math.log1p(z/z0)
        t2 = skin+(air-skin+9.80665*z/1004.736936)*ratio-2*9.80665/1004.736936
        diagnostic.append([*key(r), z0, t2])
write('height', 'month zone z0h_m T2approx_K', diagnostic)
metrics.clear()
for z0 in (.0001, .01, .1):
    values = {(m, i): t for m, i, rough, t in diagnostic if rough == z0}
    label = f'T2_z0h_{z0}'
    score(label, 'NCEP', 'month_zone', [
        (values[k], float(o['air2m_K']), int(o['days'])) for k, o in obs.items()])
    score(label, 'ERA5', 'month_global', [
        (mean(values[int(r['month']), i] for i in bands), float(r['era5_2m_K']), int(r['days']))
        for r in glob])
write('height_errors', 'field source scale n missing model_K reference_K bias_K MAE_K RMSE_K', metrics)
