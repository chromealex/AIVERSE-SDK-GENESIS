"""Перебор двух множителей тепловой модели GENESIS. См. docs/fit-interior.md."""
import argparse
import json
from pathlib import Path
import subprocess


GRID = range(250, 3001, 25)
FIELDS = ("coreK", "mantleK", "coreHeatGW", "surfaceHeatGW", "radiogenicGW")
ARCH = [k for k in range(513) if 2500 * 512 <= 4540 * (512 - k) <= 3000 * 512]


def history(transport, radiogenic):
    """Тепловая часть Interior.h при I=600 и полной подвижности плит."""
    core, mantle, heat = 4700, 2080, 26400 * radiogenic // 1000
    cc = mc = dc = 0
    for tick in range(513):
        speed = max(0, min(1000, 2 * (mantle - 1100), 2700 - mantle))
        transfer = max(0, core - mantle - 1300) * (5000 + 8 * speed) // 1000
        out = max(0, mantle - 1250) * (28000 + 50 * speed) * transport // 1000000
        yield core, mantle, transfer, out, heat
        if tick == 512:
            break
        # В C++ целое деление со знаком округляет к нулю.
        cc -= transfer
        mc += transfer + heat - out
        dcore = -((-cc) // 6000)
        dmantle = mc // 18000 if mc >= 0 else -((-mc) // 18000)
        core += dcore
        mantle += dmantle
        cc -= dcore * 6000
        mc -= dmantle * 18000
        decay, dc = divmod(dc + 3 * heat, 1000)
        heat -= decay


def fit():
    best = None
    accepted = []
    for transport in GRID:
        for radiogenic in GRID:
            _, mantle, _, flow, _ = list(history(transport, radiogenic))[-1]
            dt, dq = mantle - 1623, flow - 47000
            score = (40 * dt) ** 2 + dq ** 2
            point = (score, transport, radiogenic)
            if best is None or point < best:
                best = point
            if abs(dt) <= 50 and abs(dq) <= 2000:
                accepted.append((transport, radiogenic, mantle, flow))
    if not accepted:
        raise ValueError("Ни одна пара не прошла современный контроль")
    return best[1:], accepted


def verify(bridge, pair, expected):
    request = dict(interval=1, generations=512, interiorPermille=600, mobilityPermille=1000,
                   dynamoPermille=1000, heatTransportPermille=pair[0], radiogenicPermille=pair[1])
    raw = subprocess.check_output([bridge, json.dumps(request), "--earth-history"])
    rows = json.loads(raw)["history"]
    if len(rows) != len(expected):
        raise AssertionError((pair, len(rows), len(expected)))
    for tick, (row, want) in enumerate(zip(rows, expected)):
        got = tuple(row["planet"][field] for field in FIELDS)
        if row["tick"] != tick or got != want:
            raise AssertionError((pair, tick, row["tick"], got, want))
    print("C++ и Python совпали", pair, len(rows))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bridge", type=Path, help="Сверить с CLI GENESIS")
    args = parser.parse_args()
    pair, accepted = fit()
    h, r = pair
    print("Точек сетки", len(GRID) ** 2, "прошли контроль", len(accepted), "минимум", pair)
    for field, column in zip(("heatTransportPermille", "radiogenicPermille", "mantleK", "surfaceHeatGW"),
                             zip(*accepted)):
        print(field, min(column), max(column))
    print("heatTransportPermille radiogenicPermille tick", *FIELDS)
    for params in ((1000, 1000), pair, (h - 100, r), (h + 100, r), (h, r - 100), (h, r + 100)):
        if not all(250 <= value <= 3000 for value in params):
            continue
        rows = list(history(*params))
        for tick in ((0, ARCH[0], ARCH[-1], 512) if params == pair else (512,)):
            print(*params, tick, *rows[tick])
        if args.bridge:
            verify(args.bridge.resolve(), params, rows)

    # Контроль другой эпохи выполняется только после выбора коэффициентов.
    for label, pairs in (("Лучший вариант", [pair]), ("Все прошедшие", [p[:2] for p in accepted])):
        temperatures = [row[1] for params in pairs
                        for tick, row in enumerate(history(*params)) if tick in ARCH]
        print(label, "мантийные К в архее", min(temperatures), max(temperatures),
              "внутри 1773–1873 К", sum(1773 <= t <= 1873 for t in temperatures), "из", len(temperatures))


if __name__ == "__main__":
    main()
