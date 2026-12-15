"""Collision-induced absorption of the pairs N2-N2, N2-H2, H2-H2, CO2-H2,
CO2-CH4 and N2-CH4 on the column's 19 bands, as a small k-distribution per band
(ExoplanetPairs.h). Inputs are the HITRAN CIA files (Richard et al. 2012;
Karman et al. 2019 for the format) as mirrored in github.com/storyofthewolf/ExoRT
data/cia/raw (hitran.org is not reachable from the cloud):
  N2-N2_2011.cia   rototranslational 0-554 cm-1 40-400 K (Borysow & Frommhold
                   1986 + Boissoles et al. 2003), fundamental 2000-2700 cm-1
  N2-H2_2011.cia   0-1886 cm-1 40-400 K (Borysow & Frommhold 1986)
  H2-H2_2011.cia   20-10000 cm-1 200-3000 K (Abel et al. 2011)
  CO2-H2_TURBET2020_cm5mol-2.cia, CO2-CH4_TURBET2020_cm5mol-2.cia
                   0-1500 / 0-1200 cm-1 100-600 K (Turbet et al. 2020, Icarus 346, 113762)
  N2-CH4_2011.cia  0-1379 cm-1 40-400 K (Borysow & Tang 1993), not in ExoRT: the HITRAN
                   file as mirrored in github.com/maggieight/cia-exomol-project
                   (pipeline/input/sup/N2-CH4_2011.cia.txt at 226786a)
Usage: cia_pairs.py <dir with the .cia files> <out header>"""
import sys, os
import numpy as np
# The column's 19 bands (ExoplanetOpacity.h edges).
EDGES = [10,350,500,560,600,630,660,700,740,780,820,900,980,1100,1250,1500,2000,2200,2500,4000]
NB = len(EDGES) - 1

PAIRS = [("n2n2", "N2-N2_2011.cia"), ("n2h2", "N2-H2_2011.cia"), ("h2h2", "H2-H2_2011.cia"),
         ("co2h2", "CO2-H2_TURBET2020_cm5mol-2.cia"), ("co2ch4", "CO2-CH4_TURBET2020_cm5mol-2.cia"),
         ("n2ch4", "N2-CH4_2011.cia")]
TC = [40, 60, 80, 100, 130, 160, 200, 250, 300, 400, 500, 700]
# Each band is cut into sub-bands at most 50 cm-1 wide (at most 8): pair spectra
# are smooth, so a sub-band mean is close to line by line, and the Planck source
# is taken per sub-band (Titan's 94 K emission peaks inside the 10-350 band).
WIDTH, MAXSUB = 50.0, 8
def subbands():
    out = []
    for b in range(NB):
        n = int(min(max(np.ceil((EDGES[b+1] - EDGES[b]) / WIDTH), 1), MAXSUB))
        e = np.linspace(EDGES[b], EDGES[b+1], n + 1)
        out.append(e)
    return out
SUB = subbands()

def read(path):
    blocks, lines, i = [], open(path).read().splitlines(), 0
    while i < len(lines):
        h = lines[i].split(); i += 1
        if not h: continue
        n, temp = int(h[3]), float(h[4])
        d = np.array([[float(x) for x in lines[i+j].split()[:2]] for j in range(n)]); i += n
        blocks.append((temp, d[:, 0], np.maximum(d[:, 1], 0)))
    return blocks

GRID = np.arange(EDGES[0], EDGES[-1], 0.5) + 0.25

def spectrum(blocks, t):
    """k(nu) at temperature t on GRID: per spectral range linear in T, clamped."""
    ranges = {}
    for temp, nu, k in blocks: ranges.setdefault((round(nu[0]), round(nu[-1])), []).append((temp, nu, k))
    total = np.zeros_like(GRID)
    for bl in ranges.values():
        bl.sort(key=lambda x: x[0])
        temps = np.array([b[0] for b in bl])
        on = lambda b: np.interp(GRID, b[1], b[2], left=0, right=0)
        if len(bl) == 1: total += on(bl[0]); continue
        tt = np.clip(t, temps[0], temps[-1])
        j = max(min(np.searchsorted(temps, tt) - 1, len(temps) - 2), 0)
        f = (tt - temps[j]) / (temps[j+1] - temps[j])
        total += (1 - f) * on(bl[j]) + f * on(bl[j+1])
    return total

def means(k):
    out = []
    for e in SUB:
        for a, b in zip(e[:-1], e[1:]): out.append(k[(GRID >= a) & (GRID < b)].mean())
    return np.array(out)

def tables(folder):
    return {name: (read(os.path.join(folder, f)), np.array([means(spectrum(read(os.path.join(folder, f)), t)) for t in TC]))
            for name, f in PAIRS}

# ---- line-by-line check -------------------------------------------------------------
# Dry airs of N2 and H2 on the column's own profile (ExoplanetColumn.h profile():
# 40 log-spaced layers to min(1e-4 ps, 10 Pa), dry adiabat R/cp = 8.314/29.1, the
# temperature floored at the skin), emission of the pairs alone at 0.5 cm-1.
# name, surface K, skin K, surface Pa, H2 share, g, CH4 share
CASES = [("Titan: 1.47 bar N2 + 0.1 % H2, 94 K", 94, 70, 146700, 0.001, 1.352, 0),
         ("3 bar N2, 250 K", 250, 180, 3e5, 0, 9.81, 0),
         ("10 bar N2, 300 K", 300, 200, 1e6, 0, 9.81, 0),
         ("2 bar N2 + 20 % H2, 260 K", 260, 180, 2e5, 0.2, 9.81, 0),
         ("5 bar H2, 300 K", 300, 200, 5e5, 1.0, 9.81, 0),
         ("Titan with 5.7 % CH4", 94, 70, 146700, 0.001, 1.352, 0.057)]
