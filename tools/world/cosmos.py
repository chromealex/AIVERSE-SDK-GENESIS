#!/usr/bin/env python3
"""The web of matter from the first hundred million years to today, for the history of the Universe (examples/world/Cosmos.h).

    python3 tools/world/cosmos.py                      computes examples/world/cosmos/web.bin, some ten minutes on four cores
    python3 tools/world/cosmos.py --sky MAP.png        examples/world/cosmos/relic.webp from the map of Planck
    python3 tools/world/cosmos.py --check              the files are whole and agree with the theory (ctest -R world_cosmos_data)

A particle-mesh calculation of cold matter in a box that repeats: 160^3 particles, 320^3 cells, 80 Mpc/h wide, the numbers of Planck 2018,
first waves from the fit of Eisenstein and Hu (1998). It knows gravity only: no gas, no stars. The waves are drawn by chance, so the web is one
of those that could be, not the one around us. Galaxies are put where the first waves had their crests; a crest falls together when its height,
grown by the linear law, reaches 1.686.

MAP.png: temperature of Planck 2018 SMICA (ESA and the Planck Collaboration), the field I_STOKES_INP, whose places behind our Galaxy are filled by its authors, 2048 x 1024, galactic, l = 180 at the left edge and falling to the
right, grey 0..255 for -300..300 microkelvin, smoothed to 12 arc minutes, without the mean and the dipole. The full map lies at
https://irsa.ipac.caltech.edu/data/Planck/release_3/all-sky-maps/maps/component-maps/cmb/ (COM_CMB_IQU-smica_2048_R3.00_full.fits).

web.bin, gzip: "CSM1", uint32 tracers, galaxies, keys; float32 box in Mpc, a displacement of 127 in boxes, then the scale factor and the
growth of every key; for every key four planes of int8 (three displacements, then 16*log2 of the density), each the difference from the key before; tracer i
starts at the point i of the R3 sequence (start() here and in Cosmos.h). The galaxies follow: three planes of uint16 starting place, one of uint8 for the scale
factor of the birth times 255, one of uint8 for the light, then keys as before without the density.
"""
import argparse, gzip, struct, sys
from pathlib import Path
try:
    import numpy as np
except ImportError as e:
    print(e); sys.exit(77)      # skipped, says ctest

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'examples/world/cosmos'
OM, OB, H, NS, S8 = .3153, .0493, .6736, .9649, .8111     # Planck 2018 VI, table 2, TT,TE,EE+lowE+lensing
BOX, CELLS, PARTS = 80., 320, 160                         # Mpc/h
KEYS = [1 / (1 + z) for z in (14, 7, 4, 2.4, 1.3, .55, 0)]
TRACERS, GALAXIES = 160000, 7000
SHAKE = 1 / 24                                            # of the box; the same number stands in Cosmos.h

def E(a): return np.sqrt(OM / a**3 + 1 - OM)
def growth(a):          # of the linear waves, 1 today
    def g(x): s = np.linspace(1e-4, x, 4000); return E(x) * np.trapezoid(1 / (s * E(s))**3, s)
    return g(a) / g(1.)
def slope(a): return (growth(a * 1.001) - growth(a * .999)) / (.002 * a)

def mixed(x):
    x = x.astype(np.uint32); x ^= x >> 16; x *= np.uint32(0x7feb352d); x ^= x >> 15; x *= np.uint32(0x846ca68b); return x ^ x >> 16
def start(n):           # the R3 sequence, even in every beginning of it, each point shaken by a hash of its number: without that rays of rows are seen
    g = 1.2207440846057596; i = np.arange(1, n + 1, dtype=np.float64)[:, None]
    shake = np.stack([mixed(np.arange(n) * 3 + c) for c in range(3)], -1) / 2.**32 - .5
    return (.5 + i * np.array([1 / g, 1 / g**2, 1 / g**3]) + shake * SHAKE) % 1

def power(k):           # Eisenstein and Hu 1998 without the ripples of sound
    om, t = OM * H * H, 2.7255 / 2.7; s = 44.5 * np.log(9.83 / om) / np.sqrt(1 + 10 * (OB * H * H)**.75)
    al = 1 - .328 * np.log(431 * om) * OB / OM + .38 * np.log(22.3 * om) * (OB / OM)**2
    gam = OM * H * (al + (1 - al) / (1 + (.43 * k * H * s)**4)); q = k * t * t / gam
    L = np.log(2 * np.e + 1.8 * q); T = L / (L + (14.2 + 731 / (1 + 62.5 * q)) * q * q); return k**NS * T * T
def sigma(R):           # of balls of R Mpc/h, not yet scaled
    k = np.logspace(-4, 2.5, 6000); x = k * R; w = 3 * (np.sin(x) - x * np.cos(x)) / x**3; return np.sqrt(np.trapezoid(power(k) * (w * k)**2 * k, np.log(k)) / (2 * np.pi**2))

