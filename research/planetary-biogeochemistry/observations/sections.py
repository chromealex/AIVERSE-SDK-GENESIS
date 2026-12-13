"""Reproducible, all-bottle projection of the three predeclared files."""
from collections import Counter
import csv
from datetime import datetime
import hashlib
import io
from pathlib import Path

HERE = Path(__file__).resolve().parent
SOURCES = {
    "I07N": ("33RO20180423", "ad7b4ca0e19523a0859b04730b1445a059aca89043939fbad5d9aa905211b4bf"),
    "P18": ("33RO20161119", "38e0394ad012dd1b6469c406048479a6f75894451ab2c7867f697aa66f4f08a2"),
    "A13.5": ("33H320240201", "c2de6bf24581f6991b68fd64cb551f7f30cbb0d595e55073b5803ca0e547b0ea"),
}
FIELDS = ("EXPOCODE STNNBR CASTNO SAMPNO DATE LATITUDE LONGITUDE CTDPRS PHSPHT SILCAT "
          "BTLNBR_FLAG_W CTDPRS_FLAG_W PHSPHT_FLAG_W SILCAT_FLAG_W").split()


def save(name, value, write):
    path = HERE / name
    if write:
        path.write_bytes(value)
    if path.read_bytes() != value:
        raise ValueError(f"{name} differs from replay")


def table(name, header, rows, write):
    stream = io.StringIO()
    w = csv.writer(stream, lineterminator="\n")
    w.writerow(header)
    for row in rows:
        w.writerow([f"{x:.10g}" if isinstance(x, float) else x for x in row])
    save(name, stream.getvalue().encode(), write)


def extract(base):
    for section, (code, digest) in SOURCES.items():
        raw = (base / (code + "_hy1.csv")).read_bytes()
        if hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError("unregistered version " + code)
        lines = iter(raw.decode("utf-8-sig").splitlines())
        header = next(x for x in lines if x.startswith("EXPOCODE,")).split(",")
        units = dict(zip(header, next(lines).split(",")))
        for key, unit in dict(CTDPRS="DBAR", PHSPHT="UMOL/KG", SILCAT="UMOL/KG").items():
            if units[key].strip() != unit:
                raise ValueError("inconsistent units " + key)
        if ("CTDPRS_FLAG_W" in header) != (section == "A13.5"):
            raise ValueError("unregistered pressure flag policy")
        for r in csv.DictReader(lines, fieldnames=header):
            if r["EXPOCODE"].strip() == "END_DATA":
                break
            if r["EXPOCODE"].strip() != code:
                raise ValueError("unexpected cruise")
            yield [r[k].strip() if k in header else "" for k in FIELDS]
        else:
            raise ValueError("missing END_DATA")


def exclusion(row, section):
    if row["BTLNBR_FLAG_W"] != "2":
        return "bottle"
    if section == "A13.5" and row["CTDPRS_FLAG_W"] != "2":
        return "pressureFlag"
    if any(row[k + "_FLAG_W"] != "2" for k in ("PHSPHT", "SILCAT")):
        return "chemicalFlags"
    try:
        datetime.strptime(row["DATE"], "%Y%m%d")
        if not (-90 <= float(row["LATITUDE"]) <= 90 and -180 <= float(row["LONGITUDE"]) <= 180):
            return "location"
    except ValueError:
        return "datePosition"
    try:
        if not 0 <= float(row["CTDPRS"]) < 6000:
            return "pressure"
        if not all(0 <= float(row[k]) <= 10000 for k in ("PHSPHT", "SILCAT")):
            return "pair"
    except ValueError:
        return "nonnumeric"
    return "used"


def unique(rows):
    names = {code: name for name, (code, _) in SOURCES.items()}
    keys, locations = set(), {}
    for r in rows:
        key = tuple(r[k] for k in FIELDS[:4])
        section = names[key[0]]
        if key in keys or not all(key):
            raise ValueError("duplicate or incomplete bottle identity")
        keys.add(key)
        if section != "A13.5" and r["CTDPRS_FLAG_W"]:
            raise ValueError("invented pressure flag")
        if exclusion(r, section) == "used":
            pos = (r["DATE"], float(r["LATITUDE"]), float(r["LONGITUDE"]))
            if locations.setdefault(pos, section) != section:
                raise ValueError("coincident locations across sections")


def observations(write=False, source=None):
    if source:
        table("sections.csv", FIELDS, extract(source), write)
    with (HERE / "sections.csv").open() as f:
        rows = list(csv.DictReader(f))
    unique(rows)
    reasons = "bottle pressureFlag chemicalFlags datePosition location pressure pair nonnumeric used".split()
    coverage, data = [], {}
    for name, (code, _) in SOURCES.items():
        all_rows = [r for r in rows if r["EXPOCODE"] == code]
        counts = Counter(exclusion(r, name) for r in all_rows)
        stations = len({r["STNNBR"] for r in all_rows})
        pairs = [(r["STNNBR"], float(r["CTDPRS"]), float(r["PHSPHT"]), float(r["SILCAT"]),
                  float(r["LATITUDE"]), float(r["LONGITUDE"]))
                 for r in all_rows if exclusion(r, name) == "used"]
        if not pairs or sum(counts[k] for k in reasons) != len(all_rows):
            raise ValueError(name + " invalid coverage")
        ns = len({r[0] for r in pairs})
        data[name] = (stations, pairs)
        limits = [v for k in (4, 5, 1)
                  for v in (min(r[k] for r in pairs), max(r[k] for r in pairs))]
        coverage.append([name, code, len(all_rows), stations, ns, ns / stations,
                         *(counts[k] for k in reasons), *limits])
        if name == "A13.5":
            with (HERE.parents[1] / "ocean-nutrients/observations/bottles.csv").open() as f:
                legacy = list(csv.DictReader(f))
            shared = [k for k in FIELDS if k in legacy[0]]
            for a, b in zip(all_rows, legacy, strict=True):
                if any(a[k] != b[k] for k in shared):
                    raise ValueError("A13.5 control mismatch")
    table("coverage.csv", ["section", "expocode", "rows", "stations", "covered", "fraction",
                          *reasons, "minLat", "maxLat", "minLon", "maxLon", "minDbar", "maxDbar"],
          coverage, write)
    return data
