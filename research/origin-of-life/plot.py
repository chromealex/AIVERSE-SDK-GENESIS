"""Plot the complete nine-seed trajectories as a standalone SVG."""
import csv
from html import escape
import math
from statistics import median
import sys

SEEDS = (*range(1, 9), 42)
TIMES = range(65)
PANELS = (
    ("01", "Подача энергии и распад", "Средняя связанная доля S", "bound",
     ("open", "cut", "closed", "depleted")),
    ("02", "Восстановление после потери", "Средняя связанная доля S", "bound",
     ("reset", "shock", "periodic")),
    ("03", "Конкуренция двух пар", "Средний локальный контраст |A − B| / S", "contrast",
     ("open", "random", "linear")),
    ("04", "Неоднородность среды", "Стандартное отклонение S по ячейкам", "spread",
     ("open", "gradient", "uniform", "porous")),
)
# Reuse symbols for scenarios that occur in more than one panel.
STYLES = {
    "open": ("Постоянный поток", "#1164b4", ""),
    "cut": ("Отключение", "#b74713", "8 5"),
    "closed": ("Нет притока", "#007f70", ""),
    "depleted": ("Начальный запас", "#7840a9", "2 5"),
    "reset": ("Сброс", "#1164b4", ""),
    "shock": ("Удар", "#b74713", "8 5"),
    "periodic": ("Период 8", "#007f70", ""),
    "random": ("Случайный граф", "#b74713", "8 5"),
    "linear": ("Нет усиления", "#007f70", ""),
    "gradient": ("Градиент", "#b74713", "8 5"),
    "uniform": ("Однородная", "#007f70", ""),
    "porous": ("Нет барьера", "#7840a9", "2 5"),
}


def read(rows):
    data = {}
    for r in rows:
        if r["case"] not in STYLES:
            continue
        t = float(r["time"])
        key = r["case"], int(r["seed"]), t
        if key in data or key[1] not in SEEDS or t not in TIMES:
            raise ValueError(f"duplicate or unexpected record {key}")
        data[key] = r
    return data


def series(data, case, metric):
    result = []
    for t in TIMES:
        values = [data[case, s, t][metric] for s in SEEDS]
        if metric == "contrast" and t == 0:
            # Empty initial system, undefined ratio. Never draw it as zero.
            continue
        x = list(map(float, values))
        if not all(math.isfinite(v) and v >= 0 for v in x):
            raise ValueError((case, metric, t))
        result.append((t, median(x)))
    return result


def text(x, y, value, size=16, color="#263d55", weight=400, anchor="start"):
    print(f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-size="{size}" '
          f'font-weight="{weight}" fill="{color}">{escape(value)}</text>')


def path(d, color, width=1, dash=""):
    pattern = f' stroke-dasharray="{dash}"' if dash else ""
    print(f'<path d="{d}" stroke="{color}" stroke-width="{width}"{pattern}/>')


def number(n):
    if 0 < n < 0.0005:
        return "<0,001"
    return f"{n:.3f}".replace(".", ",")


def panel(x, y, data, index, title, scale, metric, cases):
    curves = {c: series(data, c, metric) for c in cases}
    high = max(v for points in curves.values() for _, v in points)
    # Choose the first convenient tick size covering all the data.
    raw = (high or 1) / 4
    unit = 10 ** math.floor(math.log10(raw))
    step = next(m * unit for m in (1, 1.25, 1.5, 2, 2.5, 3, 4, 5, 6, 8, 10)
                if m * unit >= raw)
    print(f'<g transform="translate({x} {y})">')
    print('<rect width="616" height="381" rx="14" fill="white" stroke="#d4dfe8"/>')
    text(22, 34, index, 18, "#1164b4", 700)
    text(60, 34, title, 22, "#152b40", 700)
    text(23, 60, scale, 16, "#4c6176")
    # Chart footprint x=77..589, y=82..262. Draw the event windows behind curves.
    if index == "02":
        print('<rect x="333" y="82" width="32" height="180" fill="#fff1df"/>')
    for i in range(5):
        h = 262 - 45*i
        path(f"M77 {h}h512", "#d9e3eb")
        label = f"{i*step:.5f}".rstrip("0").rstrip(".").replace(".", ",")
        text(66, h+5, label, 15, anchor="end")
        left = 77 + 128*i
        text(left, 286, str(16*i), 15, anchor="middle")
    if index in ("01", "02"):
        path("M333 82v180", "#a47239", 1.5, "4 4")
    for j, (case, points) in enumerate(curves.items()):
        name, color, pattern = STYLES[case]
        coords = " ".join(f"{77+8*t},{262-45*v/step:.2f}" for t, v in points)
        path("M"+coords, color, 3, pattern)
        a, b = 23 + (j % 2)*294, 319 + (j // 2)*32
        path(f"M{a} {b}h29", color, 3, pattern)
        text(a+39, b+5, name, 16)
        text(a+268, b+5, number(points[-1][1]), 16, color, 700, "end")
    print("</g>")


def render(data):
    print('<svg xmlns="http://www.w3.org/2000/svg" width="1320" height="970" '
          'viewBox="0 0 1320 970" font-family="Arial, sans-serif" fill="none" '
          'stroke-linecap="round" stroke-linejoin="round" role="img">')
    print('<title>С5. Динамика абстрактных структур</title>')
    print('<desc>Медианы девяти прогонов в каждом сценарии. В легенде указаны конечные значения.</desc>')
    print('<rect width="1320" height="970" fill="#f3f7fa"/>')
    text(33, 45, "GENESIS   /   С5", 17, "#1164b4", 700)
    text(216, 47, "Динамика абстрактных структур", 30, "#152b40", 700)
    text(33, 82, "По горизонтали — модельное время. Все величины безразмерны. "
         "Линии показывают медиану по 9 значениям seed в каждый момент.", 17)
    for i, spec in enumerate(PANELS):
        panel(32 + 640*(i % 2), 107 + 400*(i // 2), data, *spec)
    text(33, 920, "Числа в легендах даны для t = 64. В момент 32 отключается поток (01) "
         "или происходит сброс (02). Заливка отмечает удар с 32 до 36.", 16)
    text(33, 948, "Совпадающие линии могут перекрываться. При S = 0 контраст не определён. "
         "В панели 03 первый отсчёт при t = 1.", 16)
    print("</svg>")


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="utf-8") as f:
        render(read(csv.DictReader(f)))