def compute(seed):
    from scipy import fft
    from scipy.ndimage import maximum_filter, map_coordinates
    n, N, f4 = PARTS, CELLS, np.float32; rng = np.random.default_rng(seed); F = dict(workers=-1, overwrite_x=True)
    def waves(m): k = 2 * np.pi / BOX * np.fft.fftfreq(m, 1 / m).astype(f4); return k[:, None, None], k[None, :, None], np.abs(2 * np.pi / BOX * np.fft.rfftfreq(m, 1 / m)).astype(f4)[None, None, :]
    # The first waves, as they would stand today had they only grown by the linear law.
    kx = waves(n); k2 = sum(k * k for k in kx); k2[0, 0, 0] = 1; amp = np.sqrt(power(np.sqrt(k2)) * (S8 / sigma(8))**2 * (n / BOX)**3); amp[0, 0, 0] = 0
    d = fft.rfftn(rng.standard_normal((n, n, n), dtype=f4), workers=-1) * amp
    psi = [fft.irfftn(1j * k / k2 * d, (n,) * 3, **F).astype(f4) for k in kx]
    small = fft.irfftn(d * np.exp(-k2 * .55**2 / 2), (n,) * 3, **F); large = fft.irfftn(d * np.exp(-k2 * 2.2**2 / 2), (n,) * 3, **F)
    top = np.argwhere((small == maximum_filter(small, 3, mode='wrap')) & (small > 1.686)); high = small[tuple(top.T)]; wide = large[tuple(top.T)]
    order = np.argsort(-(high + .6 * wide))[:GALAXIES]; top, high, wide = top[order], high[order], wide[order]
    grid = np.linspace(.001, 1, 400); g = np.array([growth(a) for a in grid]); born = np.interp(1.686 / high, g, grid)
    light = np.clip(.18 + .25 * (high - high.min()) / np.ptp(high) + .5 * np.clip(wide / wide.max(), 0, 1)**1.5 + .1 * rng.random(len(high)), 0, 1)
    # Heavy particles stand on a lattice, tracers without weight on the even sequence, galaxies on their crests.
    q = np.stack(np.meshgrid(*[np.arange(n)] * 3, indexing='ij'), -1).reshape(-1, 3); ts, gs = start(TRACERS), top / n
    q = np.concatenate([q / n, ts, gs]).astype(np.float64); heavy = n**3
    a = 1 / 50; s = np.stack([map_coordinates(p, q.T * n, order=1, mode='grid-wrap') for p in psi], -1) / BOX
    x = q + growth(a) * s; p = (a**3 * E(a) * slope(a) * s).astype(f4); kx = waves(N); k2 = sum(k * k for k in kx) * BOX**2; k2[0, 0, 0] = 1
    def corners(x):
        i = np.floor(x * N).astype(np.int64); r = (x * N - i).astype(f4)
        for c in range(8): b = np.array([c >> 2, c >> 1 & 1, c & 1]); j = (i + b) % N; yield (j[:, 0] * N + j[:, 1]) * N + j[:, 2], np.prod(np.where(b, r, 1 - r), 1)
    def density(x):
        rho = np.zeros(N**3); 
        for j, w in corners(x[:heavy]): rho += np.bincount(j, w, N**3)
        return (rho * (N**3 / heavy)).astype(f4).reshape(N, N, N)
    def pull(x, a):
        k = fft.rfftn(density(x), workers=-1) * (-1.5 * OM / a / k2); k[0, 0, 0] = 0; out = np.zeros_like(p); cs = list(corners(x))
        for c in range(3): f = fft.irfftn(-1j * kx[c] * BOX * k, (N,) * 3, **F).ravel(); out[:, c] = sum(f[j] * w for j, w in cs)
        return out
    keys, dens, stops = [], [], np.unique(np.concatenate([np.linspace(1 / 50**.5, 1, 64)**2, KEYS])); stops = stops[np.concatenate([[True], np.diff(stops) > 1e-9])]
    f = pull(x, a)
    for a, b in zip(stops, stops[1:]):
        m = (a + b) / 2; p += f * ((m - a) / (m * E(m))); x += p * ((b - a) / (m**3 * E(m))); f = pull(x, b); p += f * ((b - m) / (b * E(b))); print(f'a {b:.3f}', flush=True)
        if min(abs(b - k) for k in KEYS) < 1e-7:
            rho = fft.irfftn(fft.rfftn(density(x), workers=-1) * np.exp(-k2 / BOX**2 * .35**2 / 2), (N,) * 3, **F).ravel()
            keys.append((x - q)[heavy:].astype(f4)); dens.append(sum(rho[j] * w for j, w in corners(x[heavy:heavy + TRACERS])))
    return np.array(keys), np.array(dens), (gs, born, light)

