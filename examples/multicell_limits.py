#!/usr/bin/env python3
"""Проверка порогов многоклеточности на сохранённых входах GENESIS."""
import argparse
import csv
import io
import itertools
import json
from pathlib import Path
import subprocess


DESTINATION = Path(__file__).resolve().parents[1] / "docs" / "multicell-limits.csv"
LIMITS = ("food", "water", "work", "oxygen", "differentiation", "development")
MODES = {20: ("earthProcesses", "--earth-processes"), 21: ("earthOcean", "--earth-ocean")}


def trials():
    for version in MODES:
        for region in (0, 47, 53):
            yield version, {"sourceRegion": region} if region else {}
    yield 21, dict(sourceRegion=47, sourceRegion2=53)
    for region in ({}, {"sourceRegion": 47}, {"sourceRegion": 53}, {"sourceRegion": 47, "sourceRegion2": 53}):
        yield 21, dict(chemicalCapacity=80, **region)


def snapshot(bridge, version, changes):
    experiment, mode = MODES[version]
    request = dict(interval=1, mapInterval=0, **changes)
    reply = subprocess.run([bridge.resolve(), json.dumps(request), mode], capture_output=True)
    if reply.returncode:
        raise ValueError(f"Ошибка расчёта {mode}, код {reply.returncode}")
    data = json.loads(reply.stdout)
    cfg = data["settings"]
    if (data["schema"], data["experiment"], len(data["history"])) != (version, experiment, 513):
        raise ValueError(f"Ожидалось 513 состояний {experiment} версии {version}")
    if not data["elementBalance"] or data["energyResidualJ"] or data["sinkResidualMilliJ"]:
        raise ValueError("Нарушен баланс вещества или энергии")
    if any(cfg[key] != value for key, value in changes.items()) or not all(
            cfg[key] for key in ("multicellularity", "development", "inheritance", "membranes")):
        raise ValueError("Неожиданные настройки эксперимента")
    return data


