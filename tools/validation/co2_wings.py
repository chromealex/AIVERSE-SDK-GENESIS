"""Correlated-k table of CO2 in a CO2-dominated air: self-broadened lines with the
sub-Lorentzian far wings of Perrin & Hartmann (1989), for ExoplanetOpacity.h `co2self`.

The `co2` table (ck_tables.py) is CO2 diluted in N2: air-broadened Lorentz lines
cut at 25 cm-1, as in the PyRADS line-by-line reference that checks the column on
Earth-like airs. In a thick CO2 air (Venus, Mars, THAI Ben2, the maximum-greenhouse
edge at 8 bar) the lines are broadened by CO2 itself (HITRAN gamma_self, ~1.3 x
gamma_air) and their far wings carry the absorption of the spectral windows. Their
shape there is measured: chi(dnu) times Lorentz, chi = 1 within 3 cm-1, then
exp(-B1 (|dnu|-3)) to 30, exp(-B2 ...) to 120, exp(-B3 ...) beyond, B = alpha +
beta exp(-epsilon T) (Perrin & Hartmann 1989, JQSRT 42, 311, CO2-CO2 coefficients
as tabulated with HELIOS-K: chiPH89__CO2-CO2.dat). Lines are followed to 500 cm-1
from their centre (Kasting-type models, Kopparapu et al. 2013; Wordsworth et al. 2010).
Same grid, line strengths and partition function (Q = T) as PyRADS, so with
--check the air-broadened 25 cm-1 Lorentz table of ck_tables.py is reproduced.

  python3 co2_wings.py <pyrads dir> <out.json> [--check]
Below 10 kPa the lines are Doppler-dominated and far wings do not matter: the
column uses the `co2` table there (the self table is a copy).
"""
import sys, json, time, math
import numpy as np
import numba

EDGES = [10,350,500,560,600,630,660,700,740,780,820,900,980,1100,1250,1500,2000,2200,2500,4000]
G = [0.3, 0.3, 0.2, 0.1, 0.06, 0.03, 0.01]
P = [1e2, 1e3, 1e4, 3e4, 1e5, 3e5, 1e6, 1e7]
T = [150, 200, 250, 300, 350, 400, 500, 700]
NB, NG = len(EDGES) - 1, len(G)
C2 = 1.4387769  # cm K
CHI = dict(s1=3.0, s2=30.0, s3=120.0, b1=(0.0888, -0.160, 0.00410), b2=(0.0, 0.0526, 0.00152), b3=(0.0232, 0.0, 0.0))

def lines(pyrads):
    path = pyrads + "/DATA/HITRAN_DATA/HITRAN2016/ThermalOnly_0-5000cm.MainIsotopesOnly/02_hit16.par"
    nu, s, ga, gs, el, n = [], [], [], [], [], []
    for L in open(path):
        if L[2] != "1": continue
        nu.append(float(L[3:15])); s.append(float(L[15:25])); ga.append(float(L[35:40])); gs.append(float(L[40:45]))
        el.append(float(L[45:55])); n.append(float(L[55:59]))
    S = 0.1 * 6.022136736e23 / 44.0 * np.array(s)     # m2/kg cm-1, as PyRADS
    return np.array(nu), S, np.array(ga), np.array(gs), np.array(el), np.array(n)

@numba.njit(parallel=True, cache=True)
def kernel(nu, S, gam, el, texp, p_atm, T, start, dn, ngrid, cut, chi, s1, s2, s3, b1, b2, b3, rows):
    # each thread fills its own copy (rows = threads); lines are split between them
    out = np.zeros((rows, ngrid))
    nl = nu.size
    for r in numba.prange(rows):
        for i in range(r, nl, rows):
            g = gam[i] * p_atm * (296.0 / T) ** texp[i]
            tf = math.exp(-C2 * el[i] * (1 / T - 1 / 296.0))
            tf1 = (1 - math.exp(-C2 * nu[i] / T)) / (1 - math.exp(-C2 * nu[i] / 296.0))
            st = S[i] * (296.0 / T) * tf * tf1
            iw = int(ngrid * (nu[i] - start) / (ngrid * dn))
            ns = int(cut / dn)
            i1 = max(0, iw - ns); i2 = min(ngrid - 1, iw + ns)
            if i2 <= 0: continue
            for j in range(i1, i2):
                d = (j - iw) * dn
                v = st * g / (math.pi * (d * d + g * g))
                if chi:
                    a = abs(d)
                    if a > s1:
                        if a <= s2: v *= math.exp(-b1 * (a - s1))
                        elif a <= s3: v *= math.exp(-b1 * (s2 - s1) - b2 * (a - s2))
                        else: v *= math.exp(-b1 * (s2 - s1) - b2 * (s3 - s2) - b3 * (a - s3))
                out[r, j] += v
    return out.sum(axis=0)

def spectrum(L, p, t, self_broadened, chi, cut):
    nu, S, ga, gs, el, n = L
    dn = 0.01
    grid = np.arange(EDGES[0], EDGES[-1], dn) + dn / 2
    B = lambda c: c[0] + c[1] * math.exp(-c[2] * t)
    k = kernel(nu, S, gs if self_broadened else ga, el, n, p / 1.013e5, float(t), float(EDGES[0]), dn, grid.size,
               cut, chi, CHI["s1"], CHI["s2"], CHI["s3"], B(CHI["b1"]), B(CHI["b2"]), B(CHI["b3"]), numba.get_num_threads())
    return grid, np.maximum(k, 0)

def gpoints(n, k):
    out = np.zeros((NB, NG))
    cw = np.concatenate([[0], np.cumsum(G)])
    for b in range(NB):
        kb = np.sort(k[(n >= EDGES[b]) & (n < EDGES[b + 1])])
        m = kb.size
        for g in range(NG):
            i0, i1 = int(round(cw[g] * m)), max(int(round(cw[g + 1] * m)), int(round(cw[g] * m)) + 1)
            out[b, g] = kb[i0:i1].mean()
    return out

if __name__ == "__main__":
    L = lines(sys.argv[1])
    check = "--check" in sys.argv
    data = {}
    for p in P:
        for t in T:
            if p < 1e4 and not check: continue
            t0 = time.time()
            n, k = spectrum(L, p, t, not check, not check, 25.0 if check else 500.0)
            data["%g %g" % (p, t)] = gpoints(n, k).tolist()
            print(p, t, "%.1f s" % (time.time() - t0), flush=True)
            if check and p >= 1e5: break
        if check and p >= 1e5: break
    json.dump(data, open(sys.argv[2], "w"))