def pack(keys, dens, gal):
    unit = np.abs(keys).max() * 1.0001; q = np.round(keys / unit * 127).astype(np.int8); r = np.clip(np.round(16 * np.log2(np.maximum(dens, 1e-3))), -127, 127).astype(np.int8)
    b = b'CSM1' + struct.pack('<3I', TRACERS, len(gal[0]), len(KEYS)) + struct.pack('<2f', BOX / H, unit) + np.array([*KEYS, *map(growth, KEYS)], '<f4').tobytes()
    def planes(k, lo, hi, with_): 
        now = [q[k, lo:hi, c] for c in range(3)] + ([r[k]] if with_ else []); old = [0] * 4 if not k else [q[k - 1, lo:hi, c] for c in range(3)] + ([r[k - 1]] if with_ else [])
        return b''.join((n.astype(np.int16) - o).astype(np.int8).tobytes() for n, o in zip(now, old))      # wraps, and so does the reader
    for k in range(len(KEYS)): b += planes(k, 0, TRACERS, True)
    at, born, light = gal; b += np.round(at * 65535).astype('<u2').T.tobytes() + np.round(np.clip(born, 0, 1) * 255).astype(np.uint8).tobytes() + np.round(light * 255).astype(np.uint8).tobytes()
    for k in range(len(KEYS)): b += planes(k, TRACERS, TRACERS + len(at), False)
    return gzip.compress(b, 9, mtime=0)

def read(b):
    b = gzip.decompress(b); assert b[:4] == b'CSM1'; n, m, k = struct.unpack('<3I', b[4:16]); box, unit = struct.unpack('<2f', b[16:24]); a, g = np.frombuffer(b, '<f4', 2 * k, 24).reshape(2, k); at = 24 + 8 * k
    assert len(b) == at + 4 * n * k + 8 * m + 3 * m * k; t = np.cumsum(np.frombuffer(b, np.int8, 4 * n * k, at).reshape(k, 4, n), 0, dtype=np.int8); at += 4 * n * k
    q = np.frombuffer(b, '<u2', 3 * m, at).reshape(3, m) / 65535; born, light = np.frombuffer(b, np.uint8, 2 * m, at + 6 * m).reshape(2, m) / 255
    return dict(box=box, unit=unit, a=a, growth=g, tracers=t, galaxies=np.cumsum(np.frombuffer(b, np.int8, 3 * m * k, at + 8 * m).reshape(k, 3, m), 0, dtype=np.int8), places=q, born=born, light=light)

def check():
    w = read((OUT / 'web.bin').read_bytes()); t = w['tracers']; bad = []
    def ok(name, v, lo, hi): print(f'{name}: {v:.3f}, wanted {lo} to {hi}'); lo <= v <= hi or bad.append(name)
    s = t[:, :3].astype(float).std((1, 2)) * w['unit'] / 127
    ok('growth of the way from redshift 14 to 4 against the linear law', s[2] / s[0] / (w['growth'][2] / w['growth'][0]), .93, 1.07)
    # The long waves of a box are few, so they are summed one by one; the short ones are an integral.
    norm = (S8 / sigma(8))**2; f = np.fft.fftfreq(24, 1 / 24)**2; k = 2 * np.pi / BOX * np.sqrt(f[:, None, None] + f[:, None] + f).ravel(); k = k[(k > 0) & (k < 2 * np.pi / BOX * 12)]
    few = (power(k) / k**2).sum() / BOX**3; k = np.logspace(np.log10(2 * np.pi / BOX * 12), 2.5, 3000); way = np.sqrt((few + np.trapezoid(power(k) * k, np.log(k)) / (2 * np.pi**2)) * norm / 3) / BOX
    ok('way of matter to today against the linear law', s[-1] / way, .7, 1.25)
    d = 2.**(t[:, 3] / 16.); ok('share of matter in places five times denser than the mean, redshift 14', (d[0] > 5).mean(), 0, .001); ok('the same today', (d[-1] > 5).mean(), .3, .75)
    ok('first galaxy, scale factor', w['born'].min(), .03, .2); ok('galaxies there by today', (w['born'] < 1).mean(), .95, 1)
    try: from PIL import Image
    except ImportError as e: print(e); sys.exit('wrong: ' + ', '.join(bad) if bad else 77)
    m = np.asarray(Image.open(OUT / 'relic.webp').convert('L')).astype(float) * 600 / 255 - 300; area = np.cos((np.arange(len(m)) + .5) / len(m) * np.pi - np.pi / 2)
    ok('spread of the relic light, microkelvin', np.sqrt(np.average((m * m).mean(1), weights=area)), 70, 120); H_, W = m.shape
    y, x = np.mgrid[:H_, :W]; b, l = np.pi / 2 - (y + .5) / H_ * np.pi, np.pi - (x + .5) / W * 2 * np.pi; cb, cl = np.radians(-57), np.radians(209)
    ok('the Cold Spot, microkelvin', m[np.sin(b) * np.sin(cb) + np.cos(b) * np.cos(cb) * np.cos(l - cl) > np.cos(np.radians(3))].mean(), -200, -40)
    if bad: sys.exit('wrong: ' + ', '.join(bad))

if __name__ == '__main__':
    p = argparse.ArgumentParser(); p.add_argument('--check', action='store_true'); p.add_argument('--sky'); p.add_argument('--seed', type=int, default=1380); o = p.parse_args(); OUT.mkdir(exist_ok=True)
    if o.check: check()
    elif o.sky:
        from PIL import Image
        Image.open(o.sky).convert('L').resize((2048, 1024)).convert('RGB').save(OUT / 'relic.webp', quality=82, method=6)
    else: (OUT / 'web.bin').write_bytes(pack(*compute(o.seed)))
