"""Cross-mode replay, transfer, controls and archive checks for science S4."""
import csv
import hashlib
import io
import math
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools" / "reproduce" / "coupled"
sys.path.insert(0, str(TOOLS))
import report as r


def rejects(call, *args):
    try:
        call(*args)
    except ValueError:
        return
    raise AssertionError("corrupted history accepted")


def tamper(kind, data, field, value):
    table = list(csv.reader(io.StringIO(data)))
    table[2][table[0].index(field)] = value
    rejects(r.parse, kind, "\n".join(",".join(row) for row in table))


def verify_protocol():
    raw = (TOOLS / "protocol.json").read_text(encoding="utf-8")
    r.require(hashlib.sha256(raw.encode()).hexdigest() ==
              "ef0277552c32382b404f74c9c1ec4c81c6744272470247261a8ac49c7b6cd908", "S4 protocol changed")
    r.require(len(r.original_screens()) == 6, "original observations missing")
    r.require(r.compare(0, {"above": 0}) == "depleted", "dry Venus")
    r.require(r.compare(25, {"min": 25, "max": 28}) == "within", "inclusive thermal screen")


def verify_results(output):
    data = {}
    for kind in r.FIELDS:
        text = output[kind + ".csv"]
        lines = text.splitlines()
        rejects(r.parse, kind, "\n".join(lines[:-1]))
        rejects(r.parse, kind, "\n".join(lines[:2] + lines[1:]))
        tamper(kind, text, "age_myr", "nan")
        data[kind] = r.parse(kind, text)
    tamper("early", output["early.csv"], "water_kg", "0")
    tamper("orbit", output["orbit.csv"], "work_j", "1")
    tamper("orbit", output["orbit.csv"], "momentum_change_nms", "1")
    tamper("ice", output["ice.csv"], "ice_km", "1e10")
    data["ice"]["enceladus", "free"][100]["tidal_gw"] = 1.
    rejects(r.link, data)
    table = list(csv.DictReader(io.StringIO(output["comparisons.csv"])))
    r.require(len(table) == 12+16+6, "missing or extra comparisons")
    for row in table:
        body, epoch = row["body"], float(row["age_myr"])
        r.require(body != "m_earth" and epoch == (4570 if body in r.EARLY["bodies"] else 0),
                  "invalid observational epoch or body")
    thermal = [v for v in table if v["source"] == r.PROTOCOL["additional"]["source"]]
    r.require({row["scenario"] for row in thermal} == set(r.CASES["ice"]["enceladus"]),
              "missing separate thermal comparisons")


def verify_archive(output):
    # Compare data rather than low bits in the rendered table. Every scenario
    # name, source and observational outcome must match on every host.
    for name in ("early.csv", "orbit.csv", "ice.csv", "comparisons.csv"):
        saved = (ROOT / "docs" / "coupled-history" / name).read_text(encoding="utf-8")
        expected = list(csv.reader(io.StringIO(saved)))
        current = list(csv.reader(io.StringIO(output[name])))
        r.require(len(current) == len(expected), f"stale {name}")
        for i, (a, b) in enumerate(zip(current, expected)):
            r.require(len(a) == len(b), f"{name} column count")
            for j, (x, y) in enumerate(zip(a, b)):
                if x == y:
                    continue
                try:
                    close = math.isclose(float(x), float(y), rel_tol=1e-7, abs_tol=1e-12)
                except ValueError:
                    close = False
                r.require(close, f"stale {name} row {i+1} col {j+1}")


if __name__ == "__main__":
    verify_protocol()
    a, b = map(Path, sys.argv[1:])
    duplicate = subprocess.run([sys.executable, "-B", TOOLS / "report.py", a, b, "--out", TOOLS],
                               capture_output=True)
    r.require(duplicate.returncode == 2 and b"Choose a new report directory" in duplicate.stderr
              and str(TOOLS).encode() not in duplicate.stderr, "reused report directory")
    # The per-mode CTests run the two native --verify checks.
    first = r.reproduce(a, b, verify=False)
    r.require(r.reproduce(a, b, verify=False) == first, "repeat run differs")
    verify_results(first)
    verify_archive(first)
    print("Both SDK builds agree on all three datasets, transfers, comparisons and archived data.")
