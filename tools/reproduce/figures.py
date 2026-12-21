#!/usr/bin/env python3
"""Draw the data figures of paper A from the CSV files of `genesis_paper`.

    python3 tools/reproduce/figures.py <data dir> <figures dir>

Reads figN-slug.csv from the data directory and writes figN-slug.pdf and
figN-slug.png to the figures directory (names agreed in paper/A/figures.md).
A figure whose data file is missing is skipped with a note, so the script runs
on any checkout. Needs matplotlib only; the PDFs carry no creation date, so the
same data gives the same bytes.
"""
import csv
import os
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.colors  # noqa: E402,F401
from matplotlib.patches import Patch  # noqa: E402
import matplotlib.pyplot as plt  # noqa: E402

plt.rcParams.update({
    "font.size": 8, "axes.titlesize": 8, "axes.labelsize": 8, "legend.fontsize": 7,
    "xtick.labelsize": 7, "ytick.labelsize": 7, "figure.dpi": 150, "savefig.dpi": 300,
    "axes.spines.top": False, "axes.spines.right": False, "pdf.fonttype": 42,
    "svg.hashsalt": "genesis", "path.simplify": False,
})
ONE = 3.4    # one journal column, inches
TWO = 7.0    # full page width
INK, MUTED, A, B, C, D = "#222222", "#888888", "#1f5fa8", "#c4572a", "#3a8a3a", "#8a5fb0"


def read(data, name):
    path = os.path.join(data, name)
    if not os.path.exists(path):
        return None
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def num(x):
    return float(x) if x not in ("", None) else float("nan")


def save(fig, out, slug):
    for ext in ("pdf", "png"):
        meta = {"CreationDate": None, "ModDate": None} if ext == "pdf" else {"Software": None}
        fig.savefig(os.path.join(out, f"{slug}.{ext}"), bbox_inches="tight", metadata=meta)
    plt.close(fig)
    print(f"  {slug}.pdf / .png")


def fig2(data, out):
    """Every validation row: model against reference, normalised to the reference, with its band."""
    rows = read(data, "fig2-validation.csv")
    if rows is None:
        return False
    rows = [r for r in rows if num(r["reference"]) != 0]   # pressure rows (reference 0) are drawn in fig7
    fig, a = plt.subplots(figsize=(TWO, 0.15 * len(rows) + 0.8))
    labels = []
    for i, r in enumerate(rows):
        ref, lo, hi, m = num(r["reference"]), num(r["low"]), num(r["high"]), num(r["model"])
        y = len(rows) - 1 - i
        a.plot([(lo - ref) / abs(ref), (hi - ref) / abs(ref)], [y, y], color=MUTED, lw=3, alpha=0.5, solid_capstyle="butt")
        colour = A if r["result"] == "pass" else B if r["result"] == "known miss" else "red"
        x = (m - ref) / abs(ref)
        a.scatter(max(min(x, 0.58), -0.58), y, color=colour, s=14, zorder=3, marker="o" if abs(x) <= 0.58 else ">" if x > 0 else "<")
        labels.append(f"{r['group']}: {r['check']}")
    a.axvline(0, color=INK, lw=0.6)
    a.set_yticks(range(len(rows)))
    a.set_yticklabels(list(reversed(labels)), fontsize=5.5)
    a.set_xlabel("(model $-$ reference) / reference;  bar: accepted band;  blue: pass, orange: known miss")
    a.set_xlim(-0.6, 0.6)
    save(fig, out, "fig2-validation")
    return True


