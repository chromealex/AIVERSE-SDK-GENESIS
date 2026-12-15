"""Line-by-line reference for the GENESIS column (src/ExoplanetColumn.h).

Reads the column's own profile (genesis_column prints it as JSON), computes the
optical depth of every layer from HITRAN 2016 lines (H2O, CO2; Lorentz, 25 cm-1
cut, plinth removed) plus the MT_CKD 3.2 water continuum with PyRADS (Koll &
Cronin 2018), and integrates the same isothermal-layer two-stream scheme as the
column (diffusivity 1.66). The difference to the column's OLR is then
spectroscopy and the band model only, not the profile.

  python3 pyrads_reference.py <pyrads dir> <genesis_column> <out.json> [dn cm-1]
"""
import json, subprocess, sys, os
import numpy as np
for a, b in (("Float", float), ("Int", int), ("float", float), ("int", int)):
    if not hasattr(np, a): setattr(np, a, b)
import scipy.integrate as si
for a, b in (("trapz", "trapezoid"), ("simps", "simpson"), ("cumtrapz", "cumulative_trapezoid")):
    if not hasattr(si, a): setattr(si, a, getattr(si, b))

pyrads_dir, column, out = sys.argv[1], sys.argv[2], sys.argv[3]
dn = float(sys.argv[4]) if len(sys.argv) > 4 else 0.01
sys.path.insert(0, pyrads_dir)
import pyrads
from pyrads.Absorption_Crosssections_HITRAN2016_lorentz import getKappa_HITRAN as kappa
from pyrads.Absorption_Continuum_MTCKD import get_H2OContinuum, mtckd_exe_H2O_N2

edges = [10, 350, 550, 800, 1250, 1500, 2000, 2500, 4000]
n0, n1 = 10.0, 4000.0
n = np.arange(n0, n1, dn) + dn / 2
h, c, kB = 6.62607015e-34, 2.99792458e8, 1.380649e-23

def planck(T):   # pi B per cm-1, W/m2/cm-1
    k = n * 100
    x = h * c * k / (kB * T)
    return np.pi * 2 * h * c * c * k ** 3 / np.expm1(np.minimum(x, 700)) * 100

def run(args):
    col = json.loads(subprocess.check_output([column] + [str(a) for a in args]))
    layers = col["layers"]
    Ts = col["surfaceK"]
    tau_line = np.zeros((len(layers), n.size)); tau_self = np.zeros_like(tau_line); tau_for = np.zeros_like(tau_line)
    for i, L in enumerate(layers):
        p, T, e = L["pm"], L["tm"], L["ev"]
        if L["uv"] > 0:
            kh = kappa(n, n0, n1, dn, "H2O", press=p, press_self=e, temp=T, broadening="mixed",
                       lineWid=25., cutoff_option="fixed", remove_plinth=True)
            tau_line[i] += kh * L["uv"]
            ks = np.nan_to_num(get_H2OContinuum(n, T, p, e, exe_file=mtckd_exe_H2O_N2))
            kf = np.nan_to_num(get_H2OContinuum(n, T, p, 0.0, exe_file=mtckd_exe_H2O_N2))
            # get_H2OContinuum mixes self and foreign by e/p; split them back.
            frac = e / p
            foreign = kf
            self_ = (ks - (1 - frac) * kf) / frac if frac > 0 else 0 * kf
            tau_self[i] = frac * self_ * L["uv"]
            tau_for[i] = (1 - frac) * foreign * L["uv"]
        if L["uc"] > 0:
            kc = kappa(n, n0, n1, dn, "CO2", press=p, press_self=0., temp=T, broadening="air",
                       lineWid=25., cutoff_option="fixed", remove_plinth=False)
            tau_line[i] += kc * L["uc"]
    src = [planck(L["tm"]) for L in layers]
    def olr(tau):
        up = planck(Ts)
        for i in range(len(layers)):
            t = np.exp(-1.66 * tau[i])
            up = up * t + src[i] * (1 - t)
        bands = [float(up[(n >= edges[b]) & (n < edges[b + 1])].sum() * dn) for b in range(8)]
        return sum(bands), bands
    r = {"args": args, "column": col["olr"]}
    for name, tau in (("lines", tau_line), ("foreign", tau_line + tau_for), ("full", tau_line + tau_for + tau_self)):
        tot, bands = olr(tau)
        r[name] = tot; r[name + "Bands"] = bands
    return r

if __name__ == "__main__":
    cases = json.loads(os.environ.get("CASES", "[[288,28,101297,1]]"))
    res = []
    for cse in cases:
        r = run(cse)
        print(json.dumps({k: (round(v, 2) if isinstance(v, float) else v) for k, v in r.items() if not k.endswith("Bands")}), flush=True)
        res.append(r)
    json.dump(res, open(out, "w"), indent=1)