def development_limit(row, prev, cfg):
    dev = row["development"]
    current = dev["rolesPpm"]
    prior = prev["development"]["rolesPpm"]
    coupling = prev["inheritance"]["cooperationPermille"] * cfg["organizationPermille"] // 1000

    def pair(i, j):
        count = min(current[i], current[j], prior[i], prior[j])
        return min(1000, max(0, (count - 5000) // 40)) * coupling // 1000

    available = dev["budgetPermille"] - dev["spentPermille"]
    feed, move = dev["organsPermille"]
    feeding = min(feed, pair(1, 2), pair(2, 4), available)
    motion = min(move, pair(2, 4), pair(3, 4))
    return min(feeding, (feeding + motion) // 2)


def limits(row, prev, cfg):
    food = min(1000, sum(line["count"] for line in row["lines"][:2]))
    water = row["liquidPermille"][0]
    m = row["membranes"]
    work, useful = m["workJ"], m["usefulJ"]
    if not (0 <= row["aerobicJ"] <= work and 0 <= useful <= work):
        raise ValueError(f"Ошибка работы мембран на шаге {row['tick']}")
    # C++ assigns the remainder of useful work to the aerobic component.
    aerobic = useful - (work - row["aerobicJ"]) * useful // (work or 1)
    pa = row["planet"]["pressurePa"] * row["oxygenPpm"] // 1_000_000
    oxygen = 1000 * pa // (pa + 5000)
    multi = row["multicellularity"]
    shares = multi["sharesPpm"]
    differentiation = shares[2] // 1000
    development = development_limit(row, prev, cfg)
    if (min(shares) < 0 or sum(shares) != (1_000_000 if food else 0)
            or multi["supportPermille"] != differentiation
            or row["development"]["supportPermille"] != development):
        raise ValueError(f"Неверные доли или поддержка развития на шаге {row['tick']}")
    return food, water, min(1000, aerobic // 20), oxygen, differentiation, development


def advance(support, organization, capacity):
    support += max(-70, min(25, capacity - support))
    # C++ integer division truncates toward zero on both sides of 350.
    delta = (support - 350) // 10 if support >= 350 else -((350 - support) // 10)
    return support, max(0, min(1000, organization + delta))


def replay(inputs, omit=(), observations=None):
    keep = [i for i, name in enumerate(LIMITS) if name not in omit]
    support = organization = peak_capacity = peak_support = peak_organization = growth = longest = run = 0
    first = -1
    for tick, values in enumerate(inputs, 1):
        # Even the ceiling experiment requires existing basal counts and liquid water.
        capacity = min((values[i] for i in keep), default=1000) if values[0] and values[1] else 0
        support, organization = advance(support, organization, capacity)
        if observations is not None:
            row = observations[tick]
            if (support, organization) != (row["support"], row["organization"]):
                raise ValueError(f"Неверная поддержка или организация на шаге {tick}")
        if first < 0 and capacity and organization == 1000:
            first = tick
        peak_capacity = max(peak_capacity, capacity)
        peak_support = max(peak_support, support)
        peak_organization = max(peak_organization, organization)
        growth += support >= 360
        run = run + 1 if support >= 360 else 0
        longest = max(longest, run)
    return dict(peakCapacity=peak_capacity, peakSupport=peak_support, peakOrganization=peak_organization,
                support360Steps=growth, longest360=longest, firstThreshold=first)


def audit(data):
    rows, cfg = data["history"], data["settings"]
    if rows[0]["support"] or rows[0]["organization"]:
        raise ValueError("Начальные поддержка и организация должны быть нулевыми")
    first = [-1, -1]
    substantial = [-1, -1]
    peaks = [0, 0]
    dev_events = dict(firstSpecialization=-1, firstTissue=-1, firstOrgan=-1)
    inputs = []
    for tick, row in enumerate(rows):
        if row["tick"] != tick:
            raise ValueError(f"Нарушен порядок шагов на шаге {tick}")
        multi = row["multicellularity"]
        for i, key in enumerate(("firstColony", "firstDifferentiation")):
            value = multi["sharesPpm"][i + 1]
            peaks[i] = max(peaks[i], value)
            if value and first[i] < 0:
                first[i] = tick
            if value >= 200_000 and substantial[i] < 0:
                substantial[i] = tick
            if substantial[i] != multi[key]:
                raise ValueError(f"Неверное событие {key} на шаге {tick}")
        dev = row["development"]
        marks = (sum(dev["rolesPpm"][1:]) >= 50_000, max(dev["tissuesPermille"]) >= 200,
                 max(dev["organsPermille"]) >= 200)
        for key, reached in zip(dev_events, marks):
            if reached and dev_events[key] < 0:
                dev_events[key] = tick
            if dev_events[key] != dev[key]:
                raise ValueError(f"Неверное событие {key} на шаге {tick}")
        if tick:
            inputs.append(limits(row, rows[tick - 1], cfg))
    actual = replay(inputs, observations=rows)
    if actual["firstThreshold"] != data["events"]["multicellular"]:
        raise ValueError("Событие multicellular не совпало с пересчётом")
    stats = dict(schema=data["schema"], sourceRegion=cfg["sourceRegion"], sourceRegion2=cfg.get("sourceRegion2", 0),
                 chemicalCapacity=cfg["chemicalCapacity"], firstLife=data["events"]["firstLife"],
                 firstColonyShare=first[0], firstColony=substantial[0], peakColonyPpm=peaks[0],
                 firstDifferentiatedShare=first[1], firstDifferentiation=substantial[1],
                 peakDifferentiatedPpm=peaks[1], **dev_events,
                 peakSpecializedPpm=max(sum(r["development"]["rolesPpm"][1:]) for r in rows),
                 peakTissue=max(max(r["development"]["tissuesPermille"]) for r in rows),
                 peakOrgan=max(max(r["development"]["organsPermille"]) for r in rows),
                 multicellular=data["events"]["multicellular"],
                 occupiedWetSteps=sum(bool(v[0] and v[1]) for v in inputs),
                 lastWaterGroup=max((i for i, v in enumerate(inputs, 1) if v[0]), default=-1),
                 finalWaterCount=sum(line["count"] for line in rows[-1]["lines"][:2]))
    for name, values in zip(LIMITS, zip(*inputs)):
        stats["max_" + name] = max(values)
    return stats, inputs, actual


def records(data):
    stats, inputs, actual = audit(data)
    for count in range(len(LIMITS) + 1):
        for omit in itertools.combinations(LIMITS, count):
            metric = replay(inputs, omit) if omit else actual
            yield dict(**stats, omitted="+".join(omit) or "none", **metric)


def render(bridge):
    stream = io.StringIO()
    writer = None
    for version, changes in trials():
        for record in records(snapshot(bridge, version, changes)):
            if writer is None:
                writer = csv.DictWriter(stream, fieldnames=list(record), lineterminator="\n")
                writer.writeheader()
            writer.writerow(record)
    return stream.getvalue().encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true", help="Обновить таблицу")
    args = parser.parse_args()
    content = render(args.bridge)
    if args.write:
        DESTINATION.write_bytes(content)
        print("Обновлён", DESTINATION.name)
    elif not DESTINATION.is_file() or DESTINATION.read_bytes() != content:
        raise SystemExit(f"{DESTINATION.name} отсутствует или отличается от расчёта")
    else:
        print(DESTINATION.name, "совпадает с расчётом GENESIS")


if __name__ == "__main__":
    main()
