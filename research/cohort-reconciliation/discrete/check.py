"""Verify synthetic controls and optionally a separate CSV of direct observations."""
import argparse
import csv
from fractions import Fraction
import io
from pathlib import Path
import random
import subprocess

from oracle import INPUTS, OUTPUTS, SCHEMA, LIMIT, step


HERE = Path(__file__).resolve().parent
SYNTHETIC = [
    ("birth", 4, 8, 600, 0, 0),
    ("equalK", 4, 4, 1000, 250, 0),
    ("both", 4, 7, 101, 51, 0),
    ("aboveK", 4, 3, 100, 0, 0),
    ("saturated", 7, 3, 100, 9, 0),
    ("noK", 1, 0, 80, 120, 0),
    ("minusOne", 1, 0, 80, 120, 199),
    ("exactZero", 1, 0, 80, 120, 200),
    ("plusOne", 1, 0, 80, 120, 201),
    ("exactLoss", 1, 1, 0, 1000, 0),
    ("lossBeyondZero", 1, 0, 1000, 1, 0),
    ("inputNegative", 1, 2, 1, 0, -999),
    ("underLimit", LIMIT-1, LIMIT, 100000, 0, 999),
    ("upperClamp", LIMIT//2, LIMIT, 100000, 0, 0),
    ("lowerClamp", LIMIT, 0, 100000, 100000, 999),
    ("empty", 0, 7, 1000, 100, 999),
]


def fixtures():
    yield from SYNTHETIC
    for name, n, k, r, m in [("gain", 1, 2, 500, 0), ("loss", 1, 0, 80, 120)]:
        c = 0
        for t in range(1, 5):
            yield f"{name}{t}", n, k, r, m, c
            result = step(n, k, r, m, c)
            n, c = result["closing"], result["carry_out"]
        assert (n,c) == ((2,0) if name=="gain" else (0,800))
    # One physical index initially, capacity two. No growth or stock rescaling by rate.
    for scale in (1, 10, 100, 1000):
        yield f"scale{scale}", scale, 2*scale, 100, 125, 0


def encode(fields, rows):
    stream = io.StringIO()
    w = csv.writer(stream, lineterminator="\n")
    w.writerow(fields)
    w.writerows(rows)
    return stream.getvalue().encode()


def controls(write):
    rows, alternatives = [], []
    for key, *args in fixtures():
        result = step(*args)
        rows.append((key, *args, *(result[f] for f in OUTPUTS)))
        n = args[0]
        total = result["total_milli"]
        q = int(Fraction(total, 1000))
        scale = n if key.startswith("scale") else 1
        floor_original = Fraction(result["closing"], scale)
        amount = floor_original + Fraction(result["carry_out"], 1000*scale)
        alternatives.append((key, scale, result["ratio_milli"], result["logistic"],
                             total, result["whole"], result["clamp_delta"], result["extinct"],
                             n+q, total-1000*q, str(floor_original), str(amount)))
    trace = ("id,scale,ratio_milli,logistic,total_milli,whole,clamp_delta,extinct,"
             "trunc_raw_count,trunc_signed_carry,floor_original,combined_original")
    for path, data in [("synthetic.csv", encode(SCHEMA, rows)),
                       ("trace.csv", encode(trace.split(","), alternatives))]:
        if write:
            (HERE / path).write_bytes(data)
        assert (HERE / path).read_bytes() == data, path


def verify(stream, owner):
    reader = csv.reader(stream, strict=True)
    assert tuple(next(reader)) == SCHEMA, "Unexpected column layout"
    ids, inputs, outputs = set(), [], []
    for row in reader:
        assert len(row) == len(SCHEMA)
        key = row[0]
        assert key and not any(c.isspace() for c in key) and key not in ids, key
        ids.add(key)
        args = tuple(map(int, row[1:1+len(INPUTS)]))
        result = step(*args)
        expected = tuple(result[f] for f in OUTPUTS)
        observed = tuple(map(int, row[1+len(INPUTS):]))
        if expected != observed:
            raise ValueError(f"{key}: expected {expected}, observed {observed}")
        births, deaths, closing, carry = observed
        assert (1000*args[0]+args[-1]+births-deaths+1000*result["clamp_delta"]
                == 1000*closing+carry)
        inputs.append(args)
        outputs.append((key, (*observed, result["extinct"])))
    assert inputs, "Empty CSV"
    if owner:
        raw = "".join(" ".join(map(str, args))+"\n" for args in inputs)
        lines = subprocess.check_output([owner], input=raw, text=True).splitlines()
        assert len(lines) == len(outputs)
        for (key, expected), line in zip(outputs, lines):
            assert tuple(map(int, line.split())) == expected, key
    return len(inputs)


def stress(owner):
    rng = random.Random(6037)
    rows = []
    for i in range(4096):
        args = (rng.randint(0,LIMIT), rng.randint(0,LIMIT), rng.randint(0,100000),
                rng.randint(0,100000), rng.randint(-999,999))
        prediction = step(*args)
        rows.append((i, *args, *(prediction[k] for k in OUTPUTS)))
    return verify(io.StringIO(encode(SCHEMA,rows).decode()), owner)


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Require assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--owner", type=Path)
    parser.add_argument("--write", action="store_true")
    parser.add_argument("observations", type=Path, nargs="?")
    args = parser.parse_args()
    controls(args.write)
    assert step(4,3,100,0)["logistic"] == -133
    assert step(1,0,80,120,199)["carry_out"] == 999
    assert step(1,0,80,120,200)["closing"] == 1
    assert step(1,0,1000,1)["clamp_delta"] == 1
    for invalid in [(0,0,0,0,1000), (-1,0,0,0,0), (1,0,100001,0,0), (1.0,0,0,0,0)]:
        try:
            step(*invalid)
        except ValueError:
            continue
        raise AssertionError("Invalid input accepted")
    with (HERE/"synthetic.csv").open(newline="") as f:
        print("synthetic", verify(f, args.owner))
    corrupt = encode(SCHEMA, [("corrupt", 1,0,80,120,199,0,200,1,999)])
    try:
        verify(io.StringIO(corrupt.decode()), None)
    except ValueError:
        pass
    else:
        raise AssertionError("Corruption accepted")
    if args.owner:
        print("additional owner comparisons", stress(args.owner))
    if args.observations:
        with args.observations.open(newline="") as f:
            print("external rows", verify(f, args.owner))
