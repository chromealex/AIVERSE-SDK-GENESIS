"""Absorption tables for transit spectra: writes src/ExoplanetSpectrumTables.h.

  python3 spectrum_tables.py <hitran par dir> <HITRAN cia dir> <BT-Settl dir> <src/ExoplanetUltraviolet.h> <out.h>

Lines: HITRAN 2012 (github.com/nzhagen/hitran, par/, unpacked), natural isotopes,
air broadened, Voigt, cut at 25 cm-1,
partition sums of TIPS (hitran-api). A geometric grid of 1e6 points per e-fold resolves the
Doppler cores. In every band the sorted k is sampled at 8 quadrature points
(4 Gauss points in g < 0.9, 4 above). Collision pairs: HITRAN CIA files
(github.com/storyofthewolf/ExoRT, data/cia/raw); stars: BT-Settl
(there, data/solar/raw). Needs numpy, numba, hitran-api. About a minute on 4 cores.
The water continuum is left out: it does not show at the heights a transit sees
(spectrum_lbl.py --continuum).
"""
import os, re, sys
import numpy as np, numba as nb

GASES = ["H2O", "CO2", "O3", "N2O", "CO", "CH4", "O2"]
IDS = {"H2O": 1, "CO2": 2, "O3": 3, "N2O": 4, "CO": 5, "CH4": 6, "O2": 7}
MOLAR = {"H2O": 18.0, "CO2": 44.0, "O3": 48.0, "N2O": 44.0, "CO": 28.0, "CH4": 16.0, "O2": 32.0}
P = [1.0, 10.0, 100.0, 1e3, 1e4, 1e5]
T = [130.0, 180.0, 240.0, 310.0]
RG = 1e6
C2 = 1.4387769

def edges():
    a = np.exp(np.linspace(np.log(0.6), np.log(5.3), int(round(np.log(5.3/0.6)*60))+1))
    b = np.exp(np.linspace(np.log(5.3), np.log(17.0), int(round(np.log(17/5.3)*30))+1))
    return np.concatenate([a, b[1:]])                      # um, rising
EDGES = edges()
NU0, NU1 = 1e4/EDGES[-1], 1e4/EDGES[0]
N = int(np.log(NU1/NU0)*RG)
def quadrature():
    x, w = np.polynomial.legendre.leggauss(4)
    return np.concatenate([0.45*(x+1), 0.9+0.05*(x+1)]), np.concatenate([0.45*w, 0.05*w])
GX, GW = quadrature()

def lines(path):
    """nu, S, gamma_air, E, n_air, shift, isotopologue."""
    raw = np.fromfile(path, dtype="S1")
    width = int(np.argmax(raw == b"\n"))+1
    raw = raw.reshape(-1, width)
    col = lambda a, b: np.char.strip(raw[:, a:b].copy().view("S%d" % (b-a)).ravel())
    iso = np.array([{b"0": 10, b"A": 11, b"B": 12}.get(c) or int(c) for c in col(2, 3)])
    f = lambda a, b: col(a, b).astype(float)
    o = [f(3, 15), f(15, 25), f(35, 40), f(45, 55), f(55, 59), f(59, 67), iso]
    keep = (o[0] > NU0-25) & (o[0] < NU1+25)
    return [x[keep] for x in o]

@nb.njit(fastmath=True)
def voigt(x, y):
    """Re w(x+iy), Humlicek 1982."""
    t = complex(y, -x); s = abs(x)+y
    if s >= 15: return (t*0.5641896/(0.5+t*t)).real
    if s >= 5.5:
        u = t*t; return (t*(1.410474+u*0.5641896)/(0.75+u*(3+u))).real
    if y >= 0.195*abs(x)-0.176:
        return ((16.4955+t*(20.20933+t*(11.96482+t*(3.778987+t*0.5642236))))/(16.4955+t*(38.82363+t*(39.27121+t*(21.69274+t*(6.699398+t)))))).real
    u = t*t
    return (np.exp(u)-t*(36183.31-u*(3321.9905-u*(1540.787-u*(219.0313-u*(35.76683-u*(1.320522-u*0.56419))))))/(32066.6-u*(24322.84-u*(9022.228-u*(2186.181-u*(364.2191-u*(61.57037-u*(1.841439-u)))))))).real

