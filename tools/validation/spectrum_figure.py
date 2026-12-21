"""docs/images/spectrum-trappist-1e.png: TRAPPIST-1 e with and without life, and the errors of 15 transits.

  genesis_exoplanet '{"planet":"trappist-1e","atmosphere":"retained","spectrum":{"bands":true}}' > e.json
  python3 spectrum_figure.py e.json docs/images/spectrum-trappist-1e.png
"""
import json, sys
import numpy as np
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt

INK, MUTED, GRID, SURFACE = "#0b0b0b", "#52514e", "#e1e0d9", "#fcfcfb"
LIVING, DEAD = "#257de0", "#f47230"
PAIR = 1.70                                                # noise variance once divided by planet b's transit
s = json.load(open(sys.argv[1]))["spectrum"]
um = np.array(s["um"]); n = len(s["noisePpm"]); um = um[:n]; noise = np.array(s["noisePpm"])*np.sqrt(PAIR/15)
R, Rs = 0.920*6371, 0.1192*695700
ppm = lambda v: 1e6*2*R*np.array(v["heightKm"][:n])/Rs**2
plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10, "text.color": INK, "axes.labelcolor": MUTED, "xtick.color": MUTED, "ytick.color": MUTED})
fig, axes = plt.subplots(2, 1, figsize=(10, 7.4), sharex=True, facecolor=SURFACE)
for ax, clouds in zip(axes, (False, True)):
    v = {x["run"]: ppm(x) for x in s["views"] if x["clouds"] == clouds}
    dead = np.array([v[k] for k in ("nominal", "least", "most", "methane")])
    ax.set_facecolor(SURFACE); ax.grid(axis="y", color=GRID, lw=0.8); ax.set_axisbelow(True)
    ax.fill_between(um, dead.min(0), dead.max(0), color=DEAD, alpha=0.2, lw=0, label="without life, range of four runs")
    ax.plot(um, v["nominal"], color=DEAD, lw=2, label="without life, nominal")
    ax.plot(um, v["living"], color=LIVING, lw=2, label="with life")
    # Points in bins of four bands (R = 15) along the living spectrum.
    for i in range(0, n-3, 4):
        w = 1/noise[i:i+4]**2
        if (e := 1/np.sqrt(w.sum())) < 60:
            ax.errorbar(um[i:i+4].mean(), (v["living"][i:i+4]*w).sum()/w.sum(), e, color=INK, lw=1, capsize=2, marker="o", ms=3.5, label="1 sigma of 15 transits, bins of R = 15" if i == 40 else None)
    ax.set_title("With clouds from a tenth of the ground pressure" if clouds else "Clear sky", loc="left", fontsize=11, color=INK)
    ax.set_ylabel("light blocked by the air, ppm"); ax.set_xscale("log"); ax.set_xlim(0.8, 5.3); ax.set_ylim(0, 135)
    for side in ("top", "right", "left"): ax.spines[side].set_visible(False)
    ax.spines["bottom"].set_color(GRID); ax.tick_params(length=0)
    if not clouds:
        for x, y, t in ((1.38, 55, "H2O"), (1.68, 50, "CH4"), (2.0, 84, "CO2"), (2.33, 78, "CH4, CO"), (2.72, 107, "CO2, H2O"), (3.32, 80, "CH4"), (4.27, 125, "CO2"), (4.78, 108, "CO")):
            ax.text(x, y, t, ha="center", color=MUTED, fontsize=9)
        ax.legend(loc="upper left", frameon=False, ncols=2, fontsize=9)
axes[1].set_xticks([0.8, 1, 1.5, 2, 3, 4, 5], ["0.8", "1", "1.5", "2", "3", "4", "5"]); axes[1].minorticks_off(); axes[1].set_xlabel("wavelength, um")
fig.suptitle("TRAPPIST-1 e with a sea and 0.7 bar of air: CO at 4.6 um tells life from no life best", x=0.065, ha="left", fontsize=13)
fig.tight_layout(); fig.savefig(sys.argv[2], dpi=150, facecolor=SURFACE)
