"""S5 parity, physical cross-check, adverse inputs and portable archive replay."""
import csv
import hashlib
import io
import math
from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools" / "reproduce" / "kerr"
sys.path.insert(0, str(TOOLS))
import report as k


def check_limit(inner):
    # Independent leading term from the extremal null critical curve in
    # (lambda, eta). x=4-u² removes the endpoint radical. See docs/kerr.md.
    def flux(n):
        du = math.sqrt(3) / n
        total = 0.
        for i in range(n):
            u = (i + .5) * du
            x = 4 - u*u
            total += 2 * u*u * (x-1)**3 * x**1.5
        return 5.670374419e-8 * k.P["cmb_k"]**4 / math.pi * inner["dt_dtau"]**2 * total * du

    expected = flux(2048)
    k.require(math.isclose(expected, flux(1024), rel_tol=1e-9), "extremal integral convergence")
    k.require(math.isclose(expected, inner["incident_w_m2"], rel_tol=1e-3),
              "near-horizon flux scaling")


def reject(raw):
    try:
        k.parse(raw)
    except ValueError:
        return
    raise AssertionError("corrupted Kerr output accepted")


def check_data(output):
    raw = output["scan.csv"]
    rows = k.parse(raw)
    comparisons, inner, ship = k.controls(rows)
    check_limit(inner)
    k.require(len(rows) == 5616 and len(comparisons.splitlines()) == 10, "sample counts")
    k.require(inner["dt_dtau"] > 60000 and 1 < ship["dt_dtau"] < 2, "clock controls")
    k.require(inner["stable"] and not inner["tide_safe"] and not k.screen(inner), "Miller tides")
    k.require(any(k.screen(r) for r in rows) and not any(k.screen(r) for r in rows if r["kind"] == "isco"),
              "strict stability and spectral bracket")
    lines = raw.splitlines()
    reject("\n".join(lines[:-1]))
    reject(raw + lines[1])
    for key, value in (("spin_deficit", "nan"), ("kind", "near"), ("dt_dtau", "0"),
                       ("tide_safe", "1"), ("uv_w_m2", "99999"), ("period_far_s", "99")):
        data = lines[1].split(",")
        data[k.FIELDS.index(key)] = value
        reject("\n".join([lines[0], ",".join(data), *lines[2:]]))


def check_archive(output):
    # Allow cross-platform libm roundoff. Modes on the same host must match exactly.
    for name in ("scan.csv", "comparisons.csv"):
        saved = (ROOT / "docs" / "kerr" / name).read_text(encoding="utf-8")
        a, b = [list(csv.reader(io.StringIO(s))) for s in (saved, output[name])]
        k.require(len(a) == len(b), f"stale {name}")
        for i, (x, y) in enumerate(zip(a, b)):
            k.require(len(x) == len(y), f"width in {name}")
            for j, (u, v) in enumerate(zip(x, y)):
                if u != v:
                    k.require(math.isclose(float(u), float(v), rel_tol=1e-7, abs_tol=1e-17),
                              f"{name} row {i+1} col {j+1}")


if __name__ == "__main__":
    raw_protocol = (TOOLS / "protocol.json").read_text(encoding="utf-8")
    k.require(hashlib.sha256(raw_protocol.encode()).hexdigest() ==
              "160548e4e415b933b9d92505214b64139ca67893b67c0ea607468c362aac377b", "S5 inputs")
    a, b = map(Path, sys.argv[1:])
    duplicate = subprocess.run([sys.executable, "-B", TOOLS / "report.py", a, b, "--out", TOOLS],
                               capture_output=True)
    k.require(duplicate.returncode == 2 and b"Choose a new report directory" in duplicate.stderr
              and str(TOOLS).encode() not in duplicate.stderr, "unsafe report path")
    for binary in (a, b):
        bad = subprocess.run([binary, "--unknown"], capture_output=True)
        k.require(bad.returncode == 2 and not bad.stdout, "unknown option accepted")
    output = k.reproduce(a, b, verify=False)
    k.require(output == k.reproduce(a, b, verify=False), "repeated scan differs")
    check_data(output)
    check_archive(output)
    print("Both numeric modes agree on the grid, clocks, tides, exposure and archived comparisons.")
