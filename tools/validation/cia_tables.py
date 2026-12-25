"""Band means of the HITRAN CO2-CO2 collision-induced absorption (Karman et al. 2019
HITRAN CIA update: Gruszka & Borysow 1997 rototranslational, Baranov et al. 2004
fundamental, Stefani et al. 2013 near-IR), cm^5 molecule^-2, on the opacity T grid."""
import sys, json
import numpy as np
from ck_tables import EDGES, T, NB
def read(path):
    blocks = []
    with open(path) as f:
        lines = f.read().splitlines()
    i = 0
    while i < len(lines):
        h = lines[i].split(); i += 1
        if not h: continue
        n, temp = int(h[3]), float(h[4])
        d = np.array([[float(x) for x in lines[i+j].split()[:2]] for j in range(n)]); i += n
        blocks.append((temp, d[:, 0], d[:, 1]))
    return blocks
blocks = read(sys.argv[1])
grid = np.arange(EDGES[0], EDGES[-1], 1.0) + 0.5
# group blocks by spectral range; per range interpolate in T (clamped)
ranges = {}
for temp, nu, k in blocks:
    ranges.setdefault((round(nu[0]), round(nu[-1])), []).append((temp, nu, k))
out = np.zeros((len(T), NB))
for ti, t in enumerate(T):
    total = np.zeros_like(grid)
    for key, bl in ranges.items():
        bl.sort(key=lambda x: x[0])
        temps = np.array([b[0] for b in bl])
        tt = np.clip(t, temps[0], temps[-1])
        j = max(min(np.searchsorted(temps, tt) - 1, len(temps) - 2), 0) if len(temps) > 1 else 0
        def on(b): return np.interp(grid, b[1], b[2], left=0, right=0)
        if len(temps) == 1: total += on(bl[0]); continue
        f = (tt - temps[j]) / (temps[j+1] - temps[j])
        total += (1 - f) * on(bl[j]) + f * on(bl[j+1])
    for b in range(NB):
        sel = (grid >= EDGES[b]) & (grid < EDGES[b+1])
        out[ti, b] = total[sel].mean()
json.dump(out.tolist(), open(sys.argv[2], "w"))
np.set_printoptions(precision=3)
print(out)
