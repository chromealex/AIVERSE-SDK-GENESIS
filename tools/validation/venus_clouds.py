"""Longwave optics of Venus's sulfuric-acid cloud deck for the GENESIS column.

Particles: the four lognormal modes of Haus et al. (2016, Icarus 272, 178; after
Pollack et al. 1993), 75 % H2SO4 droplets with Palmer & Williams (1975)
refractive indices (300 K; below 400 cm-1, where no table exists, n and k are
held at their 400 cm-1 values). Mie (miepython) per wavenumber, averaged over
each of the column's 19 bands with the Planck weight at 300 K; scattering is
folded into absorption with the scaled-absorption approximation of Chou et al.
(1999, J. Climate 12, 159): tau = tau_ext (1 - w (1 - b)), b = (1 - g) / 2.

Vertical: Haus's N(z) (constant from z_b to z_b + z_c, exponential tails with
H_up, H_lo) on VIRA's pressure-altitude (Seiff et al. 1985), as the share of
each mode's column above a grid of pressures.

  python3 venus_clouds.py <refractive_index.txt>   (wavenumber n k, aerosol_optprop)
prints the C++ tables for src/ExoplanetCloud.h.
"""
import sys
import numpy as np
import miepython

EDGES = [10,350,500,560,600,630,660,700,740,780,820,900,980,1100,1250,1500,2000,2200,2500,4000]
# mode: r_g (um), sigma, z_b, z_c, H_up, H_lo (km), N0 (cm-3)       Haus et al. 2016 Table 1
MODES = [(0.30,1.56,49,16,3.5,1.0,193.5),(1.0,1.29,65,1,3.5,3.0,100),
         (1.4,1.23,49,11,1.0,0.1,50),(3.65,1.28,49,8,1.0,0.5,14)]
# VIRA (Seiff et al. 1985), km and bar
VZ = [0,10,20,30,40,50,55,60,70,80,90]
VP = [92.1,47.39,22.52,9.581,3.501,1.066,0.5314,0.2357,0.0369,0.004476,3.8e-4]
PGRID = np.exp(np.linspace(np.log(4.0), np.log(1e-3), 25))          # bar

def index(path):
    d = np.loadtxt(path, comments="#")
    d = d[np.argsort(d[:, 0])]
    _, u = np.unique(d[:, 0], return_index=True)
    return d[u]

def radii(rg, s):
    x = np.linspace(np.log(rg)-4*np.log(s), np.log(rg)+4*np.log(s), 81)
    w = np.exp(-0.5*((x-np.log(rg))/np.log(s))**2); w /= w.sum()
    return np.exp(x), w

def mode_optics(ri, rg, s, nu):
    """Per particle: extinction cross section (um2), single-scattering albedo, asymmetry."""
    n = float(np.interp(nu[0], ri[:, 0], ri[:, 1])); k = float(np.interp(nu[0], ri[:, 0], ri[:, 2]))
    r, w = radii(rg, s)
    lam = 1e4/nu
    x = 2*np.pi*r/lam
    qe, qs, _, g = (np.asarray(v) for v in miepython.efficiencies_mx(complex(n, -k), x))
    a = np.pi*r**2
    ce, cs = (w*a*qe).sum(), (w*a*qs).sum()
    gg = (w*a*qs*g).sum()/max(cs, 1e-30)
    return ce, cs/ce, gg

def profile(m):
    rg, s, zb, zc, hu, hl, n0 = m
    z = np.linspace(20, 100, 8001)
    N = np.where(z < zb, n0*np.exp((z-zb)/hl), np.where(z <= zb+zc, n0, n0*np.exp(-(z-zb-zc)/hu)))
    p = np.exp(np.interp(z, VZ, np.log(VP)))
    col = np.cumsum(N[::-1])[::-1]          # number above z (relative)
    frac = col/col[0]
    return np.interp(np.log(PGRID), np.log(p[::-1]), frac[::-1]), np.trapezoid(N, z)*1e5

if __name__ == "__main__":
    ri = index(sys.argv[1])
    planck = lambda nu, T: nu**3/np.expm1(1.4387769*nu/T)
    vis = []
    taus = []
    for m in MODES:
        frac, column = profile(m)
        ce, w, g = mode_optics(ri, m[0], m[1], np.array([1e4/0.63]))
        vis.append(ce*1e-8*column)
        row = []
        for b in range(len(EDGES)-1):
            nu = np.linspace(EDGES[b], EDGES[b+1], 24)[:-1] + (EDGES[b+1]-EDGES[b])/48
            pw = planck(nu, 300.0); pw /= pw.sum()
            t = 0
            for v, q in zip(nu, pw):
                ce, w, g = mode_optics(ri, m[0], m[1], np.array([max(v, 400.0)]))
                t += q*ce*1e-8*column*(1-w*(1-(1-g)/2))
            row.append(t)
        taus.append((row, frac))
    print("// visible (0.63 um) extinction optical depth per mode:", ", ".join("%.2f" % v for v in vis), "total %.1f" % sum(vis))
    print("inline constexpr double tauVisible=%.6g;" % sum(vis))
    print("inline constexpr double tau[modes][bands]={")
    for row, _ in taus: print("    {" + ",".join("%.5g" % v for v in row) + "},")
    print("};")
    print("inline constexpr double logP[levels]={" + ",".join("%.6g" % v for v in np.log(PGRID*1e5)) + "};   // ln Pa")
    print("inline constexpr double above[modes][levels]={")
    for _, f in taus: print("    {" + ",".join("%.5g" % v for v in f) + "},")
    print("};")
