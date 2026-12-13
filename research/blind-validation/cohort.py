"""Blind cohort lock. No SDK import, model calls, raw output, or geological I/O."""
import csv
from collections import Counter
from decimal import Decimal, InvalidOperation
import hashlib
import io
import json
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
SOURCES = json.loads((HERE / "sources.json").read_text())
KEY = ("EXPOCODE", "STNNBR", "CASTNO", "SAMPNO")
MEASURED = ("BTLNBR", "SALNTY", "ALKALI", "TCARBN", "PH_TOT", "PHSPHT", "SILCAT")
FLAGS = tuple(name + "_FLAG_W" for name in MEASURED)
FIELDS = MEASURED + ("PH_TMP", "CTDTMP", "CTDPRS")
PROJECTION = KEY + FIELDS + FLAGS
UNITS = {"SALNTY": "PSS-78", "ALKALI": "UMOL/KG", "TCARBN": "UMOL/KG",
         "PHSPHT": "UMOL/KG", "SILCAT": "UMOL/KG", "PH_TOT": "",
         "PH_TMP": "DEG C", "CTDTMP": "ITS-90", "CTDPRS": "DBAR"}


class StopAudit(Exception):
    pass


def require(ok, message):
    if not ok:
        raise StopAudit(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def acquire(entry):
    require(entry["url"].startswith("https://cchdo.ucsd.edu/data/"), "Unapproved host")
    proc = subprocess.run(["curl", "--proto", "=https", "-fsL", "--max-time", "120",
                           "--retry", "2", entry["url"]], capture_output=True)
    require(proc.returncode == 0, "CCHDO download failed")
    require(sha(proc.stdout) == entry["sha256"], "Source digest mismatch")
    return proc.stdout


def decode(raw):
    lines = raw.decode("utf-8-sig").splitlines()
    require(lines and lines[0].strip() == "BOTTLE," + SOURCES["edition"], "Unexpected edition")
    reader = csv.reader((s for s in lines[1:] if s.strip() and not s.startswith("#")), strict=True)
    names = [s.strip() for s in next(reader)]
    units = [s.strip() for s in next(reader)]
    require(len(names) == len(set(names)) and set(PROJECTION) <= set(names), "Invalid header")
    unit_map = dict(zip(names, units, strict=True))
    require(all(unit_map[k] == v for k, v in UNITS.items()), "Unexpected scale or units")
    for cells in reader:
        if cells == ["END_DATA"]:
            require(next(reader, None) is None, "Trailing data")
            return
        require(len(names) == len(cells), "Malformed row")
        yield dict(zip(names, (v.strip() for v in cells)))
    raise StopAudit("Missing terminator")


def eligible(row):
    if any(row[k] != "2" for k in FLAGS):
        return "qc"
    try:
        x = {k: Decimal(row[k]) for k in FIELDS}
    except InvalidOperation:
        return "missing"
    if any(not v.is_finite() or v == -999 for v in x.values()):
        return "missing"
    if not (1 <= x["SALNTY"] <= 40 and 0 <= x["PH_TMP"] <= Decimal("39.85")
            and min(x["TCARBN"], x["ALKALI"]) > 0 and min(x["PHSPHT"], x["SILCAT"]) >= 0):
        return "domain"
    return "selected"


def summarize(records):
    seen = set()
    counts = Counter(dict.fromkeys(("qc", "missing", "domain", "selected"), 0))
    cohort = []
    for row in records:
        require(row["EXPOCODE"] == SOURCES["expocode"], "Wrong expedition")
        require(all(row[k].isascii() and row[k].isdigit() for k in KEY[1:]), "Invalid key")
        key = tuple(int(row[k]) for k in KEY[1:])
        require(key not in seen, "Duplicate key")
        seen.add(key)
        reason = eligible(row)
        counts[reason] += 1
        if reason == "selected":
            cohort.append((key, row))
    require(cohort, "Empty cohort")
    # Canonical UTF-8 CSV. Only a single digest over the whole projection is released.
    blob = io.StringIO(newline="")
    writer = csv.writer(blob, lineterminator="\n")
    writer.writerow(PROJECTION)
    for key, row in sorted(cohort):
        writer.writerow([SOURCES["expocode"], *key, *(row[k] for k in FIELDS + FLAGS)])
    return dict(total=len(seen), counts=dict(counts),
                stations=len({k[0] for k, _ in cohort}), casts=len({k[:2] for k, _ in cohort}),
                projection_sha256=sha(blob.getvalue().encode()))


def check_base():
    for name, digest in SOURCES["sha256_base"].items():
        require(sha((HERE.parents[1] / name).read_bytes()) == digest, "Base source changed")


def main():
    require(sys.argv[1:] in ([], ["--freeze"]), "Expected no option or --freeze")
    check_base()
    acquire(SOURCES["report"])
    summary = summarize(decode(acquire(SOURCES["bottle"])))
    path = HERE / "cohort.json"
    if sys.argv[1:]:
        with path.open("x", encoding="utf-8") as f:
            json.dump(summary, f, indent=2, sort_keys=True)
            f.write("\n")
    require(json.loads(path.read_text()) == summary, "Cohort mismatch")
    print("CCHDO inputs, code and blind cohort verified")


if __name__ == "__main__":
    try:
        main()
    except StopAudit as exc:
        sys.exit(str(exc))
    except (ValueError, StopIteration, csv.Error, OSError):
        sys.exit("Blind verification stopped. Check input format and lock status.")
