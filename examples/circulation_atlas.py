#!/usr/bin/env python3
"""Строит или проверяет атлас финального шага GENESIS с атмосферой, океаном и популяциями."""
import argparse
import json
from pathlib import Path
import re
import subprocess
from xml.sax.saxutils import escape


DESTINATION = Path(__file__).resolve().parents[1] / "docs" / "circulation-atlas.svg"
INK, MUTED, ACCENT = "#112f3c", "#405d69", "#006e64"
SEA, COAST, NORTH, SOUTH = "#163850", "#ebd6ae", "#7ee4e9", "#ffae6a"
GROUPS = (("photo", "Вода и свет"), ("chemical", "Химическая энергия"),
          ("ammonia", "Аммиак"), ("methane", "Метан"))
RAIN = ("#f4e8c9", "#b8ddcf", "#4dabb8", "#367ba5")
LIFE = ("#e4e9e9", "#94dfbc", "#26a788", "#075951")


def snapshot(bridge):
    request = json.dumps({"mapInterval": 256, "interval": 256})
    result = json.loads(subprocess.check_output([bridge.resolve(), request, "--earth-circulation"]))
    frame = result["history"][-1]
    if (result["schema"], result["experiment"], frame["tick"]) != (14, "earthCirculation", 512):
        raise ValueError("Ожидался итоговый шаг earthCirculation версии 14")
    rows = frame["continents"]["map"].split("\n")
    if len(rows) != 32 or any(not re.fullmatch(r"[.#]{64}", row) for row in rows):
        raise ValueError("Ожидалась равноплощадная карта 64 × 32")
    air, ocean, life = frame["air"], frame["ocean"], frame["ecosystems"]
    if (any(len(air[key]) != 32 for key in ("windPermille", "precipitationPermille"))
            or sum(air["precipitationPermille"]) != air["precipitationTotal"]
            or air["precipitationTotal"] + air["vapourTotal"] != air["evaporationTotal"]):
        raise ValueError("Ошибка в балансе атмосферной влаги")
    passages = [sum(a == b == "." for a, b in zip(north, south))
                for north, south in zip(rows, rows[1:])]
    if (passages != ocean["passages"] or len(ocean["heatFlux"]) != 31
            or sum(map(abs, ocean["heatFlux"])) != ocean["heatMoved"]
            or any(flux and not count for flux, count in zip(ocean["heatFlux"], passages))):
        raise ValueError("Обмен теплом расходится с морскими проходами или суммой потоков")
    if (any(len(life[key]) != 64 or min(life[key]) < 0 for key, _ in GROUPS)
            or sum(any(life[key][k] for key, _ in GROUPS) for k in range(64)) != life["occupied"]):
        raise ValueError("Региональные численности расходятся с числом занятых регионов")
    return frame, rows


def label(x, y, value, size=19, color=INK, bold=False, align="start"):
    return (f'<text x="{x}" y="{y}" text-anchor="{align}" font-size="{size}" '
            f'font-weight="{700 if bold else 400}" fill="{color}">{escape(str(value))}</text>')


