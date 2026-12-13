#!/usr/bin/env python3
"""Сравнивает базовый расчёт GENESIS с опытом без фотосинтеза."""
import argparse
from itertools import accumulate
import json
from pathlib import Path
import subprocess

from carbon_chart import MARKS, panel, position
from complexity_chart import COLORS, MUTED, label


DESTINATION = Path(__file__).resolve().parents[1] / "docs" / "origins.svg"


def snapshot(bridge, no_photo=False):
    request = {"interval": 1}
    if no_photo:
        request["photoCapacity"] = 0
    data = json.loads(subprocess.check_output([bridge.resolve(), json.dumps(request), "--earth-origins"]))
    rows = data["history"]
    if (data["schema"], data["experiment"], len(rows)) != (18, "earthOrigins", 513):
        raise ValueError("Ожидалось 513 состояний earthOrigins версии 18")
    if not data["elementBalance"] or data["energyResidualJ"] or data["sinkResidualMilliJ"]:
        raise ValueError("Нарушен баланс вещества или энергии")
    if (data["settings"]["photoCapacity"] == 0) != no_photo:
        raise ValueError("Неожиданная настройка фотосинтеза")
    released = 0
    for tick, row in enumerate(rows):
        if row["tick"] != tick or (no_photo and row["fixedMmol"]):
            raise ValueError(f"Нарушен порядок шагов или контроль фотосинтеза на шаге {tick}")
        vent = row["hydrothermal"]
        released += vent["releasedMmol"]
        if (released != vent["releasedTotalMmol"] or released + vent["reserveMmol"] != vent["initialReserveMmol"]
                or not 0 <= vent["reserveMmol"] <= row["h2Mmol"]):
            raise ValueError(f"Нарушен баланс гидротермального водорода на шаге {tick}")
        if tick and rows[tick - 1]["h2Mmol"] - row["h2Mmol"] != 4 * row["reducedMmol"] + 2 * vent["fixedMmol"]:
            raise ValueError(f"Нарушен баланс расхода водорода на шаге {tick}")
        bio = row["biomass"]
        if (len(bio["livingMmol"]) != 6 or min(bio["livingMmol"]) < 0
                or sum(bio["livingMmol"]) + bio["detritusMmol"] != row["cMmol"]):
            raise ValueError(f"Нарушен баланс углерода на шаге {tick}")
        ocean = row["oceanOxygen"]
        if ocean["surfaceMmol"] + ocean["deepMmol"] != ocean["totalMmol"]:
            raise ValueError(f"Нарушен баланс кислорода океана на шаге {tick}")
        shares = row["membranes"]["sharesPpm"]
        if len(shares) != 3 or min(shares) < 0 or sum(shares) not in (0, 1000000):
            raise ValueError(f"Нарушена нормировка мембранных профилей на шаге {tick}")
    return rows


def render(base, control):
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1910" '
        'viewBox="0 0 1600 1910" role="img" aria-labelledby="title description">',
        '<title id="title">GENESIS · Химическая энергия и живой углерод</title>',
        '<desc id="description">Две верхние панели сравнивают накопленную темновую фиксацию '
        'углерода и запас живого углерода при включённом и выключенном фотосинтезе. '
        'Остальные пять панелей показывают только базовую историю.</desc>',
        '<rect width="1600" height="1910" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(62, 49, "AIVERSE    /    GENESIS", 19, COLORS[0], True),
        label(62, 110, "Химическая энергия и живой углерод", 45, bold=True),
        label(1530, 49, "Два опыта   ·   512 шагов", 20, COLORS[0], True, "end"),
        '<path d="M62 141H1538" stroke="#a8bfbb"/>',
    ]
    for y in (180, 1748):
        parts.append(label(62, y, "Шаг модели", 21, MUTED, True))
        for tick in MARKS:
            parts.append(label(f"{position(tick):.2f}", y, tick, 19, MUTED, align="middle"))

    trials = (("Базовый расчёт", base), ("Без фотосинтеза", control))
    fixation = [(name, list(accumulate(r["hydrothermal"]["fixedMmol"] for r in rows)))
                for name, rows in trials]
    living = [(name, [sum(r["biomass"]["livingMmol"]) for r in rows]) for name, rows in trials]
    parts.extend(panel(211, "Темновая фиксация C", "ммоль C с начала опыта", fixation))
    parts.extend(panel(431, "Живая биомасса", "Запас, ммоль C", living))
    parts.append(label(62, 632, "ДАЛЕЕ ТОЛЬКО БАЗОВЫЙ РАСЧЁТ", 16, COLORS[0], True))
    parts.append('<path d="M487 626H1520" stroke="#a8bfbb"/>')
    parts.extend(panel(651, "Водород", "Запас, ммоль H₂", [
        ("Доступный", [r["h2Mmol"] - r["hydrothermal"]["reserveMmol"] for r in base]),
        ("В резерве", [r["hydrothermal"]["reserveMmol"] for r in base])]))
    parts.extend(panel(871, "Кислород океана", "Запас, ммоль O₂", [
        ("У поверхности", [r["oceanOxygen"]["surfaceMmol"] for r in base]),
        ("На глубине", [r["oceanOxygen"]["deepMmol"] for r in base])]))
    profiles = [r["membranes"]["sharesPpm"] for r in base]
    shares = [(name, [p[i] if sum(p) else None for p in profiles])
              for i, name in enumerate(("Быстрый обмен", "Промежуточный", "Сильный барьер"))]
    parts.extend(panel(1091, "Профили мембран", "Доля, %", shares, percent=True))
    for top, name, key, symbol in ((1311, "Связанный азот", "nitrogen", "N"),
                                   (1531, "Связанная сера", "sulfur", "S")):
        values = [r["nutrients"][key]["boundMmol"] for r in base]
        parts.extend(panel(top, name, f"Запас, ммоль {symbol}", [("В живом веществе", values)]))
    parts.extend((
        '<path d="M62 1774H1538" stroke="#a8bfbb"/>',
        label(62, 1812, "В контроле отключён фотосинтез. Планета по-прежнему получает тепло звезды. Вертикальная шкала у каждой панели своя.", 19, MUTED),
        label(62, 1847, "Темновая фиксация учитывает весь углерод, полученный химическим путём. Биомасса показывает остаток живого C.", 19, MUTED),
        label(62, 1882, "Пробелы в долях мембран означают отсутствие профиля. Резервный водород входит в общий запас H₂.", 19, MUTED),
        '</g>', '</svg>', '',
    ))
    return "\n".join(parts).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true", help="Обновить docs/origins.svg")
    args = parser.parse_args()
    svg = render(snapshot(args.bridge), snapshot(args.bridge, no_photo=True))
    if args.write:
        DESTINATION.write_bytes(svg)
        print("Обновлён docs/origins.svg")
    elif not DESTINATION.is_file() or DESTINATION.read_bytes() != svg:
        raise SystemExit("docs/origins.svg отсутствует или отличается от расчёта GENESIS")
    else:
        print("docs/origins.svg совпадает с расчётом GENESIS")


if __name__ == "__main__":
    main()
