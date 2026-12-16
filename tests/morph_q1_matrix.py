"""Measure C++ exports on the Q1 reference vectors. Partial diagnostics only."""
import argparse
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from hashlib import sha256
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import morphospace_geometry as geometry
import morphospace_smooth as smooth
from morphospace_replay import SEEDS

ROOT = Path(__file__).resolve().parents[1]
REFERENCES = ROOT / "morphospace" / "references"
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "research" / "ms10q-package"))
from gates import CAPS  # Same roster and triangle budgets as packaged q1_references.


def inspect_export(row, parts, dump, data, check_smooth):
    """C++ dumps per-face owner indices before material grouping in the GLB."""
    owners = dump["owners"]
    if not parts or any(type(i) is not int or not 0 <= i < len(parts) for i in owners):
        raise ValueError("invalid owner")
    used = set(owners)
    missing = [part["id"] for i, part in enumerate(parts) if i not in used]
    row.update(missing=missing, labelled=len(owners), sha256=sha256(data).hexdigest())
    decoded = geometry.decoded(data)
    count = len(decoded["faces"])
    issues = row["issues"]
    row.update(triangles=count)
    if not count or count != len(owners) or count != len(dump["faces"]):
        issues.append("face_count")
    if missing:
        issues.append("missing_parts")
    if count > row["cap"]:
        issues.append("over_budget")
    if check_smooth:
        stats = smooth.measure(decoded["positions"], decoded["normals"], decoded["faces"])
        row.update(above30=stats["above_30"], smoothErrors=stats["errors"])
        if not stats["ok"]:
            issues.append("smoothness")


def measure(task):
    binary, name, seed, directory, seconds, check_smooth = task
    ref = REFERENCES / (name + ".json")
    row = dict(reference=name, seed=seed, cap=CAPS[name], issues=[],
               profile="bake", smoothRequested=check_smooth, timeoutSeconds=seconds)
    # Do not inherit tuning, debug dumps or alternate mesher paths from the shell.
    env = {k: v for k, v in os.environ.items() if not k.startswith("MORPH_")}
    env.update(MORPH_PROFILE="bake", MORPH_THREADS="2")
    stage = "plan"
    try:
        with tempfile.TemporaryDirectory(dir=directory) as tmp:
            glb = Path(tmp) / "model.glb"
            dump = Path(tmp) / "mesh.json"
            plan = subprocess.run([binary, "plan", ref, str(seed)], env=env, timeout=seconds,
                                  check=True, capture_output=True)
            parts = json.loads(plan.stdout)["parts"]
            row["parts"] = len(parts)
            stage = "export"
            env["MORPH_DUMP"] = str(dump)
            result = subprocess.run([binary, "export", ref, str(seed), "-", glb], env=env,
                                    timeout=seconds, check=True, capture_output=True)
            row["mesherIssues"] = result.stderr.count(b"mesher issue:")
            if row["mesherIssues"]:
                row["issues"].append("mesher")
            stage = "decode"
            inspect_export(row, parts, json.loads(dump.read_bytes()), glb.read_bytes(), check_smooth)
            row["status"] = "issues" if row["issues"] else "checked"
    except subprocess.TimeoutExpired:
        row.update(status="timeout", stage=stage)
    except subprocess.CalledProcessError as exc:
        row.update(status="rejected", stage=stage, code=exc.returncode)
    except (OSError, ValueError, TypeError, KeyError) as exc:
        row.update(status="error", stage=stage, error=type(exc).__name__)
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("morph", type=Path)
    parser.add_argument("--report", type=Path, required=True, help="new JSONL file under the build root")
    parser.add_argument("--jobs", type=int, default=1)
    parser.add_argument("--timeout", type=int, help="optional per-process seconds, counts as incomplete")
    parser.add_argument("--smooth", action="store_true", help="also measure smoothness on decoded triangles")
    args = parser.parse_args()
    if args.jobs < 1 or (args.timeout is not None and args.timeout < 1):
        parser.error("jobs and timeout must be positive")
    if not args.morph.is_file() or not os.access(args.morph, os.X_OK):
        parser.error("expected a built morph executable")
    if {p.stem for p in REFERENCES.glob("*.json")} != set(CAPS) or len(CAPS) != 14:
        parser.error("unexpected reference roster")
    tasks = [(args.morph.resolve(), name, seed, args.report.parent, args.timeout, args.smooth)
             for seed in SEEDS for name in sorted(CAPS)]
    counts = Counter()
    try:
        output = args.report.open("x", encoding="utf-8")
    except OSError:
        parser.error("cannot create report, choose a new file in a writable build directory")
    with output as report, ProcessPoolExecutor(args.jobs) as pool:
        for row in pool.map(measure, tasks):
            counts[row["status"]] += 1
            print(json.dumps(row, sort_keys=True), file=report, flush=True)
    print("C++ export diagnostics", dict(counts))
    return 0 if counts["checked"] == 28 else 1


if __name__ == "__main__":
    sys.exit(main())