KB, RGAS = 1.380649e-23, 8.314462618
def planck_pi(nu, T):
    h, c = 6.62607015e-34, 2.99792458e8
    k = nu * 100
    x = np.minimum(h * c * k / (KB * T), 700)
    return np.pi * 2 * h * c * c * k**3 / np.expm1(x) * 100   # W/m2 per cm-1

def lbl(blocks, ts, skin, ps, xh, g, xm=0):
    md = 28.96 * (1 - xh - xm) + 2.016 * xh + 16.04 * xm
    top = min(ps * 1e-4, 10.0); step = np.log(top / ps) / 40
    lev = ps * np.exp(step * np.arange(41))
    T = ts * np.exp(RGAS / 29.1 * step * np.arange(41))
    T = np.maximum(T, skin)
    up = planck_pi(GRID, ts)
    # methane cold trap as in ExoplanetColumn.h profile()
    esm = lambda t: 11696 * np.exp((8190 if t >= 90.69 else 9130) / RGAS * (1 / 90.69 - 1 / t))
    rh, trap, x0 = (min(1, xm * ps / esm(ts)) if xm > 0 else 0), xm, xm
    for i in range(40):
        pm, tm = np.sqrt(lev[i] * lev[i+1]), 0.5 * (T[i] + T[i+1])
        trap = min(trap, rh * esm(tm) / pm); xm = min(x0, trap)
        dm = (lev[i] - lev[i+1]) / g
        dz = dm * RGAS * 1000 / md * tm / pm * 100
        n = pm / (KB * tm) * 1e-6
        nn, nh, nm = n * (1 - xh - xm), n * xh, n * xm
        tau = (nn * nn * spectrum(blocks["n2n2"], tm) + nn * nh * spectrum(blocks["n2h2"], tm) +
               nh * nh * spectrum(blocks["h2h2"], tm) + nn * nm * spectrum(blocks["n2ch4"], tm)) * dz
        t = np.exp(-1.66 * tau)
        up = up * t + planck_pi(GRID, tm) * (1 - t)
    return float(up.sum() * (GRID[1] - GRID[0]))

if __name__ == "__main__":
    tab = tables(sys.argv[1])
    refs = [lbl({k: v[0] for k, v in tab.items()}, *c[1:]) for c in CASES]
    for c, r in zip(CASES, refs): print("%-40s OLR %.4f W/m2" % (c[0], r))
    f = lambda x: "%.6g" % x
    L = ["#pragma once",
         "// Collision-induced absorption of N2-N2, N2-H2, H2-H2, CO2-H2, CO2-CH4 and N2-CH4 pairs",
         "// for ExoplanetColumn.h. GENERATED by tools/validation/cia_pairs.py from the HITRAN",
         "// CIA files (Richard et al. 2012: N2-N2, N2-H2 Borysow & Frommhold, H2-H2 Abel et",
         "// al. 2011, N2-CH4 Borysow & Tang 1993; Turbet et al. 2020: CO2-H2, CO2-CH4).",
         "// Do not edit by hand: regenerate.",
         "//   k[pair][T][sub]  cm^5 molecule^-2: tau = k n_a n_b dz (cm^-3, cm), the mean over a",
         "//   sub-band; each of the column's bands is cut into sub-bands at most 50 cm-1 wide",
         "//   (at most 8): first[b] .. first[b+1]-1, edges in cm-1 lo[sub] .. hi[sub]",
         "namespace aiverse::genesis::exoplanet::pairs {",
         "inline constexpr int count=%d, nt=%d, bands=%d, subs=%d;" % (len(PAIRS), len(TC), NB, sum(len(e) - 1 for e in SUB)),
         "enum Pair { n2n2, n2h2, h2h2, co2h2, co2ch4, n2ch4 };",
         "inline constexpr double temps[nt]={%s};" % ",".join(f(t) for t in TC),
         "inline constexpr int first[bands+1]={%s};" % ",".join(str(x) for x in np.cumsum([0] + [len(e) - 1 for e in SUB])),
         "inline constexpr double lo[subs]={%s};" % ",".join(f(a) for e in SUB for a in e[:-1]),
         "inline constexpr double hi[subs]={%s};" % ",".join(f(b) for e in SUB for b in e[1:]),
         "inline constexpr double k[count][nt][subs]={"]
    for name, _ in PAIRS:
        L.append(" {   // " + name)
        for row in tab[name][1]:
            L.append("  {" + ",".join(f(v) for v in row) + "},")
        L.append(" },")
    L.append("};")
    L.append("// Line-by-line emission (0.5 cm-1) of the pairs alone on dry columns of the column's own")
    L.append("// profile: surface K, skin K, surface Pa, H2 share, g, CH4 share, OLR W/m2.")
    L.append("struct Case { const char* name; double surfaceK, skinK, surfacePa, h2Share, g, ch4Share, olr; };")
    L.append("inline constexpr Case cases[]={")
    for c, r in zip(CASES, refs):
        L.append('  {"%s",%s,%s,%s,%s,%s,%s,%s},' % (c[0], f(c[1]), f(c[2]), f(c[3]), f(c[4]), f(c[5]), f(c[6]), "%.8g" % r))
    L += ["};", "}"]
    open(sys.argv[2], "w").write("\n".join(L) + "\n")
