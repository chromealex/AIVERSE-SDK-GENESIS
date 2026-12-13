#!/usr/bin/env python3
"""Собирает атлас условных материков из пяти снимков GENESIS или проверяет его побайтово."""
import argparse
import json
from pathlib import Path
import re
import subprocess
from xml.sax.saxutils import escape


DESTINATION = Path(__file__).resolve().parents[1] / "docs" / "continent-atlas.svg"
STEPS = (0, 128, 256, 384, 512)
INK, MUTED, ACCENT = "#112f3c", "#405d69", "#006e64"
OCEAN, LAND, TROPICS = "#163d55", "#f7deaa", "#55dcc4"


def snapshots(bridge):
    request = json.dumps({"mapInterval": 128, "interval": 128})
    reply = json.loads(subprocess.check_output([bridge.resolve(), request, "--earth-history"]))
    frames = [row for row in reply["history"] if "map" in row["continents"]]
    if tuple(frame["tick"] for frame in frames) != STEPS:
        raise ValueError("Ожидались пять карт с интервалом 128 шагов")
    for frame in frames:
        data = frame["continents"]
        rows = data["map"].split("\n")
        if len(rows) != 32 or any(not re.fullmatch(r"[.#]{64}", row) for row in rows):
            raise ValueError("Ожидалась равноплощадная карта 64 × 32")
        land = data["map"].count("#")
        tropical = sum(row.count("#") for row in rows[10:22])
        if (not land or (1000 * land + 1024) // 2048 != data["landPermille"]
                or (1000 * tropical + land // 2) // land != data["tropicalLandPermille"]):
            raise ValueError("Доли суши расходятся с картой")
    return frames


def label(x, y, value, size=18, color=INK, bold=False, align="start"):
    return (f'<text x="{x}" y="{y}" text-anchor="{align}" font-size="{size}" '
            f'font-weight="{700 if bold else 400}" fill="{color}">{escape(str(value))}</text>')


def percent(value):
    return f"{value // 10},{value % 10} %"


def factor(value):
    return f"×{value // 1000},{value % 1000:03d}"


def panel(frame):
    data = frame["continents"]
    age = frame["planet"]["ageMilliMa"]
    yield label(0, 26, f'Шаг {frame["tick"]}', 28, bold=True)
    yield label(448, 25, f'{age // 1000:,} млн лет'.replace(",", " "), 20, MUTED, align="end")
    # Keep each run of ASCII land cells exact, including the edges of the map.
    spans = "".join(f"M{7 * run.start()} {7 * y}h{7 * len(run[0])}v7H{7 * run.start()}Z"
                    for y, row in enumerate(data["map"].split("\n"))
                    for run in re.finditer(r"#+", row))
    yield '<g transform="translate(0 46)">'
    yield f'<rect width="448" height="224" fill="{OCEAN}"/>'
    yield f'<path fill="{LAND}" d="{spans}"/>'
    yield f'<rect y="70" width="448" height="84" fill="{TROPICS}" opacity=".21"/>'
    yield ('<path d="M112 0v224M224 0v224M336 0v224M0 112h448" '
           'stroke="#fff" stroke-opacity=".33" stroke-width="1" fill="none"/>')
    yield (f'<path d="M0 70h448M0 154h448" stroke="{TROPICS}" stroke-width="2" '
           'stroke-dasharray="8 5" fill="none"/>')
    yield '</g>'
    for x, name, value, color in (
            (0, "Суша", percent(data["landPermille"]), INK),
            (126, "В тропиках", percent(data["tropicalLandPermille"]), INK),
            (290, "Выветривание", factor(data["weatheringFactorPermille"]), ACCENT)):
        yield label(x, 300, name, 18, MUTED)
        yield label(x, 335, value, 28, color, True)


def comparison(frames):
    yield label(0, 26, "Влияние на выветривание", 26, bold=True)
    yield label(0, 66, "Поправка к базовой скорости", 19, MUTED)
    values = [frame["continents"]["weatheringFactorPermille"] - 1000 for frame in frames]
    extent = max(100, *(abs(value) for value in values))
    yield f'<path d="M232 91v212" stroke="{MUTED}" stroke-width="1.5"/>'
    for i, (step, value) in enumerate(zip(STEPS, values)):
        y = 116 + 41 * i
        width = (abs(value) * 114 + extent // 2) // extent
        x = 232 if value >= 0 else 232 - width
        color = ACCENT if value >= 0 else "#91472d"
        yield label(0, y + 6, f"Шаг {step}", 18, MUTED)
        yield f'<rect x="{x}" y="{y - 9}" width="{width}" height="18" fill="{color}"/>'
        sign = "+" if value > 0 else "−" if value < 0 else ""
        yield label(448, y + 7, sign + percent(abs(value)), 21, color, True, "end")
    yield label(232, 331, "×1,000", 18, MUTED, align="middle")


def render(frames):
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1060" '
        'viewBox="0 0 1600 1060" role="img" aria-labelledby="title description">',
        '<title id="title">GENESIS · Дрейф условных материков</title>',
        '<desc id="description">Пять равноплощадных карт от шага 0 до шага 512. '
        'Рядом с долями суши показана поправка к скорости выветривания.</desc>',
        '<rect width="1600" height="1060" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(76, 48, "AIVERSE    /    GENESIS", 19, ACCENT, True),
        label(76, 109, "Дрейф условных материков", 48, bold=True),
        label(76, 149, "Пять снимков модели за 4,54 млрд лет. Север вверху, экватор в центре.", 21, MUTED),
        f'<rect x="1015" y="81" width="26" height="22" fill="{OCEAN}"/>',
        label(1052, 100, "Океан", 20),
        f'<rect x="1151" y="81" width="26" height="22" fill="{LAND}" stroke="#c7ac7d"/>',
        label(1188, 100, "Суша", 20),
        f'<rect x="1278" y="81" width="36" height="22" fill="{OCEAN}"/>',
        f'<path d="M1278 84h36M1278 100h36" stroke="{TROPICS}" stroke-width="2" stroke-dasharray="8 5"/>',
        label(1325, 100, "Тропический пояс", 20),
        '<path d="M76 177h1448M76 562h1448M76 947h1448" stroke="#bccbc9" fill="none"/>',
    ]
    for i in range(6):
        parts.append(f'<g transform="translate({76 + i % 3 * 500} {199 + i // 3 * 385})">')
        parts.extend(panel(frames[i]) if i < 5 else comparison(frames))
        parts.append('</g>')
    parts.extend((
        label(76, 988, "Суша показана в процентах от площади планеты. Для тропиков указана доля всей суши, попавшая в этот пояс.", 20),
        label(76, 1024, "Множитель ×1,000 сохраняет базовую скорость выветривания. Коэффициенты условны. Карты не воспроизводят историю Земли.", 19, MUTED),
        '</g>', '</svg>', '',
    ))
    return "\n".join(parts).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path, help="Исполняемый файл specimens0")
    parser.add_argument("--write", action="store_true", help="Обновить docs/continent-atlas.svg")
    args = parser.parse_args()
    svg = render(snapshots(args.bridge))
    if args.write:
        DESTINATION.write_bytes(svg)
        print("Обновлён docs/continent-atlas.svg")
    elif not DESTINATION.is_file() or DESTINATION.read_bytes() != svg:
        raise SystemExit("docs/continent-atlas.svg отсутствует или отличается от расчёта GENESIS")
    else:
        print("docs/continent-atlas.svg совпадает с расчётом GENESIS")


if __name__ == "__main__":
    main()
