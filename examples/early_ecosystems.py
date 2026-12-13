#!/usr/bin/env python3
"""Отбор сценариев по минимальному возрасту жизни и проверки вне подбора."""
import argparse
import csv
import io
import itertools
import json
from pathlib import Path
import subprocess


DOC = Path(__file__).resolve().parents[1] / "docs" / "early-ecosystems.md"
CSV = DOC.with_suffix(".csv")
START, END = "<!-- early-results -->", "<!-- /early-results -->"
GRID = tuple(itertools.product((0, 150, 300, 450, 600), (15, 25, 35)))
BASE = (600, 15)
SEEDS = (1, 7, 19)
MODERN = 209460


def bracket(age_ma):
    tick, remainder = divmod((4540 - age_ma) * 512, 4540)
    return tick, tick + int(bool(remainder))


def trial(bridge, fixed, point, seed, label, dark=False):
    interior, temperature = point
    inputs = dict(interval=1, mapInterval=0, seed=seed, interiorPermille=interior,
                  temperatureC=temperature, photoCapacity=0 if dark else 1000)
    result = json.loads(subprocess.check_output([bridge, json.dumps(inputs), "--earth-origins"]))
    cfg, rows = result["settings"], result["history"]
    if (result["schema"] != 18 or result["experiment"] != "earthOrigins" or len(rows) != 513
            or not result["elementBalance"] or result["energyResidualJ"] or result["sinkResidualMilliJ"]
            or any(cfg[k] != v for k, v in inputs.items())):
        raise ValueError(f"Недостоверный результат для {inputs}")
    other = {k: v for k, v in cfg.items() if k not in inputs}
    if fixed and fixed != other:
        raise ValueError("Изменились фиксированные условия")
    fixed.update(other)
    population, living = [], []
    for t, row in enumerate(rows):
        if row["tick"] != t or row["planet"]["ageMilliMa"] != (4540000*t + 256)//512:
            raise ValueError("Нарушена временная шкала")
        count = row["planet"]["population"]
        carbon = sum(row["biomass"]["livingMmol"])
        if carbon + row["biomass"]["detritusMmol"] != row["cMmol"] or min(carbon, count) < 0:
            raise ValueError(f"Нарушена разметка биомассы на шаге {t}")
        if dark and row["fixedMmol"]:
            raise ValueError("При отключённом фотосинтезе получена фотохимическая фиксация")
        population.append(count)
        living.append(carbon)
    a, b = bracket(3480)
    compatible = all(population[t] and living[t] for t in (a, b))
    first = next((t for t in range(513) if population[t] and living[t]), None)
    c, d = bracket(3200)
    e, f = bracket(2700)
    nitrogen = [rows[t]["nutrients"]["nitrogen"]["boundMmol"] for t in (c, d)]
    oxygen = [rows[t]["oxygenPpm"] for t in (e, f)]
    return dict(case=label, seed=seed, interiorPermille=interior, temperatureC=temperature,
                photoCapacity=inputs["photoCapacity"], distance=(600-interior)//150+(temperature-15)//10,
                compatible3480=int(compatible), firstLivingTick=first,
                population3480Older=population[a], population3480Younger=population[b],
                livingC3480Older=living[a], livingC3480Younger=living[b],
                nitrogen3200Older=nitrogen[0], nitrogen3200Younger=nitrogen[1],
                oxygen2700Older=oxygen[0], oxygen2700Younger=oxygen[1],
                archeanConflict=int(min(oxygen)*1000000 >= MODERN),
                oxygenFinalPpm=rows[-1]["oxygenPpm"], modernAbsErrorPpm=abs(rows[-1]["oxygenPpm"]-MODERN),
                photoFixedMmol=sum(row["fixedMmol"] for row in rows),
                darkFixedMmol=sum(row["hydrothermal"]["fixedMmol"] for row in rows))


def experiment(bridge):
    fixed = {}
    grid = [trial(bridge, fixed, point, 42, "grid") for point in GRID]
    eligible = [r for r in grid if r["compatible3480"]]
    # No holdout variable participates, even when several points tie.
    chosen = min(eligible, key=lambda r: (r["distance"], r["temperatureC"], -r["interiorPermille"])) if eligible else None
    point = (chosen["interiorPermille"], chosen["temperatureC"]) if chosen else BASE
    baseline = grid[GRID.index(BASE)]
    if trial(bridge, fixed, point, 42, "grid") != (chosen or baseline):
        raise ValueError("Повтор опыта не совпал")
    controls = [trial(bridge, fixed, point, seed, "seed") for seed in SEEDS]
    controls.append(trial(bridge, fixed, point, 42, "dark", dark=True))
    return grid, baseline, chosen, controls


def results(grid, baseline, chosen, controls):
    count = sum(r["compatible3480"] for r in grid)
    if chosen:
        outcome = (f"Из {len(grid)} вариантов ограничение выполняют {count}. "
                   f"Выбраны `interiorPermille={chosen['interiorPermille']}` и "
                   f"`temperatureC={chosen['temperatureC']}`.")
    else:
        outcome = ("Ни один из 15 вариантов не удовлетворяет ограничению. "
                   "Для контрольных опытов сохранены исходные настройки. Калибровка не удалась.")
    lines = [outcome, "", "| Опыт | Seed | Численность | Живой C | Связанный N | O₂ в архее | Итог O₂ | Ошибка O₂ |",
             "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |"]
    names = ["Исходный"] + (["Выбранный"] if chosen and chosen != baseline else [])
    names += ["Повтор с другим seed"]*len(SEEDS) + ["Без фотосинтеза"]
    examples = [baseline] + ([chosen] if chosen and chosen != baseline else []) + controls
    for name, row in zip(names, examples, strict=True):
        pairs = [f"{row[k+'Older']} / {row[k+'Younger']}" for k in
                 ("population3480", "livingC3480", "nitrogen3200", "oxygen2700")]
        cells = [name, str(row["seed"]), *pairs, str(row["oxygenFinalPpm"]), str(row["modernAbsErrorPpm"])]
        lines.append("| " + " | ".join(cells) + " |")
    repeats = controls[:-1]
    dark = controls[-1]
    lines += ["", f"При смене seed ограничение Дрессера выполнено в {sum(r['compatible3480'] for r in repeats)} "
              f"из {len(repeats)} случаев. Обе оценки O₂ в архее превышают предел в "
              f"{sum(r['archeanConflict'] for r in repeats)} случаях. "
              f"В опыте без фотосинтеза накопленная тёмная фиксация составила {dark['darkFixedMmol']} ммоль C. "
              f"Во всех 513 состояниях фотохимическая фиксация равна нулю."]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    grid, baseline, chosen, controls = experiment(args.bridge.resolve())
    buf = io.StringIO()
    writer = csv.DictWriter(buf, fieldnames=grid[0].keys(), lineterminator="\n")
    writer.writeheader()
    writer.writerows(grid + controls)
    data = buf.getvalue().encode("utf-8")
    before, section = DOC.read_text(encoding="utf-8").split(START)
    _, after = section.split(END)
    report = results(grid, baseline, chosen, controls)
    markdown = (before + START + "\n\n" + report + "\n\n" + END + after).encode("utf-8")
    if args.write:
        CSV.write_bytes(data)
        DOC.write_bytes(markdown)
    elif data != CSV.read_bytes() or markdown != DOC.read_bytes():
        raise SystemExit("Отчёт по ранним экосистемам не совпадает с расчётом")
    print(report)


if __name__ == "__main__":
    main()
