"""Verify the frozen S6 grid, path budgets, limits and archive in both builds."""
import csv
import hashlib
import io
import math
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools" / "reproduce" / "absorption"
sys.path.insert(0, str(TOOLS))
import report as s


def reject(raw):
    try:
        s.parse(raw)
    except ValueError:
        return
    raise AssertionError("corrupted absorption output accepted")


def check_data(output):
    raw = output["scan.csv"]
    rows = s.parse(raw)
    s.require(len(rows) == 1800, "resolution or sample count")
    for src in s.SOURCES:
        def band(col, name="par", d=0):
            return rows[s.FINE, src, col, d, name]

        # No O2 data in this band. Do not equate missing data to zero illumination.
        mixed = band("mixed")
        ozone = band("ozone300")
        s.require(mixed["surface_w_m2"] == mixed["passed_w_m2"] == 0
                  and mixed["unresolved_air_w_m2"] > 0
                  and mixed["surface_upper_w_m2"] == ozone["surface_w_m2"]
                  and mixed["passed_upper_w_m2"] == ozone["passed_w_m2"], "incomplete gas opacity")
        for key in ("uvb", "uva", "par"):
            x, y, z = [band(c, key) for c in ("bare", "ozone30", "ozone300")]
            s.require(x["surface_w_m2"] > y["surface_w_m2"] > z["surface_w_m2"] > 0
                      and z["unresolved_air_w_m2"] == 0, "ozone column response")
        s.require(band("ozone300", "uvc")["unresolved_air_w_m2"] > 0, "partial UVC coverage")
        counts = [band("bare", d=z)["passed_photons_m2_s"] for z in s.DEPTHS]
        s.require(band("bare")["incoming_photons_m2_s"] > counts[0]
                  and all(a > b for a, b in zip(counts, counts[1:])), "refraction or absorption")
    lines = raw.splitlines()
    reject("\n".join(lines[:-1]))
    reject(raw + lines[1])
    for key, value in (("depth_m", "2"), ("incoming_w_m2", "nan"), ("column", "unexpected"),
                       ("gas_w_m2", "1"), ("passed_upper_w_m2", "0")):
        data = lines[1].split(",")
        data[lines[0].split(",").index(key)] = value
        reject("\n".join([lines[0], ",".join(data), *lines[2:]]))


def check_archive(output):
    # Compare all observations across platforms. Near-ties can change which
    # field and depth attain the maximum, so use the change and outcome.
    for name in ("scan.csv", "convergence.csv"):
        saved = (ROOT / "docs" / "absorption" / name).read_text(encoding="utf-8")
        a, b = [list(csv.reader(io.StringIO(text))) for text in (saved, output[name])]
        s.require(len(a) == len(b), f"stale {name}")
        for i, (x, y) in enumerate(zip(a, b)):
            s.require(len(x) == len(y), f"width in {name}")
            for j, (u, v) in enumerate(zip(x, y)):
                if u == v or (name == "convergence.csv" and j >= 7 and i):
                    continue
                s.require(math.isclose(float(u), float(v), rel_tol=1e-7, abs_tol=1e-12),
                          f"{name} row {i+1} col {j+1}")


if __name__ == "__main__":
    for relative, expected in (
        ("tools/reproduce/absorption/protocol.json", "bb2300c9d0f6452d34f58d7acc3cc3967ed7f3a7ed16c5866157f89fa3cc0b90"),
        ("docs/kerr/scan.csv", "1d8f578a3a43262437933f5cb83b9e6899679fb2294462ae7b2f6cbed9d9c5fa"),
    ):
        raw = (ROOT / relative).read_text(encoding="utf-8")
        s.require(hashlib.sha256(raw.encode()).hexdigest() == expected, "inputs changed")
    a, b = map(Path, sys.argv[1:])
    duplicate = subprocess.run([sys.executable, "-B", TOOLS / "report.py", a, b, "--out", TOOLS],
                               capture_output=True)
    s.require(duplicate.returncode == 2 and b"Choose a new report directory" in duplicate.stderr
              and str(TOOLS).encode() not in duplicate.stderr, "unsafe report path")
    for binary in (a, b):
        bad = subprocess.run([binary, "--unknown"], capture_output=True)
        s.require(bad.returncode == 2 and not bad.stdout, "unknown option accepted")
    output = s.reproduce(a, b, verify=False)
    check_data(output)
    check_archive(output)
    print("Both numeric modes agree on gas absorption, water transfer and unresolved power.")