def fig3(data, out):
    rows = read(data, "fig3-lbl-olr.csv")
    if rows is None:
        return False
    lbl = [num(r["olr_lbl"]) for r in rows]
    mod = [num(r["olr_model"]) for r in rows]
    err = [m - l for m, l in zip(mod, lbl)]
    ts = [num(r["surface_k"]) for r in rows]
    co2 = [max(num(r["co2_ppm"]), 0.1) for r in rows]
    wet = [num(r["wet"]) > 0 for r in rows]
    fig, (a, b) = plt.subplots(1, 2, figsize=(TWO, 2.8))
    for w, m, lab in ((True, "o", "wet"), (False, "s", "dry")):
        idx = [i for i, k in enumerate(wet) if k == w]
        a.scatter([lbl[i] for i in idx], [mod[i] for i in idx], s=10, marker=m, color=A if w else B, label=lab)
        sc = b.scatter([ts[i] for i in idx], [err[i] for i in idx], s=12, marker=m, c=[co2[i] for i in idx],
                       cmap="viridis", norm=matplotlib.colors.LogNorm(vmin=0.1, vmax=1e6), label=lab)
    lo, hi = min(lbl + mod), max(lbl + mod)
    a.plot([lo, hi], [lo, hi], color=MUTED, lw=0.8)
    a.set_xlabel("OLR, line by line (W m$^{-2}$)")
    a.set_ylabel("OLR, GENESIS column (W m$^{-2}$)")
    a.legend(frameon=False)
    rms = (sum(e * e for e in err) / len(err)) ** 0.5
    a.set_title(f"{len(rows)} airs, rms error {rms:.2f} W m$^{{-2}}$")
    b.axhline(0, color=MUTED, lw=0.8)
    b.set_xlabel("surface temperature (K)")
    b.set_ylabel("model $-$ line by line (W m$^{-2}$)")
    fig.colorbar(sc, ax=b, label="CO$_2$ (ppm)")
    save(fig, out, "fig3-lbl-olr")
    return True


def fig4(data, out):
    rows = read(data, "fig4-shortwave-teff.csv")
    if rows is None:
        return False
    t = [num(r["star_k"]) for r in rows]
    fig, a = plt.subplots(figsize=(ONE, 2.6))
    a.plot(t, [num(r["albedo_clear"]) for r in rows], color=A, ls=":", label="clear sky")
    a.plot(t, [num(r["albedo_clouds"]) for r in rows], color=A, label="Earth's cloud cover")
    a.plot(t, [num(r["albedo_locked_deck"]) for r in rows], color=D, label="locked day-side deck")
    tw = [(x, num(r["albedo_twin"])) for x, r in zip(t, rows) if r["climate_twin"] == "temperate"]
    if tw:
        a.plot([x for x, _ in tw], [y for _, y in tw], color=INK, lw=0.8, ls="--", label="derived Earth twin (temperate only)")
    a.axvline(5772, color=MUTED, lw=0.6, ls=":")
    a.set_xlabel("stellar effective temperature (K)")
    a.set_ylabel("Bond albedo at 288 K, Earth's air")
    a.legend(frameon=False, fontsize=6)
    save(fig, out, "fig4-shortwave-teff")
    return True


def fig5(data, out):
    rows = read(data, "fig5-locked-clouds.csv")
    if rows is None:
        return False
    # The sweep ends where the planet runs away (no ocean, no deck).
    sweep = [r for r in rows if r["source"] == "model" and r["star_k"] == "3300" and r.get("climate", "temperate") != "runaway"]
    fig, a = plt.subplots(figsize=(ONE, 2.6))
    a.plot([num(r["flux_wm2"]) for r in sweep], [num(r["albedo"]) for r in sweep], color=A, label="model, 3300 K star")
    marks = {"SAM": ("o", INK), "CAM3": ("^", B), "ExoCAM": ("s", D), "model": ("x", A)}
    for src, (m, col) in marks.items():
        pts = [r for r in rows if r["source"] == src and not (src == "model" and r["star_k"] == "3300")]
        xs, ys = [num(r["flux_wm2"]) for r in pts], [num(r["albedo"]) for r in pts]
        label = src + (" (open: fitted)" if src == "SAM" else "")
        if m == "x":
            a.scatter(xs, ys, marker=m, s=24, zorder=3, color=col, label=label)
        else:
            a.scatter(xs, ys, marker=m, s=24, zorder=3, edgecolor=col, label=label,
                      facecolor=["none" if r["fitted"] == "1" else col for r in pts])
    for x, y, lab in ((900, 0.18, "TRAPPIST-1e"), (1510, 0.37, "K2-72e")):
        a.annotate(lab, (x, y), fontsize=5, xytext=(4, -9), textcoords="offset points")
    a.set_xlabel("stellar flux (W m$^{-2}$)")
    a.set_ylabel("Bond albedo, locked aqua planet")
    a.legend(frameon=False, fontsize=6)
    save(fig, out, "fig5-locked-clouds")
    return True


