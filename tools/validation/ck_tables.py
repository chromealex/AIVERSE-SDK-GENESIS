"""Correlated-k tables for the GENESIS column from HITRAN 2016 lines and MT_CKD 3.2.

Per band and gas (H2O, CO2), at every (p, T)
of the grid, the line absorption k(nu) (m2/kg) is sorted inside the band and
averaged over fixed g intervals; MT_CKD self and foreign water continuum are
averaged per band. Lines: PyRADS (Koll & Cronin 2018) Lorentz shapes cut at
25 cm-1 (plinth removed for H2O, as MT_CKD expects), Voigt below 10 kPa where
Doppler width matters. H2O lines are air (foreign) broadened; the column adds
self broadening as an effective pressure p + 4 e (gamma_self / gamma_air ~ 5).

  python3 ck_tables.py <pyrads dir> <cache.json> [part/parts] [done.json...]
writes the g-point averages to cache.json (and the spectra to $CK_SPECTRA);
write_header.py turns the cache into src/ExoplanetOpacity.h. Run several parts
in separate directories (MT_CKD writes temporary files in the working dir).
"""
import sys, os, json, time
import numpy as np
for a, b in (("Float", float), ("Int", int)):
    if not hasattr(np, a): setattr(np, a, b)
import scipy.integrate as si
for a, b in (("trapz", "trapezoid"), ("simps", "simpson"), ("cumtrapz", "cumulative_trapezoid")):
    if not hasattr(si, a): setattr(si, a, getattr(si, b))
sys.path.insert(0, sys.argv[1] if __name__ == "__main__" else os.environ["PYRADS_DIR"])
from pyrads.Absorption_Crosssections_HITRAN2016_lorentz import getKappa_HITRAN as kL
from pyrads.Absorption_Crosssections_HITRAN2016_voigt import getKappa_HITRAN as kV
from pyrads.Absorption_Continuum_MTCKD import get_coefficients, mtckd_exe_H2O_N2
from pyrads import phys

EDGES = [10, 350, 500, 630, 700, 820, 980, 1100, 1250, 1500, 2000, 2200, 2500, 4000]
G = json.loads(os.environ["CK_G"]) if "CK_G" in os.environ else [0.3, 0.3, 0.2, 0.1, 0.06, 0.03, 0.01]
P = [1e2, 1e3, 1e4, 3e4, 1e5, 3e5, 1e6, 1e7]
T = [150, 200, 250, 300, 350, 400, 500, 700]
NB, NG = len(EDGES)-1, len(G)
SPEC = os.environ.get("CK_SPECTRA", "spectra")

def spectrum(mol, p, t):
    voigt = p < 1e4
    dn = 0.002 if p < 2e3 else 0.01
    n = np.arange(EDGES[0], EDGES[-1], dn) + dn/2
    f = kV if voigt else kL
    k = f(n, float(EDGES[0]), float(EDGES[-1]), dn, mol, press=p, press_self=0., temp=t, broadening="air",
          lineWid=25., cutoff_option="fixed", remove_plinth=(mol == "H2O"))
    return n, np.maximum(np.nan_to_num(k), 0)

def gpoints(n, k):
    out = np.zeros((NB, NG))
    cw = np.concatenate([[0], np.cumsum(G)])
    for b in range(NB):
        kb = np.sort(k[(n >= EDGES[b]) & (n < EDGES[b+1])])
        m = kb.size
        for g in range(NG):
            i0, i1 = int(round(cw[g]*m)), max(int(round(cw[g+1]*m)), int(round(cw[g]*m))+1)
            out[b, g] = kb[i0:i1].mean()
    return out

def continuum(t):
    wave, cs, cf = get_coefficients(1013., t, pathlength=0., vmr_h2o=0., exe_file=mtckd_exe_H2O_N2)
    # PyRADS scaling: kappa = (ks e + kf (p-e)) / 1.013e5 Pa * 296/T, per kg of water
    conv = 0.1*phys.N_avogadro/phys.H2O.MolecularWeight
    s, f = np.zeros(NB), np.zeros(NB)
    n = np.arange(EDGES[0], EDGES[-1], 1.0)+0.5
    ks, kf = np.interp(n, wave, cs*conv, left=0, right=0), np.interp(n, wave, cf*conv, left=0, right=0)
    for b in range(NB):
        sel = (n >= EDGES[b]) & (n < EDGES[b+1])
        s[b], f[b] = ks[sel].mean(), kf[sel].mean()
    return s, f

if __name__ == "__main__":
    cache = sys.argv[2] if len(sys.argv) > 2 else "ck_cache.json"
    part, parts = (int(x) for x in (sys.argv[3] if len(sys.argv) > 3 else "0/1").split("/"))
    data = json.load(open(cache)) if os.path.exists(cache) else {}
    done = {}
    for f in sys.argv[4:]: done.update(json.load(open(f)))
    todo = [(m, p, t) for m in ("H2O", "CO2") for p in P for t in T if "%s %g %g" % (m, p, t) not in data and "%s %g %g" % (m, p, t) not in done]
    for idx, (mol, p, t) in enumerate(todo):
                if idx % parts != part: continue
                key = "%s %g %g" % (mol, p, t)
                t0 = time.time()
                n, k = spectrum(mol, p, t)
                os.makedirs(SPEC, exist_ok=True)
                np.save(os.path.join(SPEC, key.replace(" ", "_") + ".npy"), k.astype(np.float32))
                data[key] = gpoints(n, k).tolist()
                print(key, "%.1f s" % (time.time()-t0), flush=True)
                json.dump(data, open(cache, "w"))
    for t in T:
        key = "cont %g" % t
        if key not in data:
            s, f = continuum(min(t, 500))
            data[key] = [s.tolist(), f.tolist()]
            json.dump(data, open(cache, "w"))
    print("tables done")
