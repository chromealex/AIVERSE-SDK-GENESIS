"""Перебор тепловых коэффициентов для раздельных коры и мантии. См. docs/crust.md."""
import argparse
import json
from pathlib import Path
import subprocess

from fit_interior import ARCH, GRID


FIELDS = ("coreK", "mantleK", "crustK", "coreHeatGW", "crustHeatGW", "surfaceHeatGW",
          "radiogenicGW", "mantleRadiogenicGW", "crustRadiogenicGW",
          "coreCarry", "mantleCarry", "crustCarry")


def trunc(n, d):
    return n // d if n >= 0 else -((-n) // d)


def history(transport, radiogenic, share=350, conductivity=1000):
    """Тепловая часть Interior.h при I=600 и полной подвижности плит."""
    core, mantle, heat = 4700, 2080, 26400 * radiogenic // 1000
    crust = 288 + (mantle - 288) // 3
    cc = mc = rc = dc = 0
    b = 85 * conductivity
    for tick in range(513):
        speed = max(0, min(1000, 2 * (mantle - 1100), 2700 - mantle))
        transfer = max(0, core - mantle - 1300) * (5000 + 8 * speed) // 1000
        source = heat * share // 1000
        a = (28000 + 50 * speed) * transport // 2000
        d = 100000 + a + b
        n = 1000 * (100 * crust + rc + source) + a * mantle + b * 288
        exchange = trunc((d * mantle - n) * a, 1000 * d)
        out = trunc((n - d * 288) * b, 1000 * d)
        yield (core, mantle, crust, transfer, exchange, out, heat, heat - source, source, cc, mc, rc)
        if tick == 512:
            break
        cc -= transfer
        mc += transfer + heat - source - exchange
        rc += exchange + source - out
        dc_k, dm_k, dr_k = trunc(cc, 6000), trunc(mc, 17900), trunc(rc, 100)
        core += dc_k
        mantle += dm_k
        crust += dr_k
        cc -= dc_k * 6000
        mc -= dm_k * 17900
        rc -= dr_k * 100
        decay, dc = divmod(dc + 3 * heat, 1000)
        heat -= decay


def fit():
    best, accepted = None, []
    for h in GRID:
        for r in GRID:
            last = list(history(h, r))[-1]
            dt, dq = last[1] - 1623, last[5] - 47000
            candidate = ((40 * dt) ** 2 + dq ** 2, h, r)
            if best is None or candidate < best:
                best = candidate
            if abs(dt) <= 50 and abs(dq) <= 2000:
                accepted.append((h, r))
    if not accepted:
        raise ValueError("Ни одна пара не прошла современный контроль")
    return best[1:], accepted


def verify(bridge, params, expected):
    h, r, share, conductivity = params
    request = dict(interval=1, generations=512, interiorPermille=600, mobilityPermille=1000,
                   dynamoPermille=1000, heatTransportPermille=h, radiogenicPermille=r,
                   splitCrust=1, crustSharePermille=share, crustConductivityPermille=conductivity)
    data = json.loads(subprocess.check_output([bridge, json.dumps(request), "--earth-system"]))
    rows = data["history"]
    if data["schema"] != 13 or len(rows) != len(expected):
        raise AssertionError((data["schema"], len(rows), len(expected)))
    for tick, (row, want) in enumerate(zip(rows, expected)):
        got = tuple(row["planet"][field] for field in FIELDS)
        if row["tick"] != tick or got != want:
            raise AssertionError((params, tick, row["tick"], got, want))
    print("C++ и Python совпали", params, len(rows))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bridge", type=Path, help="Сверить с CLI GENESIS")
    args = parser.parse_args()
    pair, accepted = fit()
    print("Точек сетки", len(GRID) ** 2, "прошли контроль", len(accepted), "минимум", pair)
    for name, column in zip(("heatTransportPermille", "radiogenicPermille"), zip(*accepted)):
        print(name, min(column), max(column))
    print("H R доля проводимость tick", *FIELDS)
    for params in ((1500, 3000, 350, 1000), (*pair, 350, 1000),
                   (*pair, 0, 1000), (*pair, 350, 3000), (250, 3000, 1000, 250)):
        rows = list(history(*params))
        for tick in (ARCH[0], ARCH[-1], 512):
            print(*params, tick, *rows[tick])
        if args.bridge:
            verify(args.bridge.resolve(), params, rows)

    # Эпоха и радиогенная мощность коры не участвуют в минимизации.
    archives, sources = [], []
    for h, r in accepted:
        rows = list(history(h, r))
        archives.extend(rows[tick][1] for tick in ARCH)
        sources.append(rows[-1][8])
    print("Все прошедшие, мантия в архее, К", min(archives), max(archives))
    print("Все прошедшие, современный радиогенный нагрев коры, ГВт", min(sources), max(sources))


if __name__ == "__main__":
    main()
