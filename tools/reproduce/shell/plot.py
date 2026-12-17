"""Generate the figure from the archived scenarios, with no external packages."""
import csv
from pathlib import Path
import sys


def figure(rows):
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="900" height="586" viewBox="0 0 900 586">',
             '<rect width="900" height="586" fill="#101d2b"/>',
             '<g font-family="system-ui,sans-serif" fill="#f3f6fa">']
    def label(x, y, s, size=15, color="#f3f6fa"):
        parts.append(f'<text x="{x}" y="{y}" fill="{color}" font-size="{size}">{s}</text>')
    blue, amber, grey = "#6edbde", "#ffba72", "#becbdb"
    label(32, 39, "Additional power required below the ice", 25)
    label(32, 69, "Gigawatts after radiogenic heat. Negative values indicate excess heat.", 16, grey)
    for name, levels, ticks, top in [
        ("Europa", [19,29,39], [-200,0,200,400,600,800], 108),
        ("Enceladus", [14,20,26], [0,10,20,30,40], 317)
    ]:
        label(32, top, name, 19)
        def x(v):
            return round(150+670*(v-ticks[0])/(ticks[-1]-ticks[0]), 2)
        for t in ticks:
            color = "#8b9caf" if t == 0 else "#334356"
            parts.append(f'<path d="M{x(t)} {top+12}v130" stroke="{color}"/>')
            label(x(t)-8, top+163, str(t), 14, grey)
        for j, km in enumerate(levels):
            y = top+33+j*43
            label(33, y+5, f"{km} km")
            values = [r for r in rows if r["body"] == name.lower() and int(r["km"]) == km
                      and r["n"] == "256" and r["valid"] == "1"]
            for r in values:
                color = amber if float(r["screen_nu"]) > 1 else blue
                # Offset only by viscosity. Brine variants can overlap.
                dy = [-12,-4,4,12][[1e13,1e14,1e15,1e16].index(float(r["eta"]))]
                parts.append(f'<circle cx="{x(float(r["missing_gw"]))}" cy="{y+dy}" r="4" fill="{color}"/>')
    label(32, 519, "●  Conductive screen", 16, blue)
    label(265, 519, "●  Convection flagged", 16, amber)
    label(32, 553, "Four viscosity rows per thickness. Brine variants overlap. Eight inverted profiles omitted.", 15, grey)
    return "\n".join(parts+["</g></svg>", ""])


if __name__ == "__main__":
    root = Path(sys.argv[1])
    rows = list(csv.DictReader((root/"budgets.csv").read_text(encoding="utf-8").splitlines()))
    (root/"power.svg").write_bytes(figure(rows).encode("utf-8"))