def shade(colors, value, maximum):
    width = max(maximum, 1)
    index, part = divmod(value * (len(colors) - 1), width)
    if index == len(colors) - 1:
        return colors[-1]
    a, b = (bytes.fromhex(color[1:]) for color in colors[index:index + 2])
    return "#" + bytes((lo * (width - part) + hi * part + width // 2) // width
                       for lo, hi in zip(a, b)).hex()


def surface(rows, unit, color, stipple=True):
    # One value per habitat. A run repeats its region's colour, never its count.
    fills = {}
    land = []
    for i, row in enumerate(rows):
        for run in re.finditer(r"#+|\.+", row):
            x = unit * run.start()
            span = f"M{x} {unit * i}h{unit * len(run[0])}v{unit}H{x}Z"
            dry = run[0][0] == "#"
            if dry:
                land.append(span)
            fills.setdefault(color(i, dry), []).append(span)
    for fill, spans in fills.items():
        yield f'<path shape-rendering="crispEdges" fill="{fill}" d="{"".join(spans)}"/>'
    if stipple:
        yield f'<path fill="url(#land)" d="{"".join(land)}"/>'
    yield f'<rect width="{64 * unit}" height="{32 * unit}" fill="none" stroke="#69808a"/>'


def air_map(rows, air):
    rain = air["precipitationPermille"]
    peak = max(rain)
    yield from surface(rows, 11, lambda i, dry: shade(RAIN, rain[i], peak))
    for i, wind in enumerate(air["windPermille"]):
        if not wind:
            continue
        length = max(6, abs(wind) * 90 // 1000)
        for x in range(88, 704, 176):
            angle = 0 if wind > 0 else 180
            yield (f'<g transform="translate({x} {11 * i + 5}) rotate({angle})">'
                   f'<path d="M{-length // 2} 0h{length}m-5 -3l5 3l-5 3" fill="none" '
                   f'stroke="{INK}" stroke-width="1.8" stroke-linecap="round"/></g>')


def ocean_map(rows, ocean):
    yield from surface(rows, 11, lambda i, dry: COAST if dry else SEA, False)
    peak = max(map(abs, ocean["heatFlux"]))
    for i, flux in enumerate(ocean["heatFlux"]):
        if not flux:
            continue
        # Mark each connected run of open interfaces. Flux is known only
        # for the entire boundary, not for individual longitudes.
        water = "".join("." if a == b == "." else "#" for a, b in zip(rows[i], rows[i + 1]))
        direction, color = (1, SOUTH) if flux > 0 else (-1, NORTH)
        width = 15 + 18 * abs(flux) // peak
        arrows = []
        for run in re.finditer(r"\.+", water):
            count = 1 + (len(run[0]) - 1) // 5
            for j in range(count):
                x = 11 * run.start() + 11 * len(run[0]) * (2 * j + 1) // (2 * count)
                y = 11 * (i + 1)
                arrows.append(f"M{x} {y - 4 * direction}v{8 * direction}m-3 {-3 * direction}l3 {3 * direction}l3 {-3 * direction}")
        yield (f'<path fill="none" stroke="{color}" stroke-width="{width // 10}.{width % 10}" '
               f'stroke-linejoin="round" d="{"".join(arrows)}"/>')


def render(frame, rows):
    air, ocean, life = frame["air"], frame["ocean"], frame["ecosystems"]
    peak = max(max(life[key]) for key, _ in GROUPS)
    rain = max(air["precipitationPermille"])
    flux = ocean["heatFlux"]
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1170" '
        'viewBox="0 0 1600 1170" role="img" aria-labelledby="title description">',
        '<title id="title">GENESIS · Циркуляция и расселение</title>',
        '<desc id="description">Две карты показывают осадки, ветер и направление '
        'морского теплообмена. Четыре нижние карты показывают численность групп '
        'на общей шкале. Север сверху.</desc>',
        '<defs><pattern id="land" width="6" height="6" patternUnits="userSpaceOnUse">'
        '<circle cx="3" cy="3" r="1" fill="#112f3c" stroke="#fff" stroke-width=".4"/></pattern>',
    ]
    for name, colors in (("rain", RAIN if rain else RAIN[:1]), ("life", LIFE if peak else LIFE[:1])):
        parts.append(f'<linearGradient id="{name}">')
        for index, color in enumerate(colors):
            parts.append(f'<stop offset="{index * 100 // 3}%" stop-color="{color}"/>')
        parts.append('</linearGradient>')
    parts.extend((
        '</defs><rect width="1600" height="1170" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(64, 46, "AIVERSE    /    GENESIS", 19, ACCENT, True),
        label(64, 107, "Циркуляция и расселение", 48, bold=True),
        label(1536, 51, f'Шаг {frame["tick"]}   ·   Базовый расчёт', 21, ACCENT, True, "end"),
        label(1536, 102, "Север вверху. Суша отмечена точками или цветом песка.", 19, MUTED, align="end"),
        '<path d="M64 139h1472M64 668h1472M64 1012h1472" stroke="#bccbc9"/>',
        label(64, 187, "Ветер и осадки", 28, bold=True),
        label(405, 184, "0", 18, MUTED, align="end"),
        '<rect x="417" y="168" width="264" height="18" fill="url(#rain)"/>',
        label(694, 184, f"{rain}‰", 18, MUTED),
        label(832, 187, "Перенос тепла океаном", 28, bold=True),
        f'<rect x="1244" y="161" width="292" height="36" rx="5" fill="{SEA}"/>',
        label(1258, 186, "↑ На север", 19, NORTH, True),
        label(1413, 186, "↓ На юг", 19, SOUTH, True),
        '<g transform="translate(64 210)">',
    ))
    parts.extend(air_map(rows, air))
    parts.extend(('</g>', '<g transform="translate(832 210)">'))
    parts.extend(ocean_map(rows, ocean))
    parts.extend((
        '</g>',
        label(64, 600, "Цвет показывает индекс осадков по широтным полосам.", 20),
        label(64, 634, "Стрелки длиннее там, где сильнее ветер.", 19, MUTED),
        label(832, 600, f"Границ с потоком на север — {sum(x < 0 for x in flux)}, на юг — {sum(x > 0 for x in flux)}.", 20),
        label(832, 634, "Толщина стрелки отражает силу обмена по всей границе.", 19, MUTED),
        label(64, 720, "Численность по регионам", 31, bold=True),
        label(655, 717, f'Занято регионов  {life["occupied"]} / 64', 21, ACCENT, True),
        label(1125, 716, "0", 19, MUTED, align="end"),
        '<rect x="1138" y="700" width="300" height="18" fill="url(#life)"/>',
        label(1453, 716, peak, 19, MUTED),
    ))
    for index, (key, name) in enumerate(GROUPS):
        counts = life[key]
        parts.append(f'<g transform="translate({64 + index * 384} 0)">')
        parts.append(label(0, 773, name, 23, bold=True))
        parts.append('<g transform="translate(0 792)">')
        parts.extend(surface(rows, 5, lambda i, dry: shade(LIFE, counts[i if dry else i + 32], peak)))
        parts.extend(('</g>', label(0, 986, f'Всего   {sum(counts)}', 21, ACCENT, True), '</g>'))
    parts.extend((
        label(64, 1052, "Для всех групп одна линейная шкала от нуля до наибольшей численности одной группы в одном регионе.", 20),
        label(64, 1090, "В каждой полосе суша и океан считаются отдельно. Цвет повторяет число для региона во всех его клетках.", 20),
        label(64, 1131, "Численность дана в условных единицах модели. Стрелки показывают направление переноса без привязки к скорости в м/с.", 19, MUTED),
        '</g>', '</svg>', '',
    ))
    return "\n".join(parts).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path, help="Исполняемый файл specimens0")
    parser.add_argument("--write", action="store_true", help="Обновить docs/circulation-atlas.svg")
    args = parser.parse_args()
    svg = render(*snapshot(args.bridge))
    if args.write:
        DESTINATION.write_bytes(svg)
        print("Обновлён docs/circulation-atlas.svg")
    elif not DESTINATION.is_file() or DESTINATION.read_bytes() != svg:
        raise SystemExit("docs/circulation-atlas.svg отсутствует или отличается от расчёта GENESIS")
    else:
        print("docs/circulation-atlas.svg совпадает с расчётом GENESIS")


if __name__ == "__main__":
    main()
