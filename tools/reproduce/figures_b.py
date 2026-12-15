#!/usr/bin/env python3
"""Draw the data figures of paper B from the CSV files of `genesis_paperb`.

    python3 tools/reproduce/figures_b.py <data dir> <figures dir>

Reads figN-slug.csv from the data directory and writes figN-slug.pdf and
figN-slug.png (names in paper/B/figures.md). A figure whose data file is
missing is skipped with a note. Same style and byte-stable PDFs as paper A
(tools/reproduce/figures.py).
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from figures import A, B, INK, MUTED, ONE, TWO, num, plt, read, save  # noqa: E402

STEPS = ["life", "oxygenic", "oxygen", "complexCells", "animalAir", "animals", "intelligence"]
LABEL = {"life": "life", "oxygenic": "oxygenic photosynthesis", "oxygen": "Great Oxidation",
         "complexCells": "complex cells", "animalAir": "animal-grade O$_2$", "animals": "animals",
         "intelligence": "intelligence"}
CHANCE = ["life", "oxygenic", "complexCells", "animals", "intelligence"]
COLOUR = {"life": "#3a8a3a", "oxygenic": "#1f9e89", "oxygen": "#1f5fa8", "complexCells": "#8a5fb0",
          "animalAir": "#aaaaaa", "animals": "#c4572a", "intelligence": "#222222"}
HYP = {"gated": A, "hard": B}


def quantiles(v, qs):
    v = sorted(v)
    out = []
    for q in qs:
        h = q * (len(v) - 1)
        i = int(h)
        out.append(v[i] if i + 1 >= len(v) else v[i] + (h - i) * (v[i + 1] - v[i]))
    return out


def fig1(data, out):
    """Posterior expected waits per chance step, both readings of the record."""
    rows = read(data, "fig1-waits.csv")
    win = read(data, "fig2-window.csv")
    if rows is None:
        return False
    fig, a = plt.subplots(figsize=(ONE, 2.2))
    for j, h in enumerate(["gated", "hard"]):
        for i, s in enumerate(CHANCE):
            v = [math.log10(num(r["wait_gyr"])) for r in rows if r["hypothesis"] == h and r["step"] == s]
            q = quantiles(v, [0.025, 0.16, 0.5, 0.84, 0.975])
            y = len(CHANCE) - 1 - i + (0.15 if j == 0 else -0.15)
            a.plot([q[0], q[4]], [y, y], color=HYP[h], lw=0.8)
            a.plot([q[1], q[3]], [y, y], color=HYP[h], lw=3, solid_capstyle="butt")
            a.scatter(q[2], y, color="white", edgecolor=HYP[h], s=12, zorder=3)
    if win:
        a.axvline(math.log10(num(win[0]["end_gyr"]) - num(win[0]["onset_gyr"])), color=MUTED, lw=0.7, ls="--")
    a.set_yticks(range(len(CHANCE)))
    a.set_yticklabels([LABEL[s] for s in reversed(CHANCE)])
    a.set_xlabel("log$_{10}$ expected wait (Gyr of its clock)")
    a.plot([], [], color=A, lw=3, label="gated")
    a.plot([], [], color=B, lw=3, label="hard steps")
    a.legend(loc="lower right", frameon=False)
    save(fig, out, "fig1-waits")
    return True


def fig2(data, out):
    """Earth: chance of each step by each age under both readings, with the record."""
    rows = read(data, "fig2-earth.csv")
    rec = read(data, "fig2-record.csv")
    win = read(data, "fig2-window.csv")
    if rows is None:
        return False
    fig, axes = plt.subplots(1, 2, figsize=(TWO, 2.3), sharey=True)
    for a, h in zip(axes, ["gated", "hard"]):
        r = [x for x in rows if x["hypothesis"] == h]
        ages = [num(x["age_gyr"]) for x in r]
        for s in STEPS:
            if s == "animalAir":
                continue
            a.plot(ages, [num(x[s]) for x in r], color=COLOUR[s], lw=1.2, label=LABEL[s])
        for k, x in enumerate(rec or []):
            if x["step"] == "animalAir":
                continue
            lo, hi = num(x["lo_gyr"]), num(x["hi_gyr"])
            y = 1.05 + 0.04 * (k % 4)
            a.plot([lo, max(hi, lo + 0.03)], [y, y], color=COLOUR[x["step"]], lw=2.5, solid_capstyle="butt")
        if win:
            a.axvline(num(win[0]["end_gyr"]), color=MUTED, lw=0.7, ls="--")
        a.axvline(4.567, color=INK, lw=0.6, ls=":")
        a.set_xlim(0, 6.5)
        a.set_ylim(0, 1.22)
        a.set_yticks([0, 0.2, 0.4, 0.6, 0.8, 1.0])
        a.axhline(1.0, color=MUTED, lw=0.4)
        a.text(0.05, 1.19, "Earth's record", fontsize=5.5, color=MUTED, va="center")
        a.set_xlabel("age of the Earth (Gyr)")
        a.set_title("gated" if h == "gated" else "hard steps (observer selection)")
    axes[0].set_ylabel("P(step reached by age)")
    axes[1].legend(loc="center right", frameon=False, fontsize=6)
    save(fig, out, "fig2-earth")
    return True


def fig3(data, out):
    """Each chance step predicted from the other four, against Earth's record."""
    rows = read(data, "fig3-holdout.csv")
    if rows is None:
        return False
    fig, a = plt.subplots(figsize=(ONE, 2.2))
    for i, s in enumerate(CHANCE):
        y = len(CHANCE) - 1 - i
        for j, h in enumerate(["gated", "hard"]):
            r = [x for x in rows if x["hypothesis"] == h and x["step"] == s][0]
            yy = y + (0.15 if j == 0 else -0.15)
            a.plot([num(r["low_gyr"]), num(r["high_gyr"])], [yy, yy], color=HYP[h], lw=3, solid_capstyle="butt")
            a.scatter(num(r["median_gyr"]), yy, color="white", edgecolor=HYP[h], s=12, zorder=3)
        lo, hi = num(r["record_lo_gyr"]), num(r["record_hi_gyr"])
        a.plot([max(lo, 1e-3), hi], [y, y], color=INK, lw=1.2, marker="|", ms=6)
    a.set_xscale("log")
    a.set_yticks(range(len(CHANCE)))
    a.set_yticklabels([LABEL[s] for s in reversed(CHANCE)])
    a.set_xlabel("wait after the step's gate (Gyr)")
    a.plot([], [], color=A, lw=3, label="gated, 16-84 %")
    a.plot([], [], color=B, lw=3, label="hard, 16-84 %")
    a.plot([], [], color=INK, lw=1.2, label="Earth's record")
    a.legend(loc="upper center", bbox_to_anchor=(0.5, -0.22), ncol=3, frameon=False, fontsize=6)
    save(fig, out, "fig3-holdout")
    return True


