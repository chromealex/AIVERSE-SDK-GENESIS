"""Compare S23 locking excess with the S22 Enceladus requirements.

Usage: python3 -B summary.py <locking.csv> <S22 folder> <output coverage.csv>
"""
import csv
import sys
from pathlib import Path


def rows(path):
    return list(csv.DictReader(Path(path).read_text(encoding="utf-8").splitlines()))


def requirements(folder):
    folder = Path(folder)
    need = lambda r: float(r["ice_gw"]) + float(r["rock_gw"]) + max(0., float(r["missing_gw"]))
    interior = [r for r in rows(folder / "interior.csv")
                if r["body"] == "enceladus" and r["valid"] == "1" and float(r["screen_nu"]) == 1]
    rigid = [need(r) for r in interior if float(r["rock_mu"]) == 0]
    closed = [need(r) for r in interior if float(r["rock_mu"]) > 0 and float(r["missing_gw"]) <= 0]
    ceiling = [float(r["need_gw"]) for r in rows(folder / "ceiling.csv")
               if r["body"] == "enceladus" and float(r["missing_gw"]) <= 0]
    return {"rigid": rigid, "rock_closed": closed, "rock_ceiling": ceiling}


def coverage(locking, folder, out):
    req = requirements(folder)
    lines = ["migration,split,excess_gw," + ",".join(f"{k}_covered,{k}_cases" for k in req)]
    for r in rows(locking):
        excess = float(r["excess_gw"])
        cells = [f"{sum(x <= excess for x in v)},{len(v)}" for v in req.values()]
        lines.append(f"{r['migration']},{r['split']},{excess:.6g}," + ",".join(cells))
    Path(out).write_text("\n".join(lines) + "\n", encoding="utf-8")


if __name__ == "__main__":
    coverage(*sys.argv[1:4])
