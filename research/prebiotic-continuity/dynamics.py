"""Independent SVG view of registered comparison series. Run from this directory."""
import csv
from math import isfinite
from pathlib import Path
from statistics import median

ROOT = Path(__file__).resolve().parent
SEEDS = (*range(1, 9), 42)
TIMES = range(257)
BLUE = "#155ea4"
RED = "#bf470e"
GREEN = "#007969"
VIOLET = "#79469f"
INK = "#18354c"
GREY = "#4a6074"


def measurements():
    grid, memory = {}, {}
    with (ROOT / "convergence.csv").open() as f:
        for r in csv.DictReader(f):
            if (r["seed"] != "5" or r["order"] != "RD" or r["rate"] != "32"
                    or float(r["boundary"]) or float(r["shift"])):
                continue
            key = int(r["n"]), int(r["time"])
            if key in grid:
                raise ValueError("ambiguous grid run")
            grid[key] = float(r["bound"])
    with (ROOT / "memory.csv").open() as f:
        for r in csv.DictReader(f):
            key = r["case"], int(r["seed"]), int(r["time"])
            if key in memory:
                raise ValueError("ambiguous pulse run")
            memory[key] = float(r["signed"])
    bound = {n: [grid[n, t] for t in TIMES] for n in (8, 16, 32, 64)}
    diff = {n: [abs(grid[n, t]-grid[n*2, t]) for t in TIMES] for n in (8, 16, 32)}
    signed = {c: [median(memory[c, s, t] for s in SEEDS) for t in TIMES]
              for c in ("A", "B", "linearA", "linearB", "resetA", "resetB")}
    if any(memory["resetA", s, t] != memory["resetB", s, t]
           for s in SEEDS for t in range(32, 257)):
        raise ValueError("reset no longer eliminates paired input differences")
    return bound, diff, signed


def fmt(x, digits=4):
    return f"{x:.{digits}f}".replace(".", ",").replace("-", "−")


def text(x, y, value, size=16, color=INK, bold=False, anchor="start"):
    print(f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-weight="{700 if bold else 400}" '
          f'font-size="{size}" fill="{color}">{value}</text>')


def path(d, color, size=1, dash=""):
    pattern = f' stroke-dasharray="{dash}"' if dash else ""
    print(f'<path d="{d}" stroke="{color}" stroke-width="{size}"{pattern}/>')


def card(x, y, number, title, caption):
    print(f'<g transform="translate({x} {y})">')
    print('<rect width="616" height="398" rx="14" fill="white" stroke="#cfdae5"/>')
    text(22, 35, number, 18, BLUE, True)
    text(60, 35, title, 22, INK, True)
    text(22, 62, caption, 16, GREY)


def axes(lo, hi, ticks, marker=None):
    def pos(v):
        if not isfinite(v) or not lo <= v <= hi:
            raise ValueError(("point outside chart", v))
        return 279 - (v-lo)*192/(hi-lo)

    for value, label in ticks:
        yy = round(pos(value), 3)
        path(f"M78 {yy}h512", "#bacbdb" if not value else "#dce6ee")
        text(67, yy+5, label, 15, anchor="end")
    for t in range(0, 257, 64):
        text(78+2*t, 303, str(t), 15, anchor="middle")
    if marker:
        path(f"M{78+2*marker} 87v192", "#8195a9", 1.5, "4 5")
    return pos


def draw(series, pos, styles):
    for key, (color, dash, width) in styles.items():
        path("M"+" ".join(f"{78+2*t},{pos(v):.2f}" for t, v in enumerate(series[key])),
             color, width, dash)