STEP = 0.2                                                 # cm-1, wings
@nb.njit(parallel=True, fastmath=True)
def absorb(nu0, S, gl, gd, plinth, lo, n, threads):
    """k on the geometric grid: wings on a coarse grid, cores on the fine one."""
    m = int((lo*np.exp(n/RG)-lo+60)/STEP)+2
    coarse = np.zeros((threads, m)); fine = np.zeros((threads, n), dtype=np.float32)
    base = lo-30
    for t in nb.prange(threads):
        for i in range(t, nu0.size, threads):
            v, g, d, s = nu0[i], gl[i], gd[i], S[i]
            core = min(max(20*g, 12*d, 1.5), 24.0); c2 = core*core
            edge = g/np.pi/(625.0+g*g) if plinth else 0.0
            j0 = max(int(np.ceil((v-25-base)/STEP)), 0); j1 = min(int((v+25-base)/STEP), m-1)
            for j in range(j0, j1+1):
                x2 = (base+j*STEP-v)**2
                coarse[t, j] += s*(g/np.pi/(max(x2, c2)+g*g)-edge)
            if v+core <= lo: continue
            a0 = max(int(np.log(max(v-core, lo)/lo)*RG)+1, 0); a1 = min(int(np.log((v+core)/lo)*RG), n-1)
            top = g/np.pi/(c2+g*g); y = 0.8325546*g/d; norm = s*0.4697186/d
            x = lo*np.exp(a0/RG); q = np.exp(1/RG); near = 40*d
            for a in range(a0, a1+1):
                dx = x-v
                if abs(dx) > near or y > 30: fine[t, a] += s*(g/np.pi/(dx*dx+g*g)-top)
                else: fine[t, a] += norm*voigt(0.8325546*dx/d, y)-s*top
                x *= q
    return coarse, fine

@nb.njit(parallel=True)
def total(coarse, fine, lo):
    n = fine.shape[1]; out = np.empty(n, dtype=np.float32); c = np.zeros(coarse.shape[1])
    for t in range(coarse.shape[0]): c += coarse[t]
    for a in nb.prange(n):
        x = (lo*np.exp(a/RG)-lo+30)/STEP; j = int(x); w = x-j
        v = c[j]*(1-w)+c[j+1]*w
        for t in range(fine.shape[0]): v += fine[t, a]
        out[a] = max(v, 0.0)
    return out

def spectrum(gas, L, p, t, Q):
    nu, S, g, E, na, sh, iso = L
    q = np.array([Q(iso_, t) for iso_ in range(13)])[iso]
    s = S*q*np.exp(-C2*E*(1/t-1/296))*(1-np.exp(-C2*nu/t))/(1-np.exp(-C2*nu/296))
    atm = p/101325
    return total(*absorb(nu+sh*atm, s, g*atm*(296/t)**na, nu*3.581163e-7*np.sqrt(t/MOLAR[gas]), False, NU0, N, nb.get_num_threads()), NU0)

def partition(gas):
    from hapi import partitionSum
    memo = {}
    def Q(i, t):
        if i == 0: return np.nan
        if (i, t) not in memo:
            try: memo[i, t] = partitionSum(IDS[gas], i, 296.0)/partitionSum(IDS[gas], i, t)
            except Exception: memo[i, t] = Q(1, t)
        return memo[i, t]
    return Q

def bands(k):
    """Quadrature samples of the sorted k per band (bands in rising wavelength)."""
    out = np.empty((len(EDGES)-1, 8))
    for b in range(len(EDGES)-1):
        i0, i1 = (int(max(np.log(1e4/EDGES[b+s]/NU0)*RG, 0)) for s in (1, 0))
        s = np.sort(k[i0:min(i1, N)]); out[b] = np.interp(GX*s.size-0.5, np.arange(s.size), s)
    return out

def cia(folder):
    """cm5 per molecule2 per band at ~200 and ~296 K: name -> (2, bands)."""
    sets = {"N2-N2": "N2-N2_2011.cia", "O2-O2": "O2-O2_2018b.cia", "O2-N2": "O2-N2_2021.cia", "CO2-CO2": "CO2-CO2_2018.cia"}
    out = {}
    for name, file in sets.items():
        blocks, cur = [], None
        for l in open(os.path.join(folder, file)):
            f = l.split()
            if re.match(r"^\s*[A-Z]+\d?-[A-Z]", l): cur = [float(f[1]), float(f[2]), float(f[4]), []]; blocks.append(cur)
            elif len(f) >= 2: cur[3].append((float(f[0]), float(f[1])))
        res = np.zeros((2, len(EDGES)-1))
        for b in range(len(EDGES)-1):
            n = np.linspace(1e4/EDGES[b+1], 1e4/EDGES[b], 60)
            for k, t in enumerate((200.0, 296.0)):
                # Among files covering a wavenumber, the one measured nearest in temperature.
                y = np.zeros(60); best = np.full(60, 1e9)
                for lo, hi, tt, d in blocks:
                    a = np.array(d); sel = (n >= a[0, 0]) & (n <= a[-1, 0]) & (abs(tt-t) < best)
                    y[sel] = np.interp(n[sel], a[:, 0], a[:, 1]); best[sel] = abs(tt-t)
                res[k, b] = max(y.mean(), 0)
        out[name] = res
    return out

def ozone(header):
    """O3 above 7000 cm-1 (Chappuis band) from the photochemistry's cross sections, cm2 per band."""
    text = open(header).read()
    grab = lambda name: np.array([float(x) for x in re.search(name+r"\[[^=]*=\{([^}]*)\}", text).group(1).split(",")])
    edge, o3 = grab("edgeNm"), grab("o3"); mid = 0.5*(edge[1:]+edge[:-1])
    return np.array([np.interp(np.linspace(a, b, 20)*1e3, mid, o3, right=0).mean() for a, b in zip(EDGES[:-1], EDGES[1:])])

