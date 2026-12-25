"""Figure 1 of paper A: the exoplanet pipeline as a schematic.

python3 paper/A/fig1_pipeline.py  ->  paper/A/figures/fig1-pipeline.pdf and .png
"""
import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch

HERE = os.path.dirname(os.path.abspath(__file__))

# (title, detail, checked against)
STEPS = [
    ("Catalogue entry", "T$_\\mathrm{eff}$, L, M$_\\star$, age; a, P, e;\nM or m sin i, R; 1$\\sigma$ errors", "NASA Exoplanet Archive"),
    ("Star and orbit", "mass-luminosity, ageing (Gough 1981),\nflux, tidal locking", ""),
    ("Bulk composition", "rock, water world or envelope\n(Zeng et al. 2016)", ""),
    ("Air kept", "cumulative XUV vs escape velocity:\ncosmic shoreline s=2.0, n=2.5", "13 JWST rocky planets,\nSolar System, leave-one-out"),
    ("Volatiles", "air $\\propto g^2$, water loss,\ncarbonate-silicate CO$_2$", ""),
    ("Climate column", "40 layers, HITRAN ck, MT_CKD, 6 CIA pairs,\nRRTMG-SW, clouds, locked deck", "line by line, Earth, Mars,\nVenus, Titan, THAI, SAM"),
    ("Habitable zone", "Kopparapu et al. (2014) edges\nfor the zone index", "column runaway and\nmaximum greenhouse"),
    ("Solvents, habitats", "8 liquids by phase; surface,\nunder ice, clouds, under envelope", ""),
    ("Biosphere stage", "productivity, O$_2$, CH$_4$, ozone, UV-B:\nnone ... animals", "Earth's record (inputs)"),
]

ACC = "#1d2bd8"
fig, ax = plt.subplots(figsize=(7.2, 7.6))
ax.set_xlim(0, 10)
ax.set_ylim(0, len(STEPS) * 1.0 + 0.6)
ax.axis("off")
plt.rcParams["font.family"] = "DejaVu Sans"

for i, (title, detail, check) in enumerate(STEPS):
    y = len(STEPS) - i - 0.3
    box = FancyBboxPatch((0.2, y - 0.38), 5.6, 0.76, boxstyle="round,pad=0.02,rounding_size=0.08",
                         fc="#eef0fd" if i else "#ffffff", ec=ACC, lw=1.2)
    ax.add_patch(box)
    ax.text(0.4, y + 0.14, title, fontsize=10, fontweight="bold", va="center", color="#14110f")
    ax.text(0.4, y - 0.16, detail, fontsize=7.3, va="center", color="#333")
    if check:
        ax.text(6.25, y, check, fontsize=7.3, va="center", color="#666", style="italic")
        ax.plot([5.85, 6.15], [y, y], color="#999", lw=0.8, ls=":")
    if i < len(STEPS) - 1:
        ax.annotate("", xy=(3.0, y - 0.62), xytext=(3.0, y - 0.4),
                    arrowprops=dict(arrowstyle="-|>", color=ACC, lw=1.2))

ax.text(0.2, len(STEPS) + 0.35, "Each number: observed/derived/assumed + DOI",
        fontsize=8, color=ACC)
ax.text(6.25, len(STEPS) + 0.35, "checked against", fontsize=8, color="#666")
ax.text(0.2, 0.05, "Spread: Latin hypercube over the catalogue errors (256 samples)", fontsize=8, color=ACC)

out = os.path.join(HERE, "figures")
os.makedirs(out, exist_ok=True)
fig.savefig(os.path.join(out, "fig1-pipeline.pdf"), bbox_inches="tight")
fig.savefig(os.path.join(out, "fig1-pipeline.png"), dpi=200, bbox_inches="tight")
