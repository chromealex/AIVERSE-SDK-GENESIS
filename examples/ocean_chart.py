#!/usr/bin/env python3
"""Compare the ocean experiment against a closed interface and two sources."""
import argparse
import json
from pathlib import Path
import subprocess

from carbon_chart import MARKS, panel, position
from complexity_chart import COLORS, MUTED, label
from prebiotic_chart import early_panel


OUT = Path(__file__).resolve().parents[1] / "docs" / "earth-ocean.svg"


def simulate(bridge, **kwargs):
    request = dict(sourceRegion=47, interval=1, mapInterval=1, **kwargs)
    data = json.loads(subprocess.check_output([bridge.resolve(), json.dumps(request), "--earth-ocean"]))
    assert data["schema"] == 21 and data["elementBalance"] and len(data["history"]) == 513
    assert not data["energyResidualJ"] and not data["sinkResidualMilliJ"]
    return data["history"]


def draw(bridge):
    base = simulate(bridge)
    closed = simulate(bridge, exchangePermille=0)
    fresh = simulate(bridge, salinityMilli=0)
    pair = simulate(bridge, sourceRegion2=53, chemicalCapacity=80)
    for name, rows in (("base", base), ("closed", closed), ("fresh", fresh)):
        first = next(r["tick"] for r in rows if r["planet"]["population"])
        loss = next(r["tick"] for r in rows[50:] if not r["regional"]["oceanLiquidPermille"][14])
        last = max(r["tick"] for r in rows if r["planet"]["population"])
        print(name, "first", first, "first dry from 50", loss, "last", last)
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="1520" '
        'viewBox="0 0 1600 1520" role="img" aria-labelledby="title description">',
        '<title id="title">Две независимые истории в одном океане</title>',
        '<desc id="description">Вверху два источника с общим пределом 80. '
        'Внизу три опыта с одним источником в районе 47 и пределом 20.</desc>',
        '<rect width="1600" height="1520" fill="#f6f7f3"/>',
        '<g font-family="Arial, DejaVu Sans, sans-serif">',
        label(62, 49, "AIVERSE    /    GENESIS", 19, COLORS[0], True),
        label(62, 110, "Две независимые истории в одном океане", 45, bold=True),
        label(1530, 49, "Схема 21   ·   seed 42", 20, COLORS[0], True, "end"),
        '<path d="M62 141H1538" stroke="#a8bfbb"/>',
        label(62, 180, "Два источника   ·   предел 80", 21, MUTED, True),
    ]
    first, last = 30, 70
    subset = pair[first:last+1]
    sources = [(f"Район {k}", [r["marine"]["sources"][j]["boundMmol"] for r in subset])
               for j,k in enumerate((47,53))]
    chemical = [(f"Район {k}", [r["ecosystems"]["chemical"][k-1] for r in subset]) for k in (47,53)]
    parts.extend(early_panel(211, "Углерод структур", "ммоль C", sources, first, last))
    parts.extend(early_panel(431, "Популяции", "Условные единицы", chemical, first, last))
    parts.extend(('<path d="M62 633H1538" stroke="#a8bfbb"/>',
                  label(62, 675, "Один источник   ·   предел 20", 21, MUTED, True)))
    for tick in MARKS:
        parts.append(label(f"{position(tick):.2f}", 675, tick, 19, MUTED, align="middle"))
    trials = (("Морская вода", base), ("Без обмена", closed), ("Пресная вода", fresh))
    gases = [(name, [r["marine"]["airMmol"] for r in rows]) for name, rows in trials]
    water = [(name, [r["regional"]["oceanLiquidPermille"][14] for r in rows]) for name, rows in trials]
    counts = [(name, [r["planet"]["population"] for r in rows]) for name, rows in trials]
    parts.extend(panel(705, "CO₂ в атмосфере", "ммоль", gases))
    parts.extend(panel(925, "Вода в районе 47", "Индекс, ‰", water))
    parts.extend(panel(1145, "Численность групп", "Условные единицы", counts))
    parts.extend((
        '<path d="M62 1360H1538" stroke="#a8bfbb"/>',
        label(62, 1408, "По горизонтали — шаги модели. Вверху связанный углерод передаётся при заселении каждого района отдельно.", 19, MUTED),
        label(62, 1455, "Внизу изменена только солёность или только обмен CO₂. Линии на общих участках могут совпадать.", 19, MUTED),
        '</g>', '</svg>', '',
    ))
    return "\n".join(parts).encode("utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    content = draw(args.bridge)
    if args.write:
        OUT.write_bytes(content)
    elif OUT.read_bytes() != content:
        raise SystemExit("Ocean chart differs")
