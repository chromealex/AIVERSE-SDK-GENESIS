#!/usr/bin/env python3
"""Строит или проверяет пять временных рядов базового опыта GENESIS."""
import argparse
import json
from pathlib import Path
import subprocess
from xml.sax.saxutils import escape


DESTINATION = Path(__file__).resolve().parents[1] / "docs" / "complexity.svg"
INK, MUTED, GRID = "#112f3c", "#405d69", "#cedbd8"
COLORS = ("#00766a", "#1a5d93", "#77458b", "#af5423", "#aa3056")
DASHES = ("", "10 5", "3 5", "15 5 3 5", "7 4")
LEFT, RIGHT, HEIGHT = 447, 1520, 174
MARKS = (0, 1000000, 2000000, 3000000, 4000000, 4540000)


def snapshot(bridge):
    request = json.dumps({"interval": 1})
    data = json.loads(subprocess.check_output([bridge.resolve(), request, "--earth-complexity"]))
    rows = data["history"]
    if (data["schema"], data["experiment"], len(rows)) != (16, "earthComplexity", 513):
        raise ValueError("Ожидалось 513 состояний earthComplexity версии 16")
    for tick, row in enumerate(rows):
        if row["tick"] != tick or row["planet"]["ageMilliMa"] != (4540000 * tick + 256) // 512:
            raise ValueError("Нарушена временная шкала")
        traits = row["inheritance"]
        dev = row["development"]
        for values, length in ((traits["sharesPpm"], 8), (dev["rolesPpm"], 5)):
            if len(values) != length or min(values) < 0 or sum(values) not in (0, 1000000):
                raise ValueError("Нарушен баланс долей")
        for bit, field in enumerate(("cooperationPermille", "specializationPermille", "defensePermille")):
            total = sum(v for i, v in enumerate(traits["sharesPpm"]) if i & (1 << bit))
            if total // 1000 != traits[field]:
                raise ValueError("Частота признака расходится с долями профилей")
        if not 0 <= dev["spentPermille"] <= dev["budgetPermille"] <= 1000:
            raise ValueError("Нарушен бюджет организации")
        if len(dev["tissuesPermille"]) != 3 or len(dev["organsPermille"]) != 2:
            raise ValueError("Ожидались три тканевые функции и две системы органов")
        web = row["foodWeb"]
        if row["planet"]["population"] < web["herbivores"] + web["predators"]:
            raise ValueError("Численность потребителей больше общей численности")
    return rows


def label(x, y, value, size=19, color=INK, bold=False, align="start"):
    return (f'<text x="{x}" y="{y}" text-anchor="{align}" font-size="{size}" '
            f'font-weight="{700 if bold else 400}" fill="{color}">{escape(str(value))}</text>')


def decimal(value):
    return f"{value:.4f}".rstrip("0").rstrip(".").replace(".", ",")


def position(age):
    return LEFT + (RIGHT - LEFT) * age / 4540000


