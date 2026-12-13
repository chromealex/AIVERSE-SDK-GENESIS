#!/usr/bin/env python3
"""Подбор трёх параметров по двум датам и независимые проверки истории Земли."""
import argparse
import csv
import io
import itertools
import json
from pathlib import Path
import subprocess

from oxygenation import audit, check


DOC = Path(__file__).resolve().parents[1] / "docs" / "ancient-earth.md"
CSV = DOC.with_suffix(".csv")
START, END = "<!-- ancient-earth-results -->", "<!-- /ancient-earth-results -->"
PARAMS = ("exposedIronPermille", "ironReleasePermille", "photoCapacity")
GRID = tuple(itertools.product((0, 10, 30, 60, 100), (0, 1, 3, 5), (750, 1000, 1500)))
SEEDS = (1, 7, 19, 73, 137, 313, 793, 2025)
WINDOWS = (6, 12, 24)
AGE, TICKS, MODERN = 4540, 512, 209460


def age(tick):
    return "" if tick < 0 else f"{AGE * (TICKS - tick) / TICKS:.3f}"


def key(row, window=12):
    # Squared age errors in exact units of (1/512 Ma)^2, with a missing-event penalty.
    def error(tick, target):
        return AGE * TICKS if tick < 0 else AGE * (TICKS - tick) - target * TICKS

    start = int(row["firstCrossing"])
    end = int(row["persistentStart"]) if int(row["runLength"]) >= window else -1
    score = error(start, 2430) ** 2 + error(end, 2220) ** 2
    return score, tuple(int(row[k]) for k in PARAMS)


def bracket(target):
    a, remainder = divmod((AGE - target) * TICKS, AGE)
    return a, a + int(bool(remainder))


def trial(bridge, params, seed, fixed):
    request = dict(zip(PARAMS, params, strict=True), seed=seed, interval=1, mapInterval=0)
    output = subprocess.check_output([bridge, json.dumps(request), "--earth-complexity"])
    result = json.loads(output)
    rows, cfg = result["history"], result["settings"]
    if (result["schema"] != 16 or result["experiment"] != "earthComplexity"
            or len(rows) != TICKS + 1 or not result["elementBalance"]
            or result["energyResidualJ"] or result["sinkResidualMilliJ"]):
        raise ValueError(f"Недостоверная история для {request}")
    check(cfg, request, 0)
    other = {k: v for k, v in cfg.items() if k not in request}
    if fixed and fixed != other:
        raise ValueError("Изменились фиксированные параметры")
    fixed.update(other)
    diag = audit(rows, cfg)
    run = diag["runLength"]
    start = TICKS + 1 - run if run else -1
    first = diag["firstCrossing"]
    out = dict(seed=seed, **dict(zip(PARAMS, params, strict=True)), firstCrossing=first,
               firstCrossingMa=age(first), persistentStart=start, runLength=run)
    for window in WINDOWS:
        out[f"persistentMa{window}"] = age(start) if run >= window else ""
        out[f"scoreMa2_{window}"] = f"{key(out, window)[0] / TICKS**2:.3f}"
    # These columns never participate in key(), including tie-breaking.
    a, b = bracket(2700)
    early, late = bracket(3480)
    older, younger = rows[a]["oxygenPpm"], rows[b]["oxygenPpm"]
    out.update(drops=diag["drops"], oxygen2700OlderPpm=older, oxygen2700YoungerPpm=younger,
               archeanConflict=int(min(older, younger) * 1000000 >= MODERN),
               oxygenFinalPpm=diag["finalPpm"], modernAbsErrorPpm=abs(diag["finalPpm"] - MODERN),
               population3480Older=rows[early]["planet"]["population"],
               population3480Younger=rows[late]["planet"]["population"])
    return {k: str(v) for k, v in out.items()}


def winner(grid, window=12):
    return min(grid, key=lambda row: key(row, window))


