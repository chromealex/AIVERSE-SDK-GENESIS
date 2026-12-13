#!/usr/bin/env python3
"""Проверка хронологии накопления кислорода по полным историям GENESIS."""
import argparse
import csv
import io
import itertools
import json
from pathlib import Path
import subprocess


OUT = Path(__file__).resolve().parents[1] / "docs" / "oxygenation.csv"
THRESHOLD, LENGTH = 3, 12


def scenarios():
    for exposed, release in itertools.product((0, 100, 250, 500, 1000), (0, 5, 50, 1000)):
        label = "baseline" if (exposed, release) == (100, 5) else "iron"
        yield label, {} if label == "baseline" else dict(exposedIronPermille=exposed, ironReleasePermille=release)
    for light in (0, 250, 500, 750, 900):
        yield "light", dict(lightPermille=light)


def check(record, expected, tick):
    for key, value in expected.items():
        if record[key] != value:
            raise ValueError(f"Шаг {tick}, {key}: {record[key]} вместо {value}")


def chronology(flags):
    # Reconstruct each interval from the latest below-threshold observation.
    last_low = first = sustained = -1
    drops = 0
    for tick, high in enumerate(flags):
        if high:
            if first < 0:
                first = tick
        else:
            drops += int(last_low < tick - 1)
            last_low = tick
        length = tick - last_low
        current = last_low + 1 if length >= LENGTH else -1
        if current >= 0 and sustained < 0:
            sustained = current
        yield dict(firstCrossing=first, firstSustained=sustained,
                   persistentSince=current, drops=drops, runLength=length)


def audit(rows, s):
    shield = s["ferrousMmol"] - s["ferrousMmol"] * s["exposedIronPermille"] // 1000
    carry = produced = oxidized = iron = hydrogen = 0
    first = -1
    atmosphere = s["oxygenPpm"]
    events = chronology(row["oxygenPpm"] >= THRESHOLD for row in rows)
    for tick, (row, event) in enumerate(zip(rows, events)):
        check(row, {"tick": tick}, tick)
        geo, planet = row["geology"], row["planet"]
        check(planet, {"ageMilliMa": (4540000 * tick + 256) // 512}, tick)
        released = 0
        if tick:
            amount = (shield * s["ironReleasePermille"] * planet["weatheringPermille"]
                      * row["regional"]["wetLandPermille"] + carry)
            released, carry = divmod(amount, 10**9)
            shield -= released
            if not shield:
                carry = 0
        if row["fixedMmol"] and first < 0:
            first = tick
        produced += row["fixedMmol"]
        oxidized += row["oxidizedMmol"]
        atmosphere += row["fixedMmol"] - row["oxidizedMmol"]
        # Competing demands draw on the opening stores after exposure and
        # external H2 input. Exact ties alternate between the two sinks.
        available = s["ferrousMmol"] - 4 * iron - shield
        reduced = s["reducedHydrogenMmol"] + geo["externalH2Mmol"] - 2 * hydrogen
        if min(available, reduced, atmosphere, shield) < 0:
            raise ValueError(f"Отрицательный запас на шаге {tick}")
        fi = min(s["ironRate"], available // 4)
        hy = min(s["hydrogenRate"], reduced // 2)
        draw = min(atmosphere, fi + hy) if tick else 0
        used, remainder = divmod(draw * fi, fi + hy or 1)
        if fi + hy and (2 * remainder > fi + hy or (2 * remainder == fi + hy and tick % 2)):
            used += 1
        iron += used
        hydrogen += draw - used
        atmosphere -= draw
        check(geo, dict(ironSinkMmol=used, hydrogenSinkMmol=draw - used,
                        ferrousMmol=s["ferrousMmol"] - 4 * iron, ferricMmol=2 * iron,
                        reducedHydrogenMmol=reduced - 2 * (draw - used),
                        geologicalOxygenMmol=iron + hydrogen), tick)
        check(row, {"oxygenPpm": atmosphere}, tick)
        check(row["oxygenation"], dict(event, thresholdPpm=THRESHOLD, persistenceTicks=LENGTH,
                                      firstProduction=first, shieldedMmol=shield, releasedMmol=released,
                                      carry=carry, producedMmol=produced,
                                      consumedMmol=oxidized + iron + hydrogen), tick)
    return dict(firstProduction=first, **event, produced=produced, oxidation=oxidized,
                ironSink=iron, hydrogenSink=hydrogen, finalShielded=shield, finalPpm=atmosphere)


def trial(bridge, case, cfg):
    args = json.dumps(dict(cfg, interval=1))
    result = json.loads(subprocess.check_output([bridge, args, "--earth-transitions"]))
    rows, s = result["history"], result["settings"]
    if (result["schema"] != 15 or result["experiment"] != "earthTransitions"
            or len(rows) != 513 or not result["elementBalance"]
            or result["energyResidualJ"] or result["sinkResidualMilliJ"]):
        raise ValueError(f"Неполная история или нарушен баланс для {cfg}")
    check(s, dict(dict(exposedIronPermille=100, ironReleasePermille=5), **cfg), 0)
    diagnostics = audit(rows, s)
    # Sensitivity to pressure: 10^-5 of 209460 ppm at 101325 Pa.
    pal = list(chronology(row["oxygenPpm"] * row["planet"]["pressurePa"] * 100000
                          >= 209460 * 101325 for row in rows))[-1]

    def age(tick, reference=0):
        if tick < 0:
            return ""
        # Signed age difference: positive means earlier in geological time.
        delta = 4540000 - rows[tick]["planet"]["ageMilliMa"] - reference * 1000
        return ("-" if delta < 0 else "") + f"{abs(delta) // 1000}.{abs(delta) % 1000:03d}"

    start, end = diagnostics["firstCrossing"], diagnostics["persistentSince"]
    return dict(case=case, seed=s["seed"], exposedIronPermille=s["exposedIronPermille"],
                ironReleasePermille=s["ironReleasePermille"], lightPermille=s["lightPermille"],
                **diagnostics, peakPpm=max(row["oxygenPpm"] for row in rows),
                firstCrossingMa=age(start), firstSustainedMa=age(diagnostics["firstSustained"]),
                persistentSinceMa=age(end), crossingMinus2430Ma=age(start, 2430),
                persistentMinus2220Ma=age(end, 2220), pressureFirstCrossing=pal["firstCrossing"],
                pressurePersistentSince=pal["persistentSince"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bridge", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    records = [trial(args.bridge.resolve(), name, cfg) for name, cfg in scenarios()]
    buffer = io.StringIO()
    writer = csv.DictWriter(buffer, fieldnames=records[0].keys(), lineterminator="\n")
    writer.writeheader()
    writer.writerows(records)
    csv_bytes = buffer.getvalue().encode("utf-8")
    if args.write:
        OUT.write_bytes(csv_bytes)
    elif not OUT.is_file() or OUT.read_bytes() != csv_bytes:
        raise SystemExit("docs/oxygenation.csv отсутствует или отличается от расчёта")
    print("Проверено историй", len(records))
    for key in ("firstProduction", "firstCrossing", "firstSustained", "persistentSince"):
        print(key, sum(r[key] >= 0 for r in records))
    print("Базовый расчёт", next(r for r in records if r["case"] == "baseline"))


if __name__ == "__main__":
    main()
