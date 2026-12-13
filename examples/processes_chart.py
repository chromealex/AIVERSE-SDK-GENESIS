#!/usr/bin/env python3
"""Сравнивает доступность углерода и работы в трёх опытах GENESIS."""
import argparse
import json
from pathlib import Path
import subprocess

from carbon_chart import MARKS, panel, position
from complexity_chart import COLORS, MUTED, label
from prebiotic_chart import early_panel


DESTINATION = Path(__file__).resolve().parents[1] / "docs" / "processes.svg"
SCENARIOS = (
    ("Базовый расчёт", {}),
    ("Без предела работы", {"workLimitEnabled": 0}),
    ("Щёлочность 3500", {"alkalinityMicroEqL": 3500}),
)


def snapshot(bridge, changes):
    request = {"interval": 1, "mapInterval": 0, **changes}
    result = subprocess.run([bridge.resolve(), json.dumps(request), "--earth-processes"],
                            capture_output=True)
    if result.returncode:
        raise SystemExit(f"Ошибка расчёта GENESIS, код {result.returncode}")
    data = json.loads(result.stdout)
    rows = data["history"]
    if (data["schema"], data["experiment"], len(rows)) != (20, "earthProcesses", 513):
        raise ValueError("Ожидалось 513 состояний earthProcesses версии 20")
    if not data["elementBalance"] or data["energyResidualJ"] or data["sinkResidualMilliJ"]:
        raise ValueError("Нарушен баланс вещества или энергии")
    bound = 0
    for tick, row in enumerate(rows):
        p, b = row["processes"], row["prebiotic"]
        if row["tick"] != tick or p["tick"] != tick or "openingC" in p:
            raise ValueError(f"Неверный шаг или формат отчёта на шаге {tick}")
        bound += b["inputMmol"] - b["releasedMmol"] - b["transferredMmol"]
        if bound != b["boundMmol"] or bound != sum(b["counts"]) or bound < 0:
            raise ValueError(f"Нарушен баланс углерода структур на шаге {tick}")
        if not 0 <= b["workSpentJ"] <= p["sourceWorkJ"] <= p["usableJ"]:
            raise ValueError(f"Превышен бюджет работы на шаге {tick}")
    return data["settings"], rows


def render(trials, alkalinity):
    active = [r["tick"] for _, rows in trials for r in rows
              if r["prebiotic"]["boundMmol"] or r["planet"]["population"] or r["prebiotic"]["assembled"]]
    first = max(0, min(492, min(active, default=0) - 5))
    last = min(512, max(first + 20, max(active, default=512) + 5))

    def series(section, key, start=0, stop=512):
        return [(name, [r[section][key] for r in rows[start:stop + 1]]) for name, rows in trials]

    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1740" '
        'viewBox="0 0 1600 1740" role="img" aria-labelledby="title description">',
        '<title id="title">GENESIS · Доступные ресурсы и первые популяции</title>',
        '<desc id="description">Три расчёта с разными ограничениями работы и щёлочностью. '
        'Вверху показаны ресурсы источника, запас структур и численность. '
        'Внизу показаны доступный углерод и полезная работа по всем районам.</desc>',
        '<rect width="1600" height="1740" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(62, 49, "AIVERSE    /    GENESIS", 19, COLORS[0], True),
        label(1530, 49, "Три сценария   ·   512 шагов модели", 20, COLORS[0], True, "end"),
        label(62, 110, "Доступные ресурсы и первые популяции", 45, bold=True),
        '<path d="M62 141H1538" stroke="#a8bfbb"/>',
        label(62, 180, "Подробно   ·   шаг модели", 21, MUTED, True),
    ]
    for top, title, unit, section, key in (
        (211, "Фиксация C в источнике", "ммоль C за шаг", "processes", "sourceInputMmol"),
        (431, "Работа в источнике", "Дж за шаг", "processes", "sourceWorkJ"),
        (651, "Углерод структур", "Запас, ммоль C", "prebiotic", "boundMmol"),
        (871, "Численность всех групп", "Условные единицы", "planet", "population"),
    ):
        parts.extend(early_panel(top, title, unit, series(section, key, first, last), first, last))

    parts.extend(('<path d="M62 1074H1538" stroke="#a8bfbb"/>',
                  label(62, 1112, "Все районы   ·   шаг модели", 21, MUTED, True)))
    for tick in MARKS:
        parts.append(label(f"{position(tick):.2f}", 1112, tick, 19, MUTED, align="middle"))
    parts.extend(panel(1140, "Свободный CO₂", "В начале шага, ммоль C", series("processes", "freeMmol")))
    parts.extend(panel(1360, "Полезная работа", "Дж за шаг", series("processes", "usableJ")))
    parts.extend((
        '<path d="M62 1570H1538" stroke="#a8bfbb"/>',
        label(62, 1612, f"Щёлочность в первых двух опытах равна {alkalinity} мкэкв/л. В третьем она повышена до 3500 мкэкв/л.", 19, MUTED),
        label(62, 1652, "Во втором опыте отключён расчёт предела полезной работы. Запасы реагентов по-прежнему конечны.", 19, MUTED),
        label(62, 1692, "Верхнее окно охватывает все шаги с ненулевым запасом структур или численностью. Близкие линии могут совпадать.", 19, MUTED),
        '</g>', '</svg>', '',
    ))
    return "\n".join(parts).encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true", help="Обновить график")
    args = parser.parse_args()
    trials = []
    for name, changes in SCENARIOS:
        cfg, rows = snapshot(args.bridge, changes)
        if not trials:
            base = cfg
            if base["workLimitEnabled"] != 1 or base["alkalinityMicroEqL"] >= 3500:
                raise ValueError("Неожиданные настройки базового расчёта")
        if cfg != {**base, **changes}:
            raise ValueError("Опыты различаются дополнительными настройками")
        trials.append((name, rows))
    svg = render(trials, base["alkalinityMicroEqL"])
    if args.write:
        DESTINATION.write_bytes(svg)
        print("Обновлён", DESTINATION.name)
    elif not DESTINATION.is_file() or DESTINATION.read_bytes() != svg:
        raise SystemExit(f"{DESTINATION.name} отсутствует или отличается от расчёта GENESIS")
    else:
        print(DESTINATION.name, "совпадает с расчётом GENESIS")


if __name__ == "__main__":
    main()
