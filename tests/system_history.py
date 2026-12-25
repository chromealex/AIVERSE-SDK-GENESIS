"""Cross-mode data checks. Observational misses are part of the output."""
import csv
import hashlib
import io
import math
from pathlib import Path
import sys
import subprocess

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / "tools" / "reproduce" / "history"
sys.path.insert(0, str(TOOLS))
import report as r


def rejects(kind, text):
    try:
        r.parse(kind, text)
    except ValueError:
        return
    raise AssertionError(f"accepted invalid {kind} history")


def tamper(kind, data, field, value):
    table = list(csv.reader(io.StringIO(data)))
    table[1][table[0].index(field)] = value
    rejects(kind, "\n".join(",".join(row) for row in table))


def verify_protocol():
    # Keep the observations fixed while changing a model. New criteria require a new protocol.
    raw = (TOOLS / "protocol.json").read_text(encoding="utf-8")
    r.require(hashlib.sha256(raw.encode()).hexdigest() ==
              "05077ba3905dd3967216471b00e3287df5bdb50b058c7fc24c7f5b8b0a618b8c", "protocol v1 changed")
    specs = {e["body"]: e for e in r.PROTOCOL["screens"]}
    r.require({b for bodies in r.WORLDS.values() for b in bodies} == specs.keys(), "missing screen")
    for x, verdict in [(18.99, "below"), (19, "within"), (39, "within"), (39.01, "above")]:
        r.require(r.compare(x, specs["europa"]) == verdict, "inclusive regional interval")
    r.require(r.compare(0, specs["venus"]) == "depleted", "dry Venus")
    r.require(r.compare(1e-8, specs["venus"]) == "positive", "trace Venus")
    r.require(r.compare(11, specs["mars"]) == "at least", "Mars inventory floor")
    layer = r.quantity({"radius_m": 2, "water_kg": 16000*math.pi}, "water_gel_m")
    r.require(math.isclose(layer, 1), "equivalent depth conversion")


def verify_results(output):
    for kind in r.WORLDS:
        data = output[kind + ".csv"]
        lines = data.splitlines()
        rejects(kind, "\n".join(lines[:-1]))
        rejects(kind, "\n".join(lines[:2] + lines[1:]))
        tamper(kind, data, "age_myr", "nan")
    tamper("solar", output["solar.csv"], "water_kg", "0")
    tamper("ice", output["ice.csv"], "ice_km", "1e10")
    table = list(csv.DictReader(io.StringIO(output["comparisons.csv"])))
    for spec in r.PROTOCOL["screens"] + r.PROTOCOL["context"]:
        body = spec["body"]
        kind = next(k for k in r.WORLDS if body in r.WORLDS[k])
        rows = [row for row in table if row["body"] == body and row["field"] == spec["field"]]
        r.require([row["scenario"] for row in rows] == list(r.SCENARIOS[kind]), "scenario selection")
        for row in rows:
            r.require((row["series"] == "follow-up") == (row["scenario"] in r.EXTRA), "wrong series")
            r.require((row["result"] == "context") == ("reference" in spec), "context scored")
            r.require(row["source"] == spec["source"] and row["unit"] == spec["unit"], "provenance")
    r.require(len(table) == 75, "expected 42 comparisons and 33 context rows")
    primary = [row for row in table if row["series"] == "original" and row["result"] != "context"]
    r.require(len(primary) == 30, "original 30 comparisons missing")


def verify_archive(output):
    # Compare data rather than compiler-specific low bits in the rendered table.
    # Mission screens must keep the same outcomes across supported hosts.
    for name in ("solar.csv", "ice.csv", "comparisons.csv"):
        saved = (ROOT / "docs" / "system-history" / name).read_text(encoding="utf-8")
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
    first = r.reproduce(a, b)
    r.require(r.reproduce(a, b) == first, "repeat run differs")
    verify_results(first)
    verify_archive(first)
    print("Solar System histories match in both modes. Physical, protocol and reporting checks passed.")
