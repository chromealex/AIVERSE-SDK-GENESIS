"""Offline evaluation following docs/ps94-protocol.md. Run from the SDK root."""
import argparse
import csv
from decimal import Decimal, ROUND_HALF_UP
import hashlib
import io
import math
from pathlib import Path
import random
import statistics
import subprocess

from check_marine_carbonate import _constants, _marine_solution

ROOT = Path(__file__).resolve().parents[1]
TABLE = ROOT / "data/ps94.csv"
OUTPUT = ROOT / "docs/ps94-errors.csv"
DIGEST = "63291bcb0a01e3293b401d5e6aa39d8c628a06ff84360e7e40ad9dd504b1e3cc"


def offset(s):
    """SWS to total at 25 C, zero sea pressure. References in the report."""
    t = 298.15
    a = math.log(t)
    i = 19.924*s/(1000-1.005*s)
    w = 1-0.001005*s
    sulfate = 0.14*s/(96.062*1.80655)
    fluoride = 0.000067*s/(18.998*1.80655)
    ks = w*math.exp(141.328-4276.1/t-23.093*a
                    + math.sqrt(i)*(324.57-13856/t-47.986*a-2698*i/t)
                    + i*(35474/t-771.54+114.723*a+1776*i/t))
    kf = w*math.exp(1590.2/t-12.641+1.525*math.sqrt(i))
    return math.log10(1+fluoride/kf/(1+sulfate/ks))


def prepare(row):
    s = int((Decimal(row["salinity"])*1000).to_integral_value(rounding=ROUND_HALF_UP))
    ta, dic = (Decimal(row[k])*10000 for k in ("ta", "dic"))
    if int(ta) != ta or int(dic) != dic or min(ta, dic) <= 0 or not 1000 <= s <= 40000:
        raise ValueError(row["sample_id"])
    return s, int(ta), int(dic)


def score(driver):
    raw = TABLE.read_bytes()
    if hashlib.sha256(raw).hexdigest() != DIGEST:
        raise ValueError("Unexpected PS94 table")
    rows = list(csv.DictReader(io.StringIO(raw.decode())))
    if len(rows) != 391 or len({r["sample_id"] for r in rows}) != 391:
        raise ValueError("Incomplete PS94 set")
    inputs = [prepare(r) for r in rows]
    batch = "".join(f"{s} {ta} {dic}\n" for s, ta, dic in inputs)
    result = subprocess.check_output([driver], text=True, input=batch).splitlines()
    if len(result) != len(rows):
        raise ValueError("Incomplete predictions")
    buf = io.StringIO()
    out = csv.writer(buf, lineterminator="\n")
    out.writerow(["sample_id", "site", "ph_sws", "ph_total", "observed_total", "error"])
    groups = {}
    errors = []
    # Numerical control only. Keep the pre-specified prediction unchanged.
    deviation = []
    for r, (s, ta, dic), y in zip(rows, inputs, result):
        sws = int(y)/1000
        rho = _constants(298150, s)[0]
        control = _marine_solution(math.floor(dic*rho/10+.5), 1000000,
                                   math.floor(ta*rho/10000+.5), 298150, s)[0]
        deviation.append(abs(control-sws))
        total = sws+offset(s/1000)
        e = total-float(r["ph_measured"])
        if not math.isfinite(e):
            raise ValueError(r["sample_id"])
        errors.append(e)
        groups.setdefault(r["site"], []).append(e)
        out.writerow([r["sample_id"], r["site"], f"{sws:.3f}", f"{total:.8f}",
                      r["ph_measured"], f"{e:.8f}"])
    if len(groups) != 50:
        raise ValueError("Unexpected cast count")
    if max(deviation) > 0.00051:
        raise ValueError("Check numerical agreement with floating-point speciation")
    print("Maximum SWS numerical difference %.8f" % max(deviation))
    return buf.getvalue(), errors, groups


def summarize(errors, groups):
    casts = [(len(g), math.fsum(g), math.fsum(map(abs, g))) for _, g in sorted(groups.items())]
    rng = random.Random(42)
    boot = [[], []]
    for _ in range(10000):
        n, bias, mae = map(sum, zip(*(rng.choice(casts) for _ in casts)))
        boot[0].append(bias/n)
        boot[1].append(mae/n)
    absolute = sorted(map(abs, errors))
    mean = statistics.mean
    print(len(errors), "samples,", len(casts), "casts")
    print("MAE %.6f bias %.6f RMSE %.6f" %
          (mean(absolute), mean(errors), math.sqrt(mean(e*e for e in errors))))
    print("medianAbs %.6f p95Abs %.6f maxAbs %.6f equalCastMAE %.6f" %
          (statistics.median(absolute), absolute[math.ceil(.95*len(errors))-1],
           absolute[-1], mean(a/n for n, _, a in casts)))
    for name, draws in zip(("bias", "MAE"), boot):
        draws.sort()
        print(name, "cluster interval %.6f %.6f" % (draws[249], draws[9749]))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("driver", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    content, errors, groups = score(args.driver.resolve())
    if args.write:
        OUTPUT.write_bytes(content.encode())
    elif OUTPUT.read_bytes() != content.encode():
        raise SystemExit("PS94 predictions changed")
    summarize(errors, groups)