def fig6(data, out):
    rows = read(data, "fig6-hz-edges.csv")
    if rows is None:
        return False
    t = [num(r["star_k"]) for r in rows]
    col = lambda k: [num(r[k]) for r in rows]  # noqa: E731
    fig, a = plt.subplots(figsize=(ONE, 3.5))
    a.plot(col("k14_runaway"), t, color=B, lw=1.2, label="runaway, Kopparapu et al. 2014")
    a.scatter(col("column_runaway"), t, color=B, s=10, label="runaway, column")
    a.plot(col("k14_maxgh"), t, color=A, lw=1.2, label="max. greenhouse, Kopparapu et al. 2014")
    a.scatter(col("column_maxgh"), t, color=A, s=10, label="max. greenhouse, column (8 bar)")
    a.plot(col("twin_freeze"), t, color=INK, lw=0.8, ls="--", label="model Earth twin freezes below")
    a.invert_xaxis()
    a.set_xlabel("stellar flux ($S_\\oplus$)")
    a.set_ylabel("stellar effective temperature (K)")
    # legend below the axes: the curves span the plot's whole height on both sides
    a.legend(frameon=False, fontsize=5.5, ncol=2, loc="upper center", bbox_to_anchor=(0.5, -0.16))
    save(fig, out, "fig6-hz-edges")
    return True


def fig7(data, out):
    rows = read(data, "fig7-shoreline.csv")
    line = read(data, "fig7-shoreline-line.csv")
    if rows is None or line is None:
        return False
    fig, a = plt.subplots(figsize=(ONE, 3.0))
    a.plot([num(r["vesc_kms"]) for r in line], [num(r["xuv_rel"]) for r in line], color=INK, lw=1,
           label=f"shoreline s={line[0]['scale']}, n={line[0]['exponent']}")
    style = {"jwst": ("o", A, "JWST rocky planets"), "solar": ("D", C, "Solar System"), "lava": ("s", B, "lava worlds")}
    seen = set()
    for r in rows:
        m, col, lab = style[r["group"]]
        thick = num(r["band_low_bar"]) >= 0.1
        a.scatter(num(r["vesc_kms"]), num(r["xuv_rel"]), marker=m, facecolor=col if thick else "white", edgecolor=col, s=22,
                  zorder=3, label=None if lab in seen else lab)
        seen.add(lab)
        if r["loo_right"] == "0":
            a.scatter(num(r["vesc_kms"]), num(r["xuv_rel"]), marker="x", color="red", s=40, zorder=4,
                      label=None if "loo" in seen else "wrong when held out")
            seen.add("loo")
        if r["group"] != "jwst" or r["loo_right"] == "0":   # the JWST cluster is too dense to label every planet
            a.annotate(r["body"], (num(r["vesc_kms"]), num(r["xuv_rel"])), fontsize=5, xytext=(4, -2), textcoords="offset points")
    a.set_xscale("log")
    a.set_yscale("log")
    a.set_xlabel("escape velocity (km s$^{-1}$)")
    a.set_ylabel("cumulative XUV dose (Earth = 1)")
    a.legend(frameon=False, loc="upper left", fontsize=5.5)
    a.text(0.98, 0.02, "filled: thick air observed", transform=a.transAxes, ha="right", fontsize=5.5, color=MUTED)
    save(fig, out, "fig7-shoreline")
    return True


