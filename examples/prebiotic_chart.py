#!/usr/bin/env python3
"""Сравнивает образование структур и развитие популяций с копированием и без него."""
import argparse
import json
from pathlib import Path
import subprocess

from carbon_chart import HEIGHT, LEFT, MARKS, RIGHT, panel, position
from complexity_chart import COLORS, DASHES, GRID, MUTED, label, scale


DESTINATION = Path(__file__).resolve().parents[1] / "docs" / "prebiotic.svg"


def snapshot(bridge, control=False):
    request = {"interval": 1}
    if control:
        request["copyingPermille"] = 0
    data = json.loads(subprocess.check_output([bridge.resolve(), json.dumps(request), "--earth-prebiotic"]))
    rows = data["history"]
    if (data["schema"], data["experiment"], len(rows)) != (19, "earthPrebiotic", 513):
        raise ValueError("Ожидалось 513 состояний earthPrebiotic версии 19")
    cfg = data["settings"]
    if cfg["prebiotic"] != 1 or (cfg["copyingPermille"] == 0) != control:
        raise ValueError("Неожиданные настройки копирования")
    if not data["elementBalance"] or data["energyResidualJ"] or data["sinkResidualMilliJ"]:
        raise ValueError("Нарушен баланс вещества или энергии")
    bound = 0
    for tick, row in enumerate(rows):
        p = row["prebiotic"]
        if row["tick"] != tick or (control and p["copied"]):
            raise ValueError(f"Нарушен порядок шагов или контроль копирования на шаге {tick}")
        if (len(p["counts"]) != 3 or min(p["counts"]) < 0 or p["exact"] + p["errors"] != p["copied"]
                or sum(p["copiesByClass"]) != p["copied"] or sum(p["counts"]) != p["boundMmol"]
                or min(p["assembled"], p["exact"], p["errors"]) < 0):
            raise ValueError(f"Нарушен учёт вариантов на шаге {tick}")
        bound += p["inputMmol"] - p["releasedMmol"] - p["transferredMmol"]
        if bound != p["boundMmol"] or bound < 0:
            raise ValueError(f"Нарушен баланс углерода структур на шаге {tick}")
        if p["firstPopulation"] > tick or (control and p["firstPopulation"] >= 0):
            raise ValueError(f"Неожиданный переход на шаге {tick}")
    return cfg, rows


