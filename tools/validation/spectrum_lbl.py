"""Line-by-line check of the transit spectra: the same air, rays and gases without k-distributions.

  python3 spectrum_lbl.py <hitran par dir> <HITRAN cia dir> <src/ExoplanetUltraviolet.h> <profile.txt> [MT_CKD absco-ref_wv-mt-ckd.nc]

profile.txt comes from `genesis_exoplanet --spectrum-case <case>`: a header line
"gravity radiusM starRadiusM orbitM", then per layer pressure (Pa), temperature (K) and the
mole fractions of H2O CO2 O3 N2O CO CH4 O2, then a line "bands" and the model's effective
height (km) per band. Prints both, and with the MT_CKD file (AER licence: outside use only)
the same with the water continuum. About three minutes on 4 cores.
"""
import sys, os
import numpy as np, numba as nb
import spectrum_tables as st

WEIGHT = [18.015, 44.01, 48, 44.013, 28.01, 16.04, 32]
SCATTER = [0.72, 2.6, 3, 2.8, 1.25, 2.2, 0.87]
REFRACT = [0.86, 1.5, 1.7, 1.7, 1.13, 1.47, 0.91]

def read(path):
    text = open(path).read().split("bands")
    rows = [np.array(l.split(), float) for l in text[0].strip().splitlines()]
    return rows[0], np.array(rows[1:]), np.array(text[1].split(), float)

@nb.njit(parallel=True, fastmath=True)
def add(tau, k, col):
    for i in nb.prange(tau.shape[0]):
        if col[i] > 0:
            for a in range(k.size): tau[i, a] += k[a]*col[i]

@nb.njit(parallel=True, fastmath=True)
def mean_pass(tau, ends):
    out = np.zeros((tau.shape[0], ends.size-1))
    for i in nb.prange(tau.shape[0]):
        for b in range(ends.size-1):
            s = 0.0
            for a in range(ends[b], ends[b+1]): s += np.exp(-tau[i, a])
            out[i, b] = s/(ends[b+1]-ends[b])
    return out

if __name__ == "__main__":
    par, ciadir, uvh, profile = sys.argv[1:5]
    (g, R, Rs, orbit), A, model = read(profile)
    p, T, x = A[:, 0], A[:, 1], A[:, 2:]; n = len(p); n2 = 1-x.sum(1)
    step = np.log(p[0]/p[1]); z = np.zeros(n+1); H = np.zeros(n)
    for i in range(n):
        m = (x[i]*WEIGHT).sum()+28.013*n2[i]
        H[i] = 1.380649e-23*T[i]/(m*1.66053907e-27*g*(R/(R+z[i]))**2); z[i+1] = z[i]+H[i]*step
    mid = 0.5*(z[1:]+z[:-1]); d = p/(1.380649e-23*T)*1e-6
    bend = 2.95e-4*((x*REFRACT).sum(1)+n2)*d/2.687e19*np.sqrt(2*np.pi*(R+mid)/H)
    i = max(int(np.argmax(bend <= Rs/orbit)), 1)
    edge = 0.0 if bend[0] <= Rs/orbit else mid[i-1]+(mid[i]-mid[i-1])*np.log(bend[i-1]*orbit/Rs)/np.log(bend[i-1]/bend[i])
    floor = int(np.searchsorted(z[1:], edge, side="right")); cut = np.clip((edge-z[:-1])/np.diff(z), 0, 1)[:, None]
    path = np.zeros((n, n))
    for i in range(floor, n):
        s = np.sqrt((R+z[i+1:])**2-(R+mid[i])**2); path[i, i:] = 200*np.diff(np.concatenate([[0], s]))
    tau = np.zeros((n-floor, st.N), dtype=np.float32)
    ends = np.clip((np.log(1e4/st.EDGES[::-1]/st.NU0)*st.RG).astype(int), 0, st.N)
    for q, gas in enumerate(st.GASES):
        L = st.lines(os.path.join(par, "%02d_hit12.par" % st.IDS[gas])); Q = st.partition(gas)
        for j in range(floor, n):
            if x[j, q] > 1e-15: add(tau, st.spectrum(gas, L, p[j], T[j], Q), (path[floor:, j]*d[j]*x[j, q]).astype(np.float32))
        print(gas, flush=True)
    pairs, o3 = st.cia(ciadir), st.ozone(uvh)
    nb_ = len(st.EDGES)-1; smooth = np.zeros((n, nb_)); um = 0.5*(st.EDGES[1:]+st.EDGES[:-1])
    ix = {k: x[:, i] for i, k in enumerate(st.GASES)}; ix["N2"] = n2
    ray = 4.02e-28/um**4*(1+0.013/um**2)
    for j in range(n):
        w = np.clip((T[j]-200)/96, 0, 1)
        smooth[j] = d[j]*(ray*(n2[j]+(x[j]*SCATTER).sum())+ix["O3"][j]*o3)
        for name, v in pairs.items():
            a, b = name.split("-"); smooth[j] += d[j]**2*ix[a][j]*ix[b][j]*(v[0]*(1-w)+v[1]*w)
    def height(extra=0):
        t = mean_pass(tau, ends)[:, ::-1]*np.exp(-(path[floor:] @ (smooth+extra)))
        full = np.vstack([np.zeros((floor, nb_)), t])
        return (np.sqrt(R*R+2*((cut+(1-cut)*(1-full))*((R+mid)*np.diff(z))[:, None]).sum(0))-R)/1e3
    h = height(); print("um  model  line-by-line  (km)")
    for b in range(nb_): print("%.3f %.2f %.2f" % (um[b], model[b], h[b]))
    e = model-h; print("difference: mean %.3f km, rms %.3f, largest %.2f at %.2f um" % (e.mean(), e.std(), abs(e).max(), um[abs(e).argmax()]))
    if len(sys.argv) > 5:
        import netCDF4
        v = {k: np.array(a[:], float) for k, a in netCDF4.Dataset(sys.argv[5]).variables.items()}
        extra = np.zeros((n, nb_))
        for b in range(nb_):
            nu = np.linspace(1e4/st.EDGES[b+1], 1e4/st.EDGES[b], 100); f = lambda k: np.interp(nu, v["wavenumbers"], v[k])
            for j in range(n):
                rad = nu*np.tanh(st.C2*nu/2/T[j]); den = p[j]/101300*296/T[j]; w = ix["H2O"][j]
                extra[j, b] = d[j]*w*den*(rad*(f("self_absco_ref")*(296/T[j])**f("self_texp")*w+f("for_absco_ref")*(1-w))).mean()
        c = height(extra)-h; print("water continuum adds: mean %.3f km, largest %.2f at %.2f um" % (c.mean(), c.max(), um[c.argmax()]))
