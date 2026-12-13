#!/usr/bin/env python3
"""Render the 64 fixed-source trials and the paired controls from the verified CSV."""
import argparse
import csv
from pathlib import Path
from xml.sax.saxutils import escape


DOCS = Path(__file__).resolve().parents[1] / "docs"
PALETTE = ("#d5deda", "#cedeef", "#a94e32", "#006e60")
LABELS = ("Нет сборки", "Только копии", "Вымирание", "Выживание")


def outcome(r):
    if r["firstAssembly"] < 0:
        return 0
    if r["firstPopulation"] < 0:
        assert r["firstCopy"] > 0
        return 1
    return 3 if r["finalPopulation"] else 2


def draw(rows):
    fixed = [r for r in rows if r["case"] == "region"]
    assert [r["sourceRegion"] for r in fixed] == list(range(1, 65))
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" width="1440" height="874" '
             'viewBox="0 0 1440 874" role="img" aria-labelledby="title description">',
             '<title id="title">Судьба популяции в 64 опытах с разными источниками</title>',
             '<desc id="description">Цвет каждого прямоугольника показывает исход отдельного прогона. '
             'Слева север, справа юг. Ниже приведены результаты парных контролей.</desc>',
             '<rect width="1440" height="874" fill="#f6f7f3"/>',
             '<g font-family="Arial, DejaVu Sans, sans-serif">']

    def label(x, y, text, size=20, color="#15343e", bold=False, align="start"):
        weight = 700 if bold else 400
        parts.append(f'<text x="{x}" y="{y}" text-anchor="{align}" font-size="{size}" '
                     f'font-weight="{weight}" fill="{color}">{escape(str(text))}</text>')

    label(55, 53, "AIVERSE    /    GENESIS", 19, PALETTE[3], True)
    label(1385, 53, "Схема 20    ·    512 шагов", 19, PALETTE[3], True, "end")
    label(55, 114, "Где сохраняется популяция", 46, bold=True)
    label(55, 157, "Каждая ячейка — отдельный опыт. Меняется только район источника. Индекс подвижности коры 1000, seed 42.")
    for i, name in enumerate(LABELS):
        x = 56+330*i
        count = sum(outcome(r) == i for r in fixed)
        parts.append(f'<rect x="{x}" y="197" width="26" height="26" rx="4" fill="{PALETTE[i]}"/>')
        label(x+39, 219, f"{name}   ·   {count}", 21, bold=True)
    label(168, 275, "Север", 18)
    label(776, 275, "Экватор", 18, align="middle")
    label(1384, 275, "Юг", 18, align="end")
    for band, name in enumerate(("Суша", "Океан")):
        y = 294 + 76*band
        label(55, y+39, name, 23, bold=True)
        for k in range(32):
            r = fixed[band*32+k]
            c = outcome(r)
            x = 168+38*k
            parts.append(f'<rect x="{x}" y="{y}" width="35" height="62" rx="4" fill="{PALETTE[c]}"/>')
            label(x+17.5, y+38, r["sourceRegion"], 18, "#ffffff" if c>=2 else "#15343e", True, "middle")
    parts.append('<path d="M55 479H1385" stroke="#a8bfbb"/>')
    label(55, 539, "Два района при одинаковых начальных условиях", 30, bold=True)
    label(55, 578, "В каждом сравнении девять парных запусков. Показано число опытов с выжившей популяцией.")
    for j, region in enumerate((47, 63)):
        x = 56+680*j
        label(x, 638, f"Океанический район {region}", 23, bold=True)
        for i, mobility in enumerate((500, 1000)):
            runs = [r for r in rows if r["case"] == "paired" and r["sourceRegion"] == region
                    and r["mobilityPermille"] == mobility]
            assert len(runs) == 9
            y = 668+i*55
            label(x, y+22, f"Подвижность {mobility}", 19)
            for n, r in enumerate(runs):
                parts.append(f'<rect x="{x+214+33*n}" y="{y}" width="27" height="27" rx="5" '
                             f'fill="{PALETTE[outcome(r)]}"/>')
            label(x+536, y+22, f'{sum(outcome(r)==3 for r in runs)} из 9', 21, bold=True)
    label(55, 816, "Успех означает ненулевую численность на последнем шаге. Перенос источника меняет местный доступ к ресурсам.", 19)
    label(55, 848, "Районы — широтные полосы модели. Их номера не обозначают реальные географические объекты.", 19)
    return "\n".join(parts+["</g>", "</svg>", ""]).encode()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    with (DOCS / "earth-processes.csv").open() as f:
        rows = [{k: v if k == "case" else int(v) for k, v in r.items()} for r in csv.DictReader(f)]
    path = DOCS / "process-regions.svg"
    content = draw(rows)
    if args.write:
        path.write_bytes(content)
    elif path.read_bytes() != content:
        raise SystemExit("Regional chart differs")
