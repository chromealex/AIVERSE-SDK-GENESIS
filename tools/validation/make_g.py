"""g-point tables from the saved spectra (ck_tables.py) for the weights in CK_G."""
import json, os, sys, numpy as np
import ck_tables as C
data = json.load(open(sys.argv[1]))          # continuum entries are reused
out = {k: v for k, v in data.items() if k.startswith("cont")}
for mol in ("H2O", "CO2"):
    for p in C.P:
        for t in C.T:
            key = "%s %g %g" % (mol, p, t)
            k = np.load(os.path.join(C.SPEC, key.replace(" ", "_") + ".npy")).astype(float)
            dn = 0.002 if p < 2e3 else 0.01
            n = np.arange(C.EDGES[0], C.EDGES[-1], dn) + dn/2
            out[key] = C.gpoints(n[:k.size], k).tolist()
json.dump(out, open(sys.argv[2], "w"))
