"""Check a previously unseen GO-SHIP cruise against the frozen SWS protocol."""
import argparse
import csv
from collections import defaultdict
from decimal import Decimal
import hashlib
import io
import math
from pathlib import Path
import statistics
import subprocess

from check_ps94 import prepare

ROOT = Path(__file__).resolve().parents[1]
TABLE = ROOT / "data/a16n.csv"
RESULTS = ROOT / "docs/a16n-errors.csv"
SOURCE = "658daa09642f8785fb89615c7217643e24cc2a68870cdc6e5e7c391d1e4cb29f"
EXPECTED = "af2d9a075e1ee29142e59722ab0dd5b5d992ee8a6b19f775628d270ec81869bf"


def extract(source):
    raw = source.read_bytes()
    if hashlib.sha256(raw).hexdigest() != SOURCE:
        raise ValueError("A16N source revision changed")
    f = io.StringIO(raw.decode("utf-8-sig"))
    header = next(l for l in f if l.startswith("EXPOCODE,")).strip().split(",")
    units = dict(zip(header, next(f).strip().split(",")))
    assert [units[k].strip() for k in ("SALNTY", "TCARBN", "ALKALI", "PH_TMP")] == [
        "PSS-78", "UMOL/KG", "UMOL/KG", "DEG C"]
    buf = io.StringIO()
    write = csv.writer(buf, lineterminator="\n")
    write.writerow(["sample_id", "site", "salinity", "ta", "dic", "ph_sws"])
    for row in csv.DictReader(f, fieldnames=header):
        if row["EXPOCODE"].strip() == "END_DATA":
            break
        assert row["EXPOCODE"].strip() == "33RO20130803"
        keys = ["SALNTY", "ALKALI", "TCARBN", "PH_SWS"]
        if any(row[k+"_FLAG_W"].strip() != "2" for k in keys):
            continue
        vals = [row[k].strip() for k in keys]
        if not all(vals) or row["PH_TMP"].strip() == "":
            continue
        s, ta, dic, ph = map(Decimal, vals)
        if (Decimal(row["PH_TMP"]) != 25 or not 5 <= s <= 40 or
                not 0 < ta <= 10000 or not 0 < dic <= 10000 or ph <= 0):
            continue
        site = "/".join(row[k].strip() for k in ("STNNBR", "CASTNO"))
        write.writerow([site+"/"+row["SAMPNO"].strip(), site, *vals])
    return buf.getvalue().encode()


def run(path, rows):
    raw = subprocess.check_output([path], input="".join(rows), text=True)
    return [line.split() for line in raw.splitlines()]


def score(build, rows):
    old = run(build/"native/ps94", ("%d %d %d\n" % prepare(r) for r in rows))
    inputs = ["{ta} {dic} {salinity} 25\n".format(**r) for r in rows]
    new = run(build/"alkalinity-check/driver0", inputs)
    assert new == run(build/"alkalinity-check/driver1", inputs)
    assert len(new) == len(old) == len(rows) and rows
    assert len({r["sample_id"] for r in rows}) == len(rows)
    buf = io.StringIO()
    write = csv.writer(buf, lineterminator="\n")
    write.writerow(["sample_id", "previous_sws", "extended_sws", "observed_sws", "old_error", "new_error"])
    errors = [[], []]
    casts = defaultdict(lambda: [[], []])
    for r, a, b in zip(rows, old, new):
        pred = int(a[0])/1000, float(b[1])
        diff = [v-float(r["ph_sws"]) for v in pred]
        for j, v in enumerate(diff):
            assert math.isfinite(v)
            errors[j].append(v)
            casts[r["site"]][j].append(abs(v))
        write.writerow([r["sample_id"], f"{pred[0]:.3f}", f"{pred[1]:.8f}", r["ph_sws"],
                        *(f"{v:.8f}" for v in diff)])
    mean = statistics.mean
    print(len(rows), "paired samples,", len(casts), "casts")
    for j, e in enumerate(errors):
        print(("previous", "extended")[j], "bias %.8f MAE %.8f RMSE %.8f castMAE %.8f" % (
            mean(e), mean(map(abs, e)), math.sqrt(mean(x*x for x in e)),
            mean(mean(c[j]) for c in casts.values())))
    print("paired MAE difference %.8f" % mean(abs(b)-abs(a) for a, b in zip(*errors)))
    return buf.getvalue().encode()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--source", type=Path, help="Local CCHDO 33RO20130803_hy1.csv")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    raw = extract(args.source) if args.source else TABLE.read_bytes()
    if hashlib.sha256(raw).hexdigest() != EXPECTED:
        raise ValueError("A16N selection changed")
    rows = list(csv.DictReader(io.StringIO(raw.decode())))
    results = score(args.build.resolve(), rows)
    if args.write:
        TABLE.write_bytes(raw)
        RESULTS.write_bytes(results)
    elif raw != TABLE.read_bytes() or results != RESULTS.read_bytes():
        raise SystemExit("A16N replay changed")