def legend(entries, styles):
    for i, (key, name, value) in enumerate(entries):
        x, y = 24+294*(i % 2), 333+34*(i//2)
        color, dash, width = styles[key]
        path(f"M{x} {y}h34", color, width, dash)
        text(x+45, y+5, name)
        text(x+267, y+5, value, 16, color, True, "end")
    print("</g>")


def inset(bound, styles):
    # An explicit magnification of the late interval only.
    print('<rect x="223" y="139" width="370" height="131" rx="8" fill="#f3f7fa"/>')
    text(237, 159, "Увеличение фрагмента", 14, GREY)
    for v in (0.66, 0.69, 0.72):
        y = 244 - 1000*(v-0.66)
        path(f"M287 {y:.2f}h288", "#d0deea")
        text(278, round(y)+4, fmt(v, 2), 13, anchor="end")
    for t in (64, 128, 192, 256):
        text(287+1.5*(t-64), 262, str(t), 13, anchor="middle")
    for key, (color, dash, _) in styles.items():
        path("M"+" ".join(f"{287+1.5*(t-64):g},{244-1000*(bound[key][t]-0.66):.2f}"
                          for t in range(64, 257)), color, 2, dash)


def render():
    bound, diff, signed = measurements()
    print('<svg xmlns="http://www.w3.org/2000/svg" width="1320" height="1030" '
          'viewBox="0 0 1320 1030" font-family="Arial, sans-serif" fill="none" '
          'stroke-linecap="round" stroke-linejoin="round" role="img">')
    print('<title>С5. Пространственная сходимость и память состава</title>')
    print('<desc>Для seed 5 абсолютные расхождения среднего запаса на соседних сетках. '
          'Для девяти seed медианные разности компонент после импульсов и сброса.</desc>')
    print('<rect width="1320" height="1030" fill="#f3f7fa"/>')
    text(33, 45, "GENESIS   /   С5", 17, BLUE, True)
    text(218, 47, "Сходимость сетки и память состава", 30, INK, True)
    text(33, 81, "По горизонтали — модельное время t. Все величины безразмерны. "
         "Сверху показан сценарий open при seed 5, шаге 1/32 и порядке RD.", 17)

    grid_style = {8: (BLUE, "", 3.5), 16: (RED, "9 6", 3), 32: (GREEN, "2 5", 2.5)}
    card(32, 107, "01", "Средняя связанная доля S", "N — число ячеек на том же кольце. Значения при t = 256")
    pos = axes(0, .8, [(i*.2, fmt(i*.2, 1)) for i in range(5)])
    draw(bound, pos, grid_style)
    inset(bound, grid_style)
    legend([(n, f"N = {n}", fmt(bound[n][-1])) for n in grid_style], grid_style)

    card(672, 107, "02", "Расхождение соседних сеток", "Модуль разности средних S. Максимумы за весь интервал")
    pos = axes(0, .025, [(i*.005, fmt(i*.005, 3)) for i in range(6)], 64)
    path(f"M78 {pos(.01)}h512", VIOLET, 2, "6 4")
    draw(diff, pos, grid_style)
    for key, values in diff.items():
        m = max(values)
        print(f'<circle cx="{78+2*values.index(m)}" cy="{pos(m):.2f}" r="4" fill="{grid_style[key][0]}"/>')
    legend([(n, f"{n} → {2*n}", fmt(max(diff[n]), 5)) for n in grid_style]
           + [(0, "Допуск", "0,01000")], {**grid_style, 0: (VIOLET, "6 4", 2)})

    ticks = [(v, fmt(v, 1)) for v in (-.8, -.4, 0, .4, .8)]
    card(32, 523, "03", "После противоположных импульсов", "Медиана A − B по девяти seed. Воздействие до t = 8")
    styles = {"A": (BLUE, "", 3), "B": (RED, "", 3),
              "linearA": (GREEN, "", 3.5), "linearB": (VIOLET, "6 5", 2.5)}
    pos = axes(-.8, .8, ticks, 8)
    draw(signed, pos, styles)
    legend([(k, label, fmt(signed[k][-1])) for k, label in
            (("A", "Импульс A"), ("B", "Импульс B"),
             ("linearA", "A без усиления"), ("linearB", "B без усиления"))], styles)

    card(672, 523, "04", "Потеря различий при сбросе", "Медиана A − B по девяти seed. Полный сброс при t = 32")
    pos = axes(-.8, .8, ticks, 32)
    styles = {"resetA": (BLUE, "", 4), "resetB": (RED, "8 6", 2.8)}
    draw(signed, pos, styles)
    text(254, 226, "С t = 32 парные траектории", 16, GREY)
    text(254, 249, "совпадают для всех девяти seed.", 16, GREY)
    legend([(k, k, fmt(signed[k][-1])) for k in styles], styles)

    text(33, 954, "В панели 02 вертикаль отмечает конец исходной проверки при t = 64. "
         "Точки показывают максимумы при продлении наблюдения до 256.")
    text(33, 984, "Внизу A − B — средняя разность плотностей двух пар компонент. "
         "Числа в легендах нижних панелей даны для t = 256.")
    text(33, 1012, "Сохранение различий между историями совместимо с памятью состава. "
         "После сброса исчезает связь с выбором раннего импульса в этой паре опытов.")
    print("</svg>")


if __name__ == "__main__":
    render()