def results(records):
    grid, held = records[:len(GRID)], records[len(GRID):]
    base = next(r for r in grid if key(r)[1] == (100, 5, 1000))
    best = winner(grid)
    lines = ["| Окно | Доступность FeO, ‰ | Высвобождение, ‰ | Фотоёмкость | Первый подъём, млн лет | Устойчивый, млн лет | Ошибка, (млн лет)² |",
             "| --- | ---: | ---: | ---: | ---: | ---: | ---: |"]
    for label, window, row in [("Исходный", 12, base)] + [(str(w), w, winner(grid, w)) for w in WINDOWS]:
        cells = [label, *(row[p] for p in PARAMS), row["firstCrossingMa"],
                 row[f"persistentMa{window}"], row[f"scoreMa2_{window}"]]
        lines.append("| " + " | ".join(x or "—" for x in cells) + " |")
    matches = sum(key(r)[0] == key(best)[0] for r in grid)
    ends = sum(bool(r["persistentMa12"]) for r in grid)
    lines += ["", f"Конечная серия длиной не менее 12 состояний есть у {ends} из {len(grid)} вариантов. "
              f"Число точек с минимальной ошибкой при этом окне равно {matches}.", "",
              "| Seed | Первый подъём | Устойчивый | Спады | O₂ около 2700 млн лет | Итог O₂ | Ошибка O₂ | Популяция около 3480 млн лет |",
              "| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"]
    for row in [best, *held]:
        cells = [row["seed"], row["firstCrossingMa"], row["persistentMa12"], row["drops"],
                 row["oxygen2700OlderPpm"] + " / " + row["oxygen2700YoungerPpm"],
                 row["oxygenFinalPpm"], row["modernAbsErrorPpm"],
                 row["population3480Older"] + " / " + row["population3480Younger"]]
        lines.append("| " + " | ".join(x or "—" for x in cells) + " |")
    dips = sum(int(r["drops"]) > 0 for r in held)
    early = sum(int(r["archeanConflict"]) for r in held)
    errors = [int(r["modernAbsErrorPpm"]) for r in held]
    distinct = sum(bool(r["persistentMa12"]) and r["firstCrossing"] != r["persistentStart"] for r in held)
    lines += ["", f"В {len(held)} дополнительных историях при фиксированных параметрах два разных подъёма "
              f"получены в {distinct} случаях, спад ниже порога хотя бы один раз — в {dips}. "
              f"Обе оценки для архея превышают предел в {early} случаях. "
              f"Абсолютная ошибка современной доли O₂ составляет от {min(errors)} до {max(errors)} ppm."]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--write", action="store_true")
    group.add_argument("--quick", action="store_true")
    args = parser.parse_args()
    bridge = args.bridge.resolve()
    fixed = {}
    if args.quick:
        records = list(csv.DictReader(io.StringIO(CSV.read_text(encoding="utf-8"))))
        grid = records[:len(GRID)]
        if tuple(key(r)[1] for r in grid) != GRID or any(r["seed"] != "42" for r in grid):
            raise ValueError("Нарушена сетка подбора")
    else:
        grid = [trial(bridge, params, 42, fixed) for params in GRID]
    best = winner(grid)
    params = key(best)[1]
    if trial(bridge, params, 42, fixed) != best:
        raise ValueError("Выбранная точка не воспроизводится")
    if args.quick:
        expected = [(seed, params) for seed in SEEDS]
        if [(int(r["seed"]), key(r)[1]) for r in records[len(GRID):]] != expected:
            raise ValueError("Изменены контрольные параметры")
    else:
        records = grid + [trial(bridge, params, seed, fixed) for seed in SEEDS]
    buf = io.StringIO()
    writer = csv.DictWriter(buf, fieldnames=best.keys(), lineterminator="\n")
    writer.writeheader()
    writer.writerows(records)
    data = buf.getvalue().encode("utf-8")
    before, section = DOC.read_text(encoding="utf-8").split(START)
    _, after = section.split(END)
    markdown = (before + START + "\n\n" + results(records) + "\n\n" + END + after).encode("utf-8")
    if args.write:
        CSV.write_bytes(data)
        DOC.write_bytes(markdown)
    elif data != CSV.read_bytes() or markdown != DOC.read_bytes():
        raise SystemExit("Отчёт по древней Земле не совпадает с расчётом")
    print("Проверена одна точка" if args.quick else "Проверены 60 точек, повтор и 8 дополнительных историй")
    print(results(records))


if __name__ == "__main__":
    main()
