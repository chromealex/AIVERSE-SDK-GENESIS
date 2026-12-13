"""Offline screen of fixed trajectories. Does not rerun ecology with a modified phase."""
import argparse
import csv
from io import StringIO
import json
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent


def screen(bridge, tf):
    out = StringIO()
    w = csv.writer(out, lineterminator="\n")
    w.writerow(["feedback", "firstTick", "lastTick", "samples", "startMilliK47",
                "endMilliK47", "minMilliK47", "maxMilliK47", "water47", "screen47",
                "minWetOceanCells", "minScreenOceanCells", "maxScreenOceanCells",
                "liveSamplesPlanet", "activeGasSamples47", "belowChemistryFloor47"])
    expected = {
        0: ([12,102,136], [12]),
        500: ([12,63,307,332,363], [12,65,284]),
        1000: ([12,55,496], [12,55,479]),
    }
    for feedback, transitions in expected.items():
        inputs = dict(seed=42, sourceRegion=47, interval=1, mapInterval=1,
                      iceFeedbackPermille=feedback, salinityMilli=35000)
        data = json.loads(subprocess.check_output([bridge, json.dumps(inputs), "--earth-ocean"]))
        rows = data["history"]
        if data["schema"] != 21 or [x["tick"] for x in rows] != list(range(513)):
            raise ValueError("Expected complete schema 21 history")
        if any(data["settings"][k] != v for k,v in inputs.items() if k not in ("interval","mapInterval")):
            raise ValueError("Unexpected bridge settings")
        records = []
        for x in rows:
            r = x["regional"]
            t = r["oceanMilliK"]
            area = [line.count(".") for line in x["continents"]["map"].splitlines()]
            # Require near-atmospheric pressure and nonempty local ocean.
            # Keep the actual hot gate and replace only the 273.160 K cold gate.
            if not (len(area) == len(t) == 32 and area[14] and 100000 <= x["planet"]["pressurePa"] <= 102000):
                raise ValueError("Outside trajectory screen")
            wet = [int(q > 0) for q in r["oceanLiquidPermille"]]
            alt = [int(q or tf*1000 <= temp < 273160) for q,temp in zip(wet,t)]
            cells = lambda mask: sum(a*u for a,u in zip(area,mask))
            records.append((wet[14], alt[14], t[14], cells(wet), cells(alt),
                            int(x["planet"]["population"] > 0), x["marine"]["valid"][46],
                            int(alt[14] and t[14] < 273150)))
        for k, wanted in enumerate(transitions):
            crossings = [i for i in range(1,len(rows)) if records[i][k] != records[i-1][k]]
            if crossings != wanted:
                raise ValueError((feedback, k, crossings))
        if min(abs(r[2] - tf*1000) for r in records) < 6:
            raise ValueError("Local transition sensitive to the 6 mK screening band")
        cuts = sorted({0, 513, *transitions[0], *transitions[1]})
        for i,j in zip(cuts,cuts[1:]):
            water, alt, temp, cells0, cells1, alive, active, below = zip(*records[i:j])
            w.writerow([feedback,i,j-1,j-i,temp[0],temp[-1],min(temp),max(temp),
                        water[0],alt[0],min(cells0),min(cells1),max(cells1),
                        sum(alive),sum(active),sum(below)])
    return out.getvalue().encode()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("check", type=Path)
    parser.add_argument("native", type=Path, help="directory with specimens0 and specimens1")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    outputs = {key:subprocess.check_output([args.check.resolve(), key])
               for key in ("water", "freeze", "mixing", "lab")}
    tf = next(float(r["freezingK"]) for r in csv.DictReader(StringIO(outputs["freeze"].decode()))
              if r["SP"] == "35" and r["seaDbar"] == "0")
    result = [screen(args.native.resolve() / f"specimens{k}", tf) for k in (0,1)]
    if result[0] != result[1]:
        raise ValueError("Different phase summaries across numeric modes")
    outputs["screen"] = result[0]
    for key, content in outputs.items():
        path = HERE / (key + ".csv")
        if args.write:
            path.write_bytes(content)
        if path.read_bytes() != content:
            raise ValueError("Mismatch in " + path.name)
    print("Ocean diagnostic checks and 3 x 513 samples in each of two modes match.")


if __name__ == "__main__":
    main()