STARS = [2600, 3000, 3300, 3700, 4000]
def star(folder, teff):
    """BT-Settl photons / cm2 / s per band at the star's surface."""
    d = np.loadtxt(os.path.join(folder, "bt-settl_%d_logg4.5_FeH0.txt" % teff), comments="#")
    w, i = np.unique(d[:, 0], return_index=True); f = d[i, 1]
    total_ = np.trapezoid(f, w)/(5.670374e-5*teff**4)
    if abs(total_-1) > 0.05: raise SystemExit("star %d K: %.3f of sigma T^4" % (teff, total_))
    ph = f*w*1e-8/1.98644586e-16
    c = np.concatenate([[0], np.cumsum(0.5*(ph[1:]+ph[:-1])*np.diff(w))])
    return np.diff(np.interp(EDGES*1e4, w, c))

def write(dest, table, pairs, o3, stars):
    first, rows = [], []
    for gas in GASES:
        r = table[gas]; idx = []
        for b in range(len(EDGES)-1):
            if r[b].max() < 1e-28: idx.append(-1); continue       # never opaque, even along a limb of the pure gas at 1 bar
            idx.append(len(rows)); rows.append(np.clip(np.round(100*(np.log10(np.maximum(r[b], 1e-34))+25)), -900, 1500).astype(int).ravel())
        first.append(idx)
    num = lambda a: ",".join("%.4g" % x for x in a)
    o = open(dest, "w")
    o.write("""#pragma once
// Absorption tables of the transit spectra (ExoplanetSpectrum.h). Generated by
// tools/validation/spectrum_tables.py; do not edit.
// k: 100 * (log10 of cm2 per molecule + 25) per gas and band, by pressure, temperature
// and quadrature point of the sorted k (weights gw). Lines HITRAN 2012 (Rothman et al.
// 2013), air broadened, Voigt, cut at 25 cm-1, TIPS partition sums (Gamache et al. 2021).
// pairs: collision-induced absorption, cm5 per molecule2, at 200 and 296 K (HITRAN CIA,
// Karman et al. 2019). ozoneVisible: cm2 (JPL 19-5). starPhotons: BT-Settl
// (Allard et al. 2012), log g 4.5, solar metals, photons / cm2 / s per band at the star's surface.
namespace aiverse::genesis::exoplanet::spectrum::table {
enum Gas : int { %s, gases };
inline constexpr const char* names[gases]={%s};
inline constexpr int bands=%d, pressures=%d, temperatures=%d, points=8, rows=%d, stars=%d;
""" % (", ".join(GASES), ",".join('"%s"' % g for g in GASES), len(EDGES)-1, len(P), len(T), len(rows), len(STARS)))
    o.write("inline constexpr double edgeUm[bands+1]={%s};\n" % ",".join("%.6g" % x for x in EDGES))
    o.write("inline constexpr double pressurePa[pressures]={%s};\ninline constexpr double temperatureK[temperatures]={%s};\n" % (num(P), num(T)))
    o.write("inline constexpr double gw[points]={%s};\n" % ",".join("%.8g" % x for x in GW))
    o.write("inline constexpr short first[gases][bands]={\n%s};\n" % ",\n".join("{"+",".join(map(str, i))+"}" for i in first))
    o.write("enum Pair : int { %s, pairKinds };\n" % ", ".join(n.replace("-", "_") for n in pairs))
    o.write("inline constexpr double pairs[pairKinds][2][bands]={\n%s};\n" % ",\n".join("{{"+"},{".join(num(x) for x in v)+"}}" for v in pairs.values()))
    o.write("inline constexpr double ozoneVisible[bands]={%s};\n" % num(o3))
    o.write("inline constexpr double starK[stars]={%s};\ninline constexpr double starPhotons[stars][bands]={\n%s};\n" % (num(STARS), ",\n".join("{"+num(s)+"}" for s in stars)))
    o.write("inline constexpr short k[rows][pressures*temperatures*points]={\n%s};\n}\n" % ",\n".join("{"+",".join(map(str, r))+"}" for r in rows))
    o.close(); print(len(rows), "rows,", os.path.getsize(dest), "bytes")

if __name__ == "__main__":
    par, ciadir, starsdir, uvh, dest = sys.argv[1:6]
    table = {}
    for gas in GASES:
        L = lines(os.path.join(par, "%02d_hit12.par" % IDS[gas])); Q = partition(gas)
        res = np.zeros((len(EDGES)-1, len(P), len(T), 8))
        for i, p in enumerate(P):
            for j, t in enumerate(T):
                k = spectrum(gas, L, p, t, Q); res[:, i, j] = bands(k)
        table[gas] = res; print(gas, L[0].size, "lines", flush=True)
    write(dest, table, cia(ciadir), ozone(uvh), [star(starsdir, t) for t in STARS])