def scale(peak):
    unit = 10 ** max(0, len(str(peak)) - 2)
    return max(2 * unit, ((peak + 2 * unit - 1) // (2 * unit)) * 2 * unit)


def panel(x, top, title, series, divisor=1):
    yield label(62, top + 20, title, 23, bold=True)
    peak = max((v for _, values in series for v in values if v is not None), default=0)
    maximum = scale(peak)
    for age in MARKS:
        yield f'<path d="M{position(age):.2f} {top}v{HEIGHT}" stroke="{GRID}"/>'
    for value in (0, maximum // 2, maximum):
        y = top + HEIGHT - HEIGHT * value / maximum
        yield f'<path d="M{LEFT} {y}H{RIGHT}" stroke="{GRID}"/>'
        yield label(LEFT - 16, y + 6, decimal(value / divisor), 17, MUTED, align="end")
    for i, (name, values) in enumerate(series):
        color = COLORS[i]
        dash = f' stroke-dasharray="{DASHES[i]}"' if DASHES[i] else ""
        pen = f'stroke="{color}" stroke-width="2.8" stroke-linecap="round"{dash}'
        y = top + 55 + i * 29
        yield f'<path d="M62 {y - 6}h32" {pen}/>'
        if not any(values):
            name += "  ·  0" if 0 in values else "  ·  нет данных"
        yield label(105, y, name, 18, MUTED)
        path = []
        start = True
        for px, value in zip(x, values):
            if value is None:
                start = True
                continue
            py = top + HEIGHT - HEIGHT * value / maximum
            path.append(f'M{px:.2f} {py:.2f}l0 0' if start else f'L{px:.2f} {py:.2f}')
            start = False
        if path:
            yield f'<path d="{"".join(path)}" fill="none" stroke-linejoin="round" {pen}/>'
    if not peak:
        note = "Значения не поднимались выше нуля" if any(0 in v for _, v in series) else "Нет наблюдений"
        yield label((LEFT + RIGHT) // 2, top + 70, note, 21, MUTED, align="middle")


def render(rows):
    x = [position(r["planet"]["ageMilliMa"]) for r in rows]
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1460" '
        'viewBox="0 0 1600 1460" role="img" aria-labelledby="title description">',
        '<title id="title">GENESIS · От наследуемых признаков к пищевой сети</title>',
        '<desc id="description">На общей шкале возраста показаны частоты признаков, '
        'клеточные роли, совместные функции, численность групп и свободный кислород.</desc>',
        '<rect width="1600" height="1460" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(62, 49, "AIVERSE    /    GENESIS", 19, COLORS[0], True),
        label(62, 110, "От наследуемых признаков к пищевой сети", 45, bold=True),
        label(1530, 49, "Базовая модель   ·   512 шагов", 20, COLORS[0], True, "end"),
        '<path d="M62 141H1538" stroke="#a8bfbb"/>',
    ]
    for y in (180, 1307):
        parts.append(label(62, y, "Возраст, млрд лет", 21, MUTED, True))
        for age in MARKS:
            parts.append(label(f"{position(age):.2f}", y, decimal(age / 1000000), 19, MUTED, align="middle"))

    traits = [r["inheritance"] for r in rows]
    systems = [r["development"] for r in rows]
    web = [r["foodWeb"] for r in rows]
    inherited = [(name, [v[key] if sum(v["sharesPpm"]) else None for v in traits])
                 for name, key in (("Кооперация", "cooperationPermille"),
                                   ("Специализация", "specializationPermille"),
                                   ("Защита", "defensePermille"))]
    parts.extend(panel(x, 211, "Частота признаков, %", inherited, 10))
    roles = [(name, [v["rolesPpm"][i] if sum(v["rolesPpm"]) else None for v in systems])
             for i, name in enumerate(("Поглощение", "Перенос", "Сокращение", "Сигнал"), 1)]
    parts.extend(panel(x, 431, "Клеточные роли, %", roles, 10000))
    functions = [(name, [v["tissuesPermille"][i] for v in systems])
                 for i, name in enumerate(("Обмен веществами", "Проведение сигнала", "Сокращение ткани"))]
    functions.extend((name, [v["organsPermille"][i] for v in systems])
                     for i, name in enumerate(("Система питания", "Система движения")))
    parts.extend(panel(x, 651, "Совместные функции, ‰", functions))
    basal = [r["planet"]["population"] - w["herbivores"] - w["predators"] for r, w in zip(rows, web)]
    parts.extend(panel(x, 871, "Численность, усл. ед.", [
        ("Базовые группы", basal), ("Первичные потребители", [w["herbivores"] for w in web]),
        ("Хищники", [w["predators"] for w in web])]))
    parts.extend(panel(x, 1091, "Свободный O₂, ppm", [("Доля в модели", [r["oxygenPpm"] for r in rows])]))
    parts.extend((
        '<path d="M62 1334H1538" stroke="#a8bfbb"/>',
        label(62, 1376, "Признаки могут сочетаться. Доли четырёх ролей даны от всей группы, оставшаяся часть приходится на универсалов.", 19, MUTED),
        label(62, 1418, "Пробелы в рядах долей означают отсутствие популяции. Ткани и системы органов представлены индексами совместной работы.", 19, MUTED),
        '</g>', '</svg>', '',
    ))
    return "\n".join(parts).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path, help="Исполняемый файл specimens0")
    parser.add_argument("--write", action="store_true", help="Обновить docs/complexity.svg")
    args = parser.parse_args()
    svg = render(snapshot(args.bridge))
    if args.write:
        DESTINATION.write_bytes(svg)
        print("Обновлён docs/complexity.svg")
    elif not DESTINATION.is_file() or DESTINATION.read_bytes() != svg:
        raise SystemExit("docs/complexity.svg отсутствует или отличается от расчёта GENESIS")
    else:
        print("docs/complexity.svg совпадает с расчётом GENESIS")


if __name__ == "__main__":
    main()