def early_panel(top, title, unit, series, first, last):
    yield label(62, top + 18, title, 23, bold=True)
    yield label(62, top + 46, unit, 17, MUTED)
    yield label(359, top + 46, "Максимум", 16, MUTED, True, "end")
    maximum = scale(max(max(values) for _, values in series))
    for value in (0, maximum // 2, maximum):
        y = top + HEIGHT * (1 - value / maximum)
        yield f'<path d="M{LEFT} {y}H{RIGHT}" stroke="{GRID}"/>'
        yield label(LEFT - 15, y + 6, value, 17, MUTED, align="end")
    step = (RIGHT - LEFT) / (last - first)
    for tick in range(first, last + 1):
        x = LEFT + (tick - first) * step
        if tick == last or ((tick - first) % max(1, (last - first + 11) // 12) == 0
                            and (last - tick) * step >= 60):
            yield f'<path d="M{x:.2f} {top}v{HEIGHT}" stroke="{GRID}"/>'
            if top == 211:
                yield label(f"{x:.2f}", 180, tick, 19, MUTED, align="middle")
    for i, (name, values) in enumerate(series):
        dash = f' stroke-dasharray="{DASHES[i]}"' if DASHES[i] else ""
        pen = f'stroke="{COLORS[i]}" stroke-width="2.8" stroke-linecap="round"{dash}'
        y = top + 76 + i * 30
        yield f'<path d="M62 {y - 6}h29" {pen}/>'
        yield label(103, y, name, 17, MUTED)
        yield label(359, y, max(values), 17, COLORS[i], True, "end")
        points = [(LEFT + j * step, top + HEIGHT * (1 - value / maximum)) for j, value in enumerate(values)]
        path = " ".join(f"{x:.2f},{y:.2f}" for x, y in points)
        yield f'<polyline points="{path}" fill="none" stroke-linejoin="round" {pen}/>'
        if step >= 16:
            for x, y in points:
                yield f'<circle cx="{x:.2f}" cy="{y:.2f}" r="3.3" fill="{COLORS[i]}"/>'


def render(base, control):
    trials = (("Базовый расчёт", base), ("Без копирования", control))
    start = min((r["tick"] for _, rows in trials for r in rows if r["prebiotic"]["assembled"]), default=1)
    transition = base[-1]["prebiotic"]["firstPopulation"]
    first = max(0, min(492, start - 2))
    last = min(512, max(first + 20, transition + 3))
    zoom = [r["prebiotic"] for r in base[first:last + 1]]
    caption = f"Переход на шаге {transition}" if transition >= 0 else "Перехода нет"
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1740" '
        'viewBox="0 0 1600 1740" role="img" aria-labelledby="title description">',
        '<title id="title">GENESIS · От первых структур к популяции</title>',
        '<desc id="description">На увеличенном участке видны запас углерода, источники структур, '
        'числа вариантов и глубина копирования. На полной шкале сравниваются численность '
        'и живой углерод в базовом опыте и в контроле без копирования.</desc>',
        '<rect width="1600" height="1740" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(62, 49, "AIVERSE    /    GENESIS", 19, COLORS[0], True),
        label(62, 110, "От первых структур к популяции", 45, bold=True),
        label(1530, 49, "Базовый расчёт   ·   " + caption, 20, COLORS[0], True, "end"),
        '<path d="M62 141H1538" stroke="#a8bfbb"/>',
        label(62, 180, "Первые структуры   ·   шаг модели", 21, MUTED, True),
    ]
    bound = [(name, [r["prebiotic"]["boundMmol"] for r in rows[first:last + 1]]) for name, rows in trials]
    events = [(name, [p[key] for p in zoom]) for name, key in
              (("Сборка", "assembled"), ("Точные копии", "exact"), ("Копии с изменением", "errors"))]
    classes = [(name, [p["counts"][i] for p in zoom])
               for i, name in enumerate(("Быстрый", "Промежуточный", "Стойкий"))]
    depth = [("Рекорд глубины", [p["maxDepth"] for p in zoom]),
             ("Серия без сборки", [p["noAssemblyStreak"] for p in zoom])]
    for top, title, unit, series in (
        (211, "Углерод структур", "Запас, ммоль C", bound),
        (431, "Образование структур", "За шаг, базовый расчёт", events),
        (651, "Состав структур", "Число, базовый расчёт", classes),
        (871, "Точные копии", "Шаги, базовый расчёт", depth),
    ):
        parts.extend(early_panel(top, title, unit, series, first, last))
    parts.extend(('<path d="M62 1074H1538" stroke="#a8bfbb"/>',
                  label(62, 1112, "Весь опыт   ·   шаг модели", 21, MUTED, True)))
    for tick in MARKS:
        parts.append(label(f"{position(tick):.2f}", 1112, tick, 19, MUTED, align="middle"))
    population = [(name, [r["planet"]["population"] for r in rows]) for name, rows in trials]
    living = [(name, [sum(r["biomass"]["livingMmol"]) for r in rows]) for name, rows in trials]
    parts.extend(panel(1140, "Численность групп", "Условные единицы", population))
    parts.extend(panel(1360, "Живая биомасса", "Запас, ммоль C", living))
    parts.extend((
        '<path d="M62 1570H1538" stroke="#a8bfbb"/>',
        label(62, 1612, "Вверху слева даны максимумы в окне. В серию входят шаги подряд с точной копией при выключенной сборке.", 19, MUTED),
        label(62, 1652, "При переходе углерод покидает запас структур. Внизу показаны популяции и их живой углерод на всей шкале.", 19, MUTED),
        label(62, 1692, "В контроле отключено только копирование. Порог перехода задан в модели. Шаг не равен биологическому поколению.", 19, MUTED),
        '</g>', '</svg>', '',
    ))
    return "\n".join(parts).encode("utf-8")


def mobility_chart(bridge):
    trials = []
    baseline = None
    for mobility in (1000, 500, 0):
        request = dict(interval=1, mapInterval=1, mobilityPermille=mobility, seed=42)
        response = json.loads(subprocess.check_output([bridge.resolve(), json.dumps(request), "--earth-prebiotic"]))
        cfg, rows = response["settings"], response["history"]
        assert len(rows) == 513 and response["schema"] == 19 and cfg.pop("mobilityPermille") == mobility
        assert baseline is None or baseline == cfg
        baseline = cfg
        region = rows[-1]["prebiotic"]["foundingRegion"]
        assert 32 < region <= 64
        trials.append((f"{mobility} ‰  ·  район {region}", region - 33, rows))
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1280" '
        'viewBox="0 0 1600 1280" role="img" aria-labelledby="title description">',
        '<title id="title">GENESIS · Судьба первой популяции</title>',
        '<desc id="description">Сравнение трёх индексов подвижности коры. '
        'При индексе 500 сохраняется вода в исходной области и к концу расчёта накапливается кислород.</desc>',
        '<rect width="1600" height="1280" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(62, 49, "AIVERSE    /    GENESIS", 19, COLORS[0], True),
        label(62, 110, "Судьба первой популяции", 45, bold=True),
        label(1530, 49, "Подвижность коры   ·   seed 42", 20, COLORS[0], True, "end"),
        '<path d="M62 141H1538" stroke="#a8bfbb"/>',
        label(62, 180, "Первые 80 шагов", 21, MUTED, True),
    ]
    wet = [(name, [r["regional"]["oceanLiquidPermille"][band] for r in rows[:81]])
           for name, band, rows in trials]
    early = [(name, [r["planet"]["population"] for r in rows[:81]]) for name, _, rows in trials]
    parts.extend(early_panel(211, "Вода в исходном районе", "Индекс, ‰", wet, 0, 80))
    parts.extend(early_panel(431, "Первая популяция", "Условные единицы", early, 0, 80))
    parts.extend(('<path d="M62 633H1538" stroke="#a8bfbb"/>',
                  label(62, 675, "Весь опыт   ·   шаг модели", 21, MUTED, True)))
    for tick in MARKS:
        parts.append(label(f"{position(tick):.2f}", 675, tick, 19, MUTED, align="middle"))
    biosphere = [(name, [r["planet"]["population"] for r in rows]) for name, _, rows in trials]
    oxygen = [(name, [r["oxygenPpm"] for r in rows]) for name, _, rows in trials]
    parts.extend(panel(705, "Численность групп", "Условные единицы", biosphere))
    parts.extend(panel(925, "Кислород атмосферы", "Доля, ppm", oxygen))
    parts.extend((
        '<path d="M62 1130H1538" stroke="#a8bfbb"/>',
        label(62, 1177, "Номер района относится к месту первого заселения. Для каждого опыта показан свой участок океана.", 20, MUTED),
        label(62, 1222, "Подвижность меняет сразу несколько условий. Различия между кривыми не дают оценки оптимума для Земли.", 20, MUTED),
        '</g>', '</svg>', '',
    ))
    return "\n".join(parts).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true", help="Обновить оба графика")
    args = parser.parse_args()
    settings, base = snapshot(args.bridge)
    disabled, control = snapshot(args.bridge, control=True)
    if {**settings, "copyingPermille": 0} != disabled:
        raise ValueError("Опыты различаются дополнительными настройками")
    for path, svg in ((DESTINATION, render(base, control)),
                      (DESTINATION.with_name("prebiotic-mobility.svg"), mobility_chart(args.bridge))):
        if args.write:
            path.write_bytes(svg)
            print("Обновлён", path.name)
        elif not path.is_file() or path.read_bytes() != svg:
            raise SystemExit(f"{path.name} отсутствует или отличается от расчёта GENESIS")
        else:
            print(path.name, "совпадает с расчётом GENESIS")


if __name__ == "__main__":
    main()
