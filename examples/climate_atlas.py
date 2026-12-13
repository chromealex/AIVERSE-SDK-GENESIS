#!/usr/bin/env python3
"""Создаёт или проверяет атлас климата из базового расчёта GENESIS."""
import argparse
import json
from pathlib import Path
import re
import subprocess
from xml.sax.saxutils import escape


DESTINATION = Path(__file__).resolve().parents[1] / "docs" / "climate-atlas.svg"
INK, MUTED, ACCENT = "#112f3c", "#405d69", "#006e64"
ICE, WATER, OTHER = "#dff4fa", "#2879a0", "#aa9484"
PALETTE = ("#314a95", "#62b5ce", "#f7eab7", "#eb985a", "#b44134")


def snapshots(bridge):
    request = json.dumps({"mapInterval": 256, "interval": 256})
    result = json.loads(subprocess.check_output([bridge.resolve(), request, "--earth-system"]))
    if result["schema"] != 13 or result["experiment"] != "earthSystem":
        raise ValueError("Ожидался отчёт earthSystem версии 13")
    frames = [row for row in result["history"] if "map" in row["continents"]]
    if [frame["tick"] for frame in frames] != [0, 256, 512]:
        raise ValueError("Ожидались три карты с интервалом 256 шагов")
    for frame in frames:
        rows = frame["continents"]["map"].split("\n")
        if len(rows) != 32 or any(not re.fullmatch(r"[.#]{64}", row) for row in rows):
            raise ValueError("Ожидалась равноплощадная карта 64 × 32")
        data = frame["regional"]
        for suffix, total in (("MilliK", "meanMilliK"), ("IcePermille", "icePermille"),
                              ("LiquidPermille", "liquidPermille")):
            land, ocean = data["land" + suffix], data["ocean" + suffix]
            if len(land) != 32 or len(ocean) != 32:
                raise ValueError("Для каждого типа поверхности нужны 32 широтные полосы")
            values = [land[i] if c == "#" else ocean[i] for i, row in enumerate(rows) for c in row]
            if sum(values) // len(values) != data[total]:
                raise ValueError(f"Среднее по карте расходится с {total}")
            if suffix == "MilliK" and (min(values), max(values)) != (data["minMilliK"], data["maxMilliK"]):
                raise ValueError("Диапазон температур расходится с картой")
    return frames


def label(x, y, value, size=19, color=INK, bold=False, align="start"):
    return (f'<text x="{x}" y="{y}" text-anchor="{align}" font-size="{size}" '
            f'font-weight="{700 if bold else 400}" fill="{color}">{escape(str(value))}</text>')


def decimal(tenths):
    return f"{tenths // 10},{tenths % 10}"


