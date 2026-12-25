"""S25 offline Dione ocean budget. All powers in GW, times in Gyr."""
import json
import math
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent/"migration"))
import invert

DESIGN = json.loads((HERE/"protocol.json").read_text(encoding="utf-8"))
FITS = json.loads((invert.HERE/"protocol.json").read_text(encoding="utf-8"))["fits"]


def conduction(km):
    r = DESIGN["radius_km"] * 1000
    d = km * 1000
    if not 0 < d < r:
        raise ValueError("shell must lie inside Dione")
    integral = DESIGN["conductivity_w_m"] * math.log(DESIGN["base_k"]/DESIGN["surface_k"])
    return 4*math.pi*r*(r-d)*integral/d/1e9


def bounds(pair, fit, time=None):
    """Project the torque rectangle onto nonnegative Dione power."""
    heat, e, se, d, sd = fit
    (el, eh), (dl, dh) = [(max(0., m-s)*u/pair.scale, (m+s)*u/pair.scale)
                          for m, s, u in zip((e, d), (se, sd), pair.units)]
    f = pair.neutral
    if time is None:
        # Power increases with E torque and decreases with D torque.
        low, high = (1-f)*el-f*dh, (1-f)*eh-f*dl
    else:
        if not (math.isfinite(time) and time > 0):
            raise ValueError("invalid common time")
        rate = 1/time
        low, high = max(el, rate-dh)-f*rate, min(eh, rate-dl)-f*rate
    lo = max(0., pair.slope*low-heat)
    hi = pair.slope*high-heat
    return (lo, hi) if hi >= lo else None


def generate(locking, dest):
    pair = invert.Pair(invert.rows(locking))
    dest.mkdir(parents=True, exist_ok=True)
    windows, grid = [], []
    for fit in FITS:
        heat = fit[0]
        for t in (None, *invert.TIMES):
            interval = bounds(pair, fit, t)
            windows.append((heat, t or "any", *(interval or ("", ""))))
        for km in DESIGN["shell_km"]:
            loss = conduction(km)
            need = max(0., loss-DESIGN["radiogenic_gw"])
            drift = (heat+need)/(pair.slope*pair.neutral*(1-pair.neutral))
            _, _, _, _, start, end, *flags = pair.fit(fit, need)
            grid.append((heat, km, loss, need, drift, start, end, *flags))
    invert.save(dest/"windows.csv", "enceladus_gw common_gyr min_dione_gw max_dione_gw", windows)
    invert.save(dest/"shells.csv", "enceladus_gw km loss_gw need_gw free_delta_per_gyr min_gyr max_gyr at5 at9 at20", grid)


if __name__ == "__main__":
    generate(*(Path(x) for x in sys.argv[1:]))
