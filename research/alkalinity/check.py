"""Diagnostic comparison only. No parameters are learnt from PS94."""
import argparse
import csv
import hashlib
import itertools
import math
from pathlib import Path
import statistics
import subprocess

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
FIELDS = ("pH_total", "pH_sws", "alkalinity_borate", "aqueous_CO2", "bicarbonate", "carbonate")


def controls():
    return [(ta, dic, s, t) for (ta, dic), s, t in itertools.product(
        ((2300, 2000), (2150, 2200), (1650, 1400)), (5, 20, 32, 35, 40), (0, 10, 25, 39.85))]


def generate():
    import PyCO2SYS as pyco2
    import numpy as np
    if pyco2.__version__ != "1.8.3.4":
        raise RuntimeError("Unexpected PyCO2SYS reference version")
    ta, dic, s, t = np.array(controls()).T
    r = pyco2.sys(par1=ta, par2=dic, par1_type=1, par2_type=2, salinity=s, temperature=t,
                  pressure=0, opt_k_carbonic=15, opt_k_bisulfate=1, opt_k_fluoride=1,
                  opt_total_borate=2, opt_pH_scale=1, opt_buffers_mode=0)
    with (HERE/"reference.csv").open("w") as f:
        out = csv.writer(f, lineterminator="\n")
        out.writerow(["ta", "dic", "salinity", "temperature_C", *FIELDS])
        for i, sample in enumerate(controls()):
            out.writerow([*sample, *(f"{r[k][i]:.11f}" for k in FIELDS)])


def batch(driver, inputs):
    lines = "".join(" ".join(map(str, r))+"\n" for r in inputs)
    raw = subprocess.check_output([driver], text=True, input=lines)
    rows = [tuple(map(float, s.split())) for s in raw.splitlines()]
    if len(rows) != len(inputs) or any(len(r) != 6 or not all(map(math.isfinite, r)) for r in rows):
        raise ValueError("Invalid response")
    return rows


def check(driver):
    with (HERE/"reference.csv").open() as f:
        references = [list(map(float, r)) for r in list(csv.reader(f))[1:]]
    if [tuple(r[:4]) for r in references] != controls():
        raise ValueError("Unexpected control grid")
    pred = batch(driver, controls())
    peaks = [max(abs(a[i]-b[i+4]) for a, b in zip(pred, references)) for i in range(6)]
    print("Maximum errors vs PyCO2SYS", dict(zip(FIELDS, peaks)))
    if max(peaks[:2]) > 2e-6 or max(peaks[2:]) > 1e-3:
        raise ValueError("Reference mismatch")
    path = ROOT/"data/ps94.csv"
    if hashlib.sha256(path.read_bytes()).hexdigest() != (
            "63291bcb0a01e3293b401d5e6aa39d8c628a06ff84360e7e40ad9dd504b1e3cc"):
        raise ValueError("PS94 mismatch")
    with path.open() as f:
        samples = list(csv.DictReader(f))
    predictions = batch(driver, [(r["ta"], r["dic"], r["salinity"], 25) for r in samples])
    errors = [p[0]-float(r["ph_measured"]) for p, r in zip(predictions, samples)]
    print("PS94", len(errors), "bias %.8f MAE %.8f RMSE %.8f maxAbs %.8f" % (
        statistics.mean(errors), statistics.mean(map(abs, errors)),
        math.sqrt(statistics.mean(v*v for v in errors)), max(map(abs, errors))))
    return predictions


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--regenerate-reference", action="store_true")
    args = parser.parse_args()
    if args.regenerate_reference:
        generate()
    a, b = [check(args.build.resolve()/f"driver{i}") for i in (0, 1)]
    if a != b:
        raise ValueError("The two builds differ on PS94")
