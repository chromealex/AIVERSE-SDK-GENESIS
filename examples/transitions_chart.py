#!/usr/bin/env python3
"""Строит или проверяет временные ряды расчёта GENESIS."""
import argparse
import json
from pathlib import Path
import subprocess
from xml.sax.saxutils import escape


DESTINATION = Path(__file__).resolve().parents[1] / "docs" / "transitions.svg"
INK, MUTED, GRID = "#112f3c", "#405d69", "#cedbd8"
TEAL, BLUE, PLUM, OCHRE = "#00766a", "#1a5d93", "#77458b", "#af5423"
LEFT, RIGHT, HEIGHT = 405, 1520, 144
AGE_MARKS = (0, 1000000, 2000000, 3000000, 4000000, 4540000)


def snapshot(bridge):
    request = json.dumps({"interval": 1, "mapInterval": 1})
    data = json.loads(subprocess.check_output([bridge.resolve(), request, "--earth-transitions"]))
    rows = data["history"]
    if (data["schema"], data["experiment"], len(rows)) != (15, "earthTransitions", 513):
        raise ValueError("Ожидалось 513 состояний earthTransitions версии 15")
    for tick, row in enumerate(rows):
        if row["tick"] != tick or row["planet"]["ageMilliMa"] != (4540000 * tick + 256) // 512:
            raise ValueError("Нарушена временная шкала")
        previous = rows[tick-1]["oxygenation"]["producedMmol"] if tick else 0
        if row["oxygenation"]["producedMmol"] != previous + row["fixedMmol"]:
            raise ValueError("Образование кислорода расходится с накопленным производством")
        p = row["spatialChemistry"]["dissolvedPMmol"]
        if len(p) != 64 or min(p) < 0 or sum(p) != row["geology"]["dissolvedPMmol"]:
            raise ValueError("Запасы фосфора расходятся с общим балансом")
        shares = row["multicellularity"]["sharesPpm"]
        if len(shares) != 3 or min(shares) < 0 or sum(shares) not in (0, 1000000):
            raise ValueError("Нарушен баланс долей стратегий")
        iso = row["isolation"]
        if not 0 <= iso["fstPermille"] <= 1000 or iso["fstDefined"] not in (0, 1):
            raise ValueError("Некорректная оценка FST")
    return rows


def label(x, y, value, size=19, color=INK, bold=False, align="start"):
    return (f'<text x="{x}" y="{y}" text-anchor="{align}" font-size="{size}" '
            f'font-weight="{700 if bold else 400}" fill="{color}">{escape(str(value))}</text>')


def decimal(value, digits=3):
    return f"{value:.{digits}f}".rstrip("0").rstrip(".").replace(".", ",")


def x_position(age):
    return LEFT + (RIGHT - LEFT) * age / 4540000