def fig4(data, out):
    """Catalogue planets with liquid water: chance of each step by their measured age."""
    rows = read(data, "fig4-planets.csv")
    if rows is None:
        return False
    planets = []
    for r in rows:
        if r["planet"] not in planets and num(r["liquid_gyr"]) > 0:
            planets.append(r["planet"])
    show = ["life", "oxygenic", "oxygen", "animals"]
    fig, axes = plt.subplots(1, len(show) + 1, figsize=(TWO, 0.22 * len(planets) + 0.9), sharey=True)
    for a, s in zip(axes, show + ["ever animals"]):
        for i, p in enumerate(planets):
            y = len(planets) - 1 - i
            for j, h in enumerate(["gated", "hard"]):
                step = "animals" if s == "ever animals" else s
                r = [x for x in rows if x["planet"] == p and x["hypothesis"] == h and x["step"] == step][0]
                v = num(r["ever"]) if s == "ever animals" else num(r["by_now"])
                yy = y + (0.15 if j == 0 else -0.15)
                if s != "ever animals":
                    a.plot([num(r["by_now_low"]), num(r["by_now_high"])], [yy, yy], color=HYP[h], lw=1, alpha=0.6)
                a.scatter(v, yy, color=HYP[h], s=10, zorder=3)
        a.set_xlim(-0.03, 1.03)
        short = {"life": "life", "oxygenic": "O$_2$ photosynth.", "oxygen": "Great Oxid.", "animals": "animals"}
        a.set_title("animals ever" if s == "ever animals" else short[s] + " by now", fontsize=7)
        a.set_xticks([0, 0.5, 1])
    first = [x for x in rows if x["hypothesis"] == "gated" and x["step"] == "life"]
    names = {x["planet"]: f"{x['planet']} ({num(x['now_gyr']):.1f} Gyr)" for x in first}
    axes[0].set_yticks(range(len(planets)))
    axes[0].set_yticklabels([names[p] for p in reversed(planets)])
    axes[-1].scatter([], [], color=A, s=10, label="gated")
    axes[-1].scatter([], [], color=B, s=10, label="hard")
    axes[-1].legend(loc="lower right", frameon=False, fontsize=6)
    save(fig, out, "fig4-planets")
    return True


def fig5(data, out):
    """An Earth twin around stars of 0.1-1.2 M_sun: the window and the chance of animals and intelligence."""
    rows = read(data, "fig5-stars.csv")
    if rows is None:
        return False
    masses = sorted({num(r["mass_sun"]) for r in rows})
    fig, (a, b) = plt.subplots(2, 1, figsize=(ONE, 3.4), sharex=True, gridspec_kw={"height_ratios": [1, 1.4]})
    one = [next(r for r in rows if num(r["mass_sun"]) == m) for m in masses]
    a.plot(masses, [num(r["liquid_gyr"]) for r in one], color=INK, lw=1.2, marker="o", ms=2.5, label="liquid water")
    a.plot(masses, [num(r["light_gyr"]) for r in one], color=COLOUR["oxygenic"], lw=1, ls="--", label="water and light")
    for m, r in zip(masses, one):
        if r["closed_by"] == "airless":
            a.annotate("air lost", (m, num(r["liquid_gyr"])), fontsize=5, color=MUTED, xytext=(0, 4), textcoords="offset points", ha="center")
    a.set_ylabel("habitable time (Gyr)")
    a.legend(frameon=False, fontsize=6)
    for h in ["gated", "hard"]:
        for s, ls in (("animals", "-"), ("intelligence", ":")):
            v = [num(next(r for r in rows if num(r["mass_sun"]) == m and r["hypothesis"] == h and r["step"] == s)["ever"]) for m in masses]
            b.plot(masses, v, color=HYP[h], ls=ls, lw=1.2, marker="o", ms=2, label=f"{h}: {s}")
    b.set_yscale("symlog", linthresh=1e-3)
    b.set_ylim(0, 1)
    b.set_ylabel("P(before the window closes)")
    b.set_xlabel("stellar mass (M$_\\odot$)")
    b.legend(frameon=False, fontsize=5.5, loc="lower right")
    save(fig, out, "fig5-stars")
    return True


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        sys.exit(2)
    data, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    for f in (fig1, fig2, fig3, fig4, fig5):
        if not f(data, out):
            print(f"  {f.__name__}: no data, skipped")


if __name__ == "__main__":
    main()