def fig8(data, out):
    rows = read(data, "fig8-verdicts.csv")
    if rows is None:
        return False
    planets = list(dict.fromkeys(r["planet"] for r in rows))
    kinds = ["temperate", "frozen", "runaway", "airless", "envelope"]
    colours = {"temperate": C, "frozen": A, "runaway": B, "airless": MUTED, "envelope": D, "dry": "#d8b365", "giant-star": INK}
    other = sorted({r["verdict"] for r in rows if r["kind"] == "climate"} - set(kinds))
    fig, a = plt.subplots(figsize=(ONE, 0.22 * len(planets) + 0.9))
    for i, p in enumerate(planets):
        left = 0
        sub = {r["verdict"]: num(r["share"]) for r in rows if r["planet"] == p and r["kind"] == "climate"}
        for k in kinds + other:
            v = sub.get(k, 0)
            if v:
                a.barh(len(planets) - 1 - i, v, left=left, color=colours.get(k, INK), height=0.75)
                left += v
    a.set_yticks(range(len(planets)))
    a.set_yticklabels(list(reversed(planets)))
    a.set_xlim(0, 1)
    a.set_xlabel(f"share of {rows[0]['samples']} samples within the catalogue errors")
    present = [k for k in kinds + other if any(r["verdict"] == k and r["kind"] == "climate" for r in rows)]
    a.legend(handles=[Patch(color=colours.get(k, INK), label=k) for k in present],
             frameon=False, ncol=3, fontsize=6, loc="upper center", bbox_to_anchor=(0.5, -0.18))
    save(fig, out, "fig8-verdicts")
    return True


def fig9(data, out):
    rows = read(data, "fig9-timelines.csv")
    if rows is None:
        return False
    planets = list(dict.fromkeys(r["planet"] for r in rows))
    stages = ["none", "subsurface", "microbial", "plants", "animals"]
    colours = {"none": "#eeeeee", "subsurface": "#c9d8e8", "microbial": "#9cc59c", "plants": C, "animals": "#1d5e1d"}
    fig, a = plt.subplots(figsize=(TWO, 0.22 * len(planets) + 1.0))
    for i, p in enumerate(planets):
        pr = [r for r in rows if r["planet"] == p]
        y = len(planets) - 1 - i
        spans = []
        for j, r in enumerate(pr):
            key = "gone" if r["climate"] == "giant-star" else r["stage"]
            t1 = num(pr[j + 1]["age_gyr"]) if j + 1 < len(pr) else 20.5
            if spans and spans[-1][0] == key:
                spans[-1][2] = t1
            else:
                spans.append([key, num(r["age_gyr"]), t1])
        for key, t0, t1 in spans:
            gone = key == "gone"
            r = {"stage": key}
            a.barh(y, t1 - t0, left=t0, color="white" if gone else colours[r["stage"]], edgecolor="#cccccc" if gone else "none",
                   hatch="////" if gone else None, height=0.75)
        age = num(pr[0]["measured_age_gyr"])
        if age == age:
            a.plot([age], [y], marker="v", color=INK, ms=4, zorder=4)
    a.set_yticks(range(len(planets)))
    a.set_yticklabels(list(reversed(planets)))
    a.set_xlabel("age (Gyr);  triangle: measured age")
    a.set_xlim(0.5, 20.5)
    handles = [Patch(color=colours[s], label=s) for s in stages]
    handles.append(Patch(facecolor="white", edgecolor="#cccccc", hatch="////", label="star left the main sequence"))
    a.legend(handles=handles, frameon=False, ncol=6, fontsize=6, loc="upper center", bbox_to_anchor=(0.5, -0.14))
    save(fig, out, "fig9-timelines")
    return True


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    data, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    print(f"figures.py: {data} -> {out}")
    missing = [f.__name__ for f in (fig2, fig3, fig4, fig5, fig6, fig7, fig8, fig9) if not f(data, out)]
    for m in missing:
        print(f"  {m} skipped: no data")
    return 0


if __name__ == "__main__":
    sys.exit(main())
