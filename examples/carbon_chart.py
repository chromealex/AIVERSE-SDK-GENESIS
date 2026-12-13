#!/usr/bin/env python3
"""Строит или проверяет график углерода, газов и дыхания для базового опыта GENESIS."""
import argparse
import json
from pathlib import Path
import subprocess

from complexity_chart import COLORS, DASHES, GRID, INK, MUTED, decimal, label, scale


DESTINATION = Path(__file__).resolve().parents[1] / "docs" / "carbon.svg"
LEFT, RIGHT, HEIGHT = 487, 1520, 174
MARKS = range(0, 513, 64)


def snapshot(bridge):
    data = json.loads(subprocess.check_output([bridge.resolve(), '{"interval":1}', "--earth-carbon"]))
    rows = data["history"]
    if (data["schema"], data["experiment"], len(rows)) != (17, "earthCarbon", 513):
        raise ValueError("Ожидалось 513 состояний earthCarbon версии 17")
    if not data["elementBalance"] or data["energyResidualJ"] or data["sinkResidualMilliJ"]:
        raise ValueError("Нарушен баланс вещества или энергии")
    gases = {"CO2": 0, "H2": 0}
    for tick, row in enumerate(rows):
        if row["tick"] != tick:
            raise ValueError("Нарушен порядок шагов")
        bio, flux = row["biomass"], row["volcanicFlux"]
        living = bio["livingMmol"]
        if (len(living) != 6 or min(living) < 0 or bio["detritusMmol"] < 0 or
                sum(living) + bio["detritusMmol"] != row["cMmol"]):
            raise ValueError(f"Нарушен баланс биомассы на шаге {tick}")
        buried = row["geology"]["buriedCMmol"]
        if buried < 0 or (tick and buried != rows[tick-1]["geology"]["buriedCMmol"]
                          + row["geology"]["burialFluxMmol"] - row["geology"]["returnedCMmol"]):
            raise ValueError(f"Нарушен баланс погребённого углерода на шаге {tick}")
        for gas in gases:
            amount = flux[gas.lower() + "Mmol"]
            gases[gas] += amount
            if (amount < 0 or gases[gas] != flux["total" + gas + "Mmol"] or
                    gases[gas] + flux["remaining" + gas + "Mmol"] != data["settings"]["volcanic" + gas + "Mmol"]):
                raise ValueError(f"Нарушен баланс газа {gas} на шаге {tick}")
        shares = row["respiration"]["sharesPpm"]
        active = sum(living) and any(line["count"] for line in row["lines"][:2])
        if len(shares) != 3 or min(shares) < 0 or sum(shares) != (1000000 if active else 0):
            raise ValueError(f"Нарушена нормировка фенотипов на шаге {tick}")
        if not 0 <= row["oxygenPpm"] <= 1000000:
            raise ValueError(f"Недопустимая доля O₂ на шаге {tick}")
    return rows


def position(tick):
    return LEFT + (RIGHT - LEFT) * tick / 512