def kelvin(milli_k):
    return decimal((milli_k + 50) // 100)


def heat_color(temp, low, high):
    # All epochs share one scale. Interpolate RGB in integer arithmetic.
    width = max(1, high - low)
    index, part = divmod((temp - low) * (len(PALETTE) - 1), width)
    if index == len(PALETTE) - 1:
        return PALETTE[-1]
    a, b = (bytes.fromhex(color[1:]) for color in PALETTE[index:index + 2])
    return "#" + bytes((x * (width - part) + y * part + width // 2) // width
                       for x, y in zip(a, b)).hex()


def map_layer(frame, low, high, phase):
    data = frame["regional"]
    rows = frame["continents"]["map"].split("\n")
    fills = {}
    land, coast = [], []
    for i, row in enumerate(rows):
        for run in re.finditer(r"#+|\.+", row):
            surface = "land" if run[0][0] == "#" else "ocean"
            if phase:
                ice = data[surface + "IcePermille"][i]
                wet = data[surface + "LiquidPermille"][i]
                if ice and wet:
                    raise ValueError("Противоречивые фазы воды")
                color = ICE if ice else WATER if wet else OTHER
            else:
                color = heat_color(data[surface + "MilliK"][i], low, high)
            x, y = 7 * run.start(), 7 * i
            span = f"M{x} {y}h{7 * len(run[0])}v7H{x}Z"
            fills.setdefault(color, []).append(span)
            if surface == "land":
                land.append(span)
        for j, surface in enumerate(row):
            if surface != "#":
                continue
            x, y = 7 * j, 7 * i
            if row[j - 1] == ".":
                coast.append(f"M{x} {y}v7")
            if row[(j + 1) % 64] == ".":
                coast.append(f"M{x + 7} {y}v7")
            if i and rows[i - 1][j] == ".":
                coast.append(f"M{x} {y}h7")
            if i < 31 and rows[i + 1][j] == ".":
                coast.append(f"M{x} {y + 7}h7")
    for color, paths in fills.items():
        yield f'<path fill="{color}" shape-rendering="crispEdges" d="{"".join(paths)}"/>'
    yield f'<path fill="url(#land)" d="{"".join(land)}"/>'
    yield f'<path stroke="{INK}" stroke-width="1.5" fill="none" d="{"".join(coast)}"/>'
    yield '<path d="M0 112h448" stroke="#fff" stroke-dasharray="6 6" opacity=".66"/>'
    yield '<rect width="448" height="224" fill="none" stroke="#112f3c" stroke-opacity=".4"/>'


def column(frame, low, high):
    data = frame["regional"]
    age = frame["planet"]["ageMilliMa"]
    yield label(0, 274, f'Шаг {frame["tick"]}', 26, bold=True)
    yield label(448, 274, f'{age // 1000:,} млн лет'.replace(",", " "), 21, MUTED, align="end")
    for y, phase in ((294, False), (694, True)):
        yield f'<g transform="translate(0 {y})">'
        yield from map_layer(frame, low, high, phase)
        yield '</g>'
    for x, name, key in ((0, "Минимум", "minMilliK"), (168, "Средняя", "meanMilliK"),
                         (322, "Максимум", "maxMilliK")):
        yield label(x, 548, name, 18, MUTED)
        yield label(x, 581, kelvin(data[key]) + " K", 25, bold=True)
    yield label(0, 959, "Лёд  " + decimal(data["icePermille"]) + " %", 22, bold=True)
    yield label(448, 959, "Жидкая вода  " + decimal(data["liquidPermille"]) + " %", 22, INK, True, "end")


def render(frames):
    low = min(row["regional"]["minMilliK"] for row in frames)
    high = max(row["regional"]["maxMilliK"] for row in frames)
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1080" '
        'viewBox="0 0 1600 1080" role="img" aria-labelledby="title description">',
        '<title id="title">GENESIS · Климат по широтам</title>',
        '<desc id="description">В каждом столбце одна эпоха. Верхняя карта показывает '
        'температуру, нижняя показывает фазы воды. Суша обозначена точками.</desc>',
        '<defs>',
        '<pattern id="land" width="7" height="7" patternUnits="userSpaceOnUse">'
        '<circle cx="3.5" cy="3.5" r="1.25" fill="#112f3c" stroke="#fff" stroke-width=".5"/></pattern>',
        '<linearGradient id="heat">',
    ]
    for i, color in enumerate(PALETTE):
        parts.append(f'<stop offset="{i * 25}%" stop-color="{color}"/>')
    parts.extend((
        '</linearGradient></defs>',
        '<rect width="1600" height="1080" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(76, 46, "AIVERSE    /    GENESIS", 19, ACCENT, True),
        label(76, 104, "Климат по широтам", 48, bold=True),
        label(76, 144, "Три эпохи базового расчёта. Север вверху, экватор отмечен пунктиром.", 21, MUTED),
        f'<rect x="1140" y="81" width="42" height="28" fill="{ICE}" stroke="{INK}"/>',
        '<rect x="1140" y="81" width="42" height="28" fill="url(#land)"/>',
        label(1195, 103, "Суша", 21),
        f'<rect x="1332" y="81" width="42" height="28" fill="{ICE}" stroke="{INK}"/>',
        label(1387, 103, "Океан", 21),
        '<path d="M76 171h1448M76 609h1448M76 988h1448" stroke="#bccbc9" fill="none"/>',
        label(76, 218, "Температура поверхности", 29, bold=True),
        label(700, 215, kelvin(low) + " K", 20, MUTED, align="end"),
        '<rect x="720" y="197" width="670" height="20" fill="url(#heat)"/>',
        label(1410, 215, kelvin(high) + " K", 20, MUTED),
        label(76, 661, "Фазы воды", 29, bold=True),
    ))
    for x, name, color in ((628, "Лёд", ICE), (813, "Жидкая вода", WATER),
                           (1091, "Без льда и жидкой воды", OTHER)):
        parts.append(f'<rect x="{x}" y="641" width="34" height="21" fill="{color}" stroke="#60808c"/>')
        parts.append(label(x + 46, 659, name, 20))
    for index, frame in enumerate(frames):
        parts.append(f'<g transform="translate({76 + index * 500} 0)">')
        parts.extend(column(frame, low, high))
        parts.append('</g>')
    parts.extend((
        label(76, 1024, "Проценты показывают средние по площади индексы льда и жидкой воды до учёта химической активности.", 20),
        label(76, 1056, "Суша и океан в каждой широтной полосе прогреваются по-разному. География условна и не воспроизводит прошлое Земли.", 19, MUTED),
        '</g>', '</svg>', '',
    ))
    return "\n".join(parts).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path, help="Исполняемый файл specimens0")
    parser.add_argument("--write", action="store_true", help="Обновить docs/climate-atlas.svg")
    args = parser.parse_args()
    svg = render(snapshots(args.bridge))
    if args.write:
        DESTINATION.write_bytes(svg)
        print("Обновлён docs/climate-atlas.svg")
    elif not DESTINATION.is_file() or DESTINATION.read_bytes() != svg:
        raise SystemExit("docs/climate-atlas.svg отсутствует или отличается от расчёта GENESIS")
    else:
        print("docs/climate-atlas.svg совпадает с расчётом GENESIS")


if __name__ == "__main__":
    main()