def scale(values):
    peak = max((v for v in values if v is not None), default=0)
    unit = 10 ** max(0, len(str(peak)) - 2)
    return max(2, (peak + 2 * unit - 1) // (2 * unit) * 2 * unit)


def render(rows):
    x = [x_position(r["planet"]["ageMilliMa"]) for r in rows]
    produced = [r["fixedMmol"] for r in rows]
    stock = [r["oxygenPpm"] for r in rows]
    fst = [r["isolation"]["fstPermille"] if r["isolation"]["fstDefined"] else None for r in rows]
    shares = [r["multicellularity"]["sharesPpm"] for r in rows]
    phosphorus = [r["spatialChemistry"]["dissolvedPMmol"] for r in rows]
    land = [sum(p[:32]) for p in phosphorus]
    ocean = [sum(p[32:]) for p in phosphorus]
    status = rows[-1]["oxygenation"]
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1350" '
        'viewBox="0 0 1600 1350" role="img" aria-labelledby="title description">',
        '<title id="title">GENESIS · Кислород и жизнь на модельной планете</title>',
        '<desc id="description">Пять временных рядов на одной шкале возраста. '
        'Показаны производство и содержание кислорода, различия частот маркера, '
        'доли трёх стратегий и запасы растворённого фосфора.</desc>',
        '<rect width="1600" height="1350" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(62, 49, "AIVERSE    /    GENESIS", 19, TEAL, True),
        label(62, 110, "Кислород и жизнь на модельной планете", 45, bold=True),
        label(1530, 49, "Базовая модель   ·   512 шагов", 20, TEAL, True, "end"),
        '<path d="M62 141H1538" stroke="#a8bfbb"/>',
    ]
    for y in (180, 1189):
        parts.append(label(62, y, "Возраст, млрд лет", 21, MUTED, True))
        for age in AGE_MARKS:
            parts.append(label(x_position(age), y, decimal(age / 1000000), 19, MUTED, align="middle"))

    def panel(top, title, maximum, legends, divisor=1):
        parts.append(label(62, top+22, title, 23, bold=True))
        for i, (name, color) in enumerate(legends):
            y = top + 60 + i * 31
            if color:
                parts.append(f'<rect x="62" y="{y-13}" width="19" height="12" rx="2" fill="{color}"/>')
            parts.append(label(91 if color else 62, y, name, 18, MUTED))
        for age in AGE_MARKS:
            parts.append(f'<path d="M{x_position(age):.2f} {top}v{HEIGHT}" stroke="{GRID}"/>')
        for value in (0, maximum // 2, maximum):
            y = top + HEIGHT - HEIGHT * value / maximum
            parts.extend((f'<path d="M{LEFT} {y}H{RIGHT}" stroke="{GRID}"/>',
                          label(LEFT-15, y+6, decimal(value / divisor), 17, MUTED, align="end")))

        def series(values, color, dashed=False):
            path = []
            start = True
            for point, value in zip(x, values):
                if value is None:
                    start = True
                    continue
                y = top + HEIGHT - HEIGHT * value / maximum
                if start:
                    path.append(f"M{point:.2f} {y:.2f}l0 0")
                else:
                    path.append(f"L{point:.2f} {y:.2f}")
                start = False
            if path:
                dash = ' stroke-dasharray="8 6"' if dashed else ""
                parts.append(f'<path d="{"".join(path)}" fill="none" stroke="{color}" '
                             f'stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"{dash}/>')
        return series

    panel(211, "Образование O₂", scale(produced), [("ммоль за шаг", TEAL)])(produced, TEAL)
    panel(410, "Запас O₂", scale(stock), [("Доля в модели, ppm", BLUE)])(stock, BLUE)
    panel(609, "Различия FST", scale(fst), [("Водная линия со светом", PLUM),
          ("Пробел, если индекс", None), ("не определён", None)], 1000)(fst, PLUM)
    colors = ("#236884", "#d59140", "#78558d")
    panel(808, "Доли стратегий, %", 1000000, [("Одиночная", colors[0]), ("Колониальная", colors[1]),
          ("Разделение труда", colors[2])], 10000)
    # Each horizontal bin belongs to one sample. Empty bins mean no population.
    for i, ratios in enumerate(shares):
        lo = LEFT if i == 0 else (x[i-1] + x[i]) / 2
        hi = RIGHT if i == len(x)-1 else (x[i] + x[i+1]) / 2
        y = 808 + HEIGHT
        for color, value in zip(colors, ratios):
            if value:
                h = HEIGHT * value / 1000000
                y -= h
                parts.append(f'<rect x="{lo:.3f}" y="{y:.3f}" width="{hi-lo:.3f}" height="{h:.3f}" '
                             f'fill="{color}" shape-rendering="crispEdges"/>')
    series = panel(1007, "Фосфор в растворе", scale(land + ocean),
                   [("Суша, ммоль", OCHRE), ("Океан, ммоль", BLUE)])
    series(land, OCHRE)
    series(ocean, BLUE, True)

    def event(key):
        tick = status[key]
        return "нет" if tick < 0 else decimal(rows[tick]["planet"]["ageMilliMa"] / 1000000) + " млрд лет"

    threshold = status["thresholdPpm"]
    length = status["persistenceTicks"]
    parts.extend((
        '<path d="M62 1220H1538" stroke="#a8bfbb"/>',
        label(62, 1263, f"Первое достижение {threshold} ppm O₂ в модели — {event('firstCrossing')}.", 21, bold=True),
        label(62, 1305, f"Начало первой серии из {length} шагов подряд на этом уровне или выше — {event('firstSustained')}.", 20, MUTED),
        "</g>", "</svg>", "",
    ))
    return "\n".join(parts).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path, help="Исполняемый файл specimens0")
    parser.add_argument("--write", action="store_true", help="Обновить docs/transitions.svg")
    args = parser.parse_args()
    svg = render(snapshot(args.bridge))
    if args.write:
        DESTINATION.write_bytes(svg)
        print("Обновлён docs/transitions.svg")
    elif not DESTINATION.is_file() or DESTINATION.read_bytes() != svg:
        raise SystemExit("docs/transitions.svg отсутствует или отличается от расчёта GENESIS")
    else:
        print("docs/transitions.svg совпадает с расчётом GENESIS")


if __name__ == "__main__":
    main()
