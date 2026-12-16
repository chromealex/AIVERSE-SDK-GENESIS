"""S7 input, endpoint, physical budgets, adverse input and archive checks."""
import hashlib
import math
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools" / "reproduce" / "production"
sys.path.insert(0, str(TOOLS))
import report as p


def reject(call, *args):
    try:
        call(*args)
    except ValueError:
        return
    raise AssertionError("corrupt input accepted")


def check_native(binary, light):
    data = p.encode(light)
    lines = data.splitlines()
    for bad in (data + lines[0], "\n".join(lines[:-1]), data.replace("solar", "missing", 1),
                "solar bare 0 1 0\n", "solar bare 0 -1 0\n", "solar bare 0 1 nan\n"):
        run = subprocess.run([binary, "--scan"], input=bad, capture_output=True, text=True)
        p.require(run.returncode and not run.stdout, "unsafe partial output")


def check_data(output, light):
    raw = output["scan.csv"]
    rows = p.parse(raw, light)
    counts = p.outcomes(rows)
    p.require(counts == {"total": 2400, "positive_food": 1680, "positive_oxygen": 0,
                         "positive_tie": 0, "zero": 720, "unresolved_lower": 480,
                         "positive_upper": 420, "zero_despite_food": 240}, "resource outcomes")
    for idx, row in rows.items():
        src, col, z, edge, n, f, mass, sink = idx
        # Independently integrate two half-day production intervals.
        carbon = 0.
        for illuminated in (True, f == 1):
            flux = light[src, col, z][edge == "upper"] / f if illuminated else 0
            linear = flux / 6.02214076e23 * 43200 * 12 * .25 / 10
            cap = .08 * 12 * n
            carbon += cap * math.tanh(linear / cap)
        p.require(p.close(carbon, row["gross_gc_m2_day"]), "light schedule")
        small = rows[src, col, z, edge, n, f, 10, sink]
        p.require(p.close(small["density_m2"], row["density_m2"] * (mass/10)**.8),
                  "mass scaling")
        unpaid = max(0, row["deficit_go2_m2"] - 5)
        p.require(p.close(8 + 365 * row["balance_go2_m2_day"] + unpaid,
                          row["end_go2_m2"] + row["vented_go2_m2"]), "annual balance")
    lines = raw.splitlines()
    reject(p.parse, "\n".join(lines[:-1]), light)
    for field in ("source", "photons_m2_s", "net_gc_m2_day", "food_gc_m2", "density_m2",
                  "balance_go2_m2_day", "end_go2_m2"):
        row = lines[1].split(",")
        row[p.FIELDS.index(field)] = "1234"
        reject(p.parse, "\n".join([lines[0], ",".join(row), *lines[2:]]), light)
    saved = (ROOT / "docs" / "production" / "scan.csv").read_text(encoding="utf-8")
    archive = p.parse(saved, light)
    for k in rows:
        for field in p.FIELDS[8:]:
            p.require(p.close(rows[k][field], archive[k][field]), "stale production archive")


if __name__ == "__main__":
    protocol = (TOOLS / "protocol.json").read_text(encoding="utf-8")
    p.require(hashlib.sha256(protocol.encode()).hexdigest() ==
              "97fca8b92608a393e3fdd1f9e3b7ef6ed2e95bc85d0221219bf6c967052c227c", "protocol changed")
    raw = p.ARCHIVE.read_text(encoding="utf-8")
    reject(p.read_light, raw + "\n")
    reject(p.read_light, raw.replace("passed_photons_m2_s", "missing", 1))
    light = p.read_light(raw)
    p.require(len(light) == 75 and sum(a < b for a, b in light.values()) == 30,
              "S6 endpoint coverage")
    a, b = map(Path, sys.argv[1:])
    duplicate = subprocess.run([sys.executable, "-B", TOOLS / "report.py", a, b, "--out", TOOLS],
                               capture_output=True)
    p.require(duplicate.returncode == 2 and b"Choose a new report directory" in duplicate.stderr
              and str(TOOLS).encode() not in duplicate.stderr, "unsafe report path")
    for binary in (a, b):
        check_native(binary, light)
    check_data(p.reproduce(a, b, verify=False), light)
    print("Both SDK builds agree on S6 endpoints, production and maintenance ceilings.")