def panel(top, title, unit, series, percent=False):
    yield label(62, top + 18, title, 23, INK, True)
    yield label(62, top + 46, unit, 17, MUTED)
    yield label(359, top + 46, "Шаг 512", 16, MUTED, True, "end")
    peak = max((v for _, values in series for v in values if v is not None), default=0)
    maximum = 1000000 if percent else scale(peak)
    for tick in MARKS:
        yield f'<path d="M{position(tick):.2f} {top}v{HEIGHT}" stroke="{GRID}"/>'
    for value in (0, maximum // 2, maximum):
        y = top + HEIGHT - HEIGHT * value / maximum
        yield f'<path d="M{LEFT} {y}H{RIGHT}" stroke="{GRID}"/>'
        text = decimal(value / 10000) if percent else str(value)
        yield label(LEFT - 15, y + 6, text, 17, MUTED, align="end")
    for i, (name, values) in enumerate(series):
        dash = f' stroke-dasharray="{DASHES[i]}"' if DASHES[i] else ""
        pen = f'stroke="{COLORS[i]}" stroke-width="2.8" stroke-linecap="round"{dash}'
        y = top + 76 + i * 30
        yield f'<path d="M62 {y - 6}h29" {pen}/>'
        yield label(103, y, name, 17, MUTED)
        value = values[-1]
        text = "—" if value is None else (f"{value/10000:.2f}".replace(".", ",") if percent else str(value))
        yield label(359, y, text, 17, COLORS[i], True, "end")
        path = []
        start = True
        for tick, value in enumerate(values):
            if value is None:
                start = True
                continue
            x, py = position(tick), top + HEIGHT - HEIGHT * value / maximum
            path.append(f'M{x:.2f} {py:.2f}l0 0' if start else f'L{x:.2f} {py:.2f}')
            start = False
        if path:
            yield f'<path d="{"".join(path)}" fill="none" stroke-linejoin="round" {pen}/>'
    if not peak:
        note = "Популяция отсутствовала" if percent else "На всех шагах значение равно нулю"
        yield label((LEFT + RIGHT) // 2, top + 83, note, 21, MUTED, align="middle")


def render(rows):
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1910" '
        'viewBox="0 0 1600 1910" role="img" aria-labelledby="title description">',
        '<title id="title">GENESIS · Углерод, вулканические газы и дыхание</title>',
        '<desc id="description">На шагах 0–512 показаны углерод шести живых групп, детрит, '
        'погребённый углерод, накопленные поступления двух газов, частоты трёх фенотипов '
        'дыхания и атмосферный кислород. Слева приведены значения на последнем шаге.</desc>',
        '<rect width="1600" height="1910" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(62, 49, "AIVERSE    /    GENESIS", 19, COLORS[0], True),
        label(62, 110, "Углерод, вулканические газы и дыхание", 45, bold=True),
        label(1530, 49, "Базовая модель   ·   512 шагов", 20, COLORS[0], True, "end"),
        '<path d="M62 141H1538" stroke="#a8bfbb"/>',
    ]
    for y in (180, 1747):
        parts.append(label(62, y, "Шаг модели", 21, MUTED, True))
        for tick in MARKS:
            parts.append(label(f"{position(tick):.2f}", y, tick, 19, MUTED, align="middle"))
    names = ("Фототрофы в воде", "Хемотрофы в воде", "Среда NH₃", "Среда CH₄",
             "Первичные", "Хищники")
    living = [(name, [r["biomass"]["livingMmol"][i] for r in rows]) for i, name in enumerate(names)]
    parts.extend(panel(211, "Базовые группы", "ммоль C в биомассе", living[:4]))
    parts.extend(panel(431, "Потребители", "ммоль C в биомассе", living[4:]))
    parts.extend(panel(651, "Детрит", "ммоль C", [
        ("Запас детрита", [r["biomass"]["detritusMmol"] for r in rows])]))
    parts.extend(panel(871, "Погребённый углерод", "ммоль C", [
        ("Текущий запас", [r["geology"]["buriedCMmol"] for r in rows])]))
    parts.extend(panel(1091, "Вулканические газы", "ммоль с начала опыта", [
        ("CO₂", [r["volcanicFlux"]["totalCO2Mmol"] for r in rows]),
        ("H₂", [r["volcanicFlux"]["totalH2Mmol"] for r in rows])]))
    profiles = [r["respiration"]["sharesPpm"] for r in rows]
    shares = [(name, [v[i] if sum(v) else None for v in profiles])
              for i, name in enumerate(("Анаэробный", "Факультативный", "Аэробный"))]
    parts.extend(panel(1311, "Фенотипы дыхания", "Доля, %", shares, percent=True))
    parts.extend(panel(1531, "Свободный кислород", "ppm", [("O₂", [r["oxygenPpm"] for r in rows])]))
    parts.extend((
        '<path d="M62 1774H1538" stroke="#a8bfbb"/>',
        label(62, 1812, "Углерод показан как запас в конце шага. У каждой панели своя вертикальная шкала.", 19, MUTED),
        label(62, 1847, "Для CO₂ и H₂ учтён только непрерывный вулканический источник. Фоновая дегазация и импульсы исключены.", 19, MUTED),
        label(62, 1882, "Пробелы в рядах фенотипов означают отсутствие живой биомассы или обеих базовых групп водной среды.", 19, MUTED),
        '</g>', '</svg>', '',
    ))
    return "\n".join(parts).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true", help="Обновить docs/carbon.svg")
    args = parser.parse_args()
    svg = render(snapshot(args.bridge))
    if args.write:
        DESTINATION.write_bytes(svg)
        print("Обновлён docs/carbon.svg")
    elif not DESTINATION.is_file() or DESTINATION.read_bytes() != svg:
        raise SystemExit("docs/carbon.svg отсутствует или отличается от расчёта GENESIS")
    else:
        print("docs/carbon.svg совпадает с расчётом GENESIS")


if __name__ == "__main__":
    main()
