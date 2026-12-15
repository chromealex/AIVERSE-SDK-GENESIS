"""Markdown table of genesis_wild frame reports (src/FrameReport.h).

    table.py report.json...
"""
import json
import pathlib
import sys

ORDER = ["mobile", "low", "medium", "high", "ultra"]


def row(path):
    r = json.loads(pathlib.Path(path).read_text())
    cpu, iv, tri, dc = r["cpuMs"], r["intervalMs"], r["triangles"], r["drawCalls"]
    # A run with the governor off is labelled so (wild_tiers.sh GOVERNOR=0, Android runs of both kinds).
    label = r.get("tier", "?") + (" (governor off)" if r.get("governor", 1) == 0 else "")
    return r.get("tier", pathlib.Path(path).stem), [
        label,
        f'{cpu["p50"]:.1f} / {cpu["p95"]:.1f} / {cpu["max"]:.0f}',
        f'{iv["p50"]:.1f} / {iv["p95"]:.1f}',
        str(r["hitches"]),
        f'{tri["mean"] / 1000:.0f}k / {r.get("maxTriangles", 0) / 1000:.0f}k',
        f'{dc["mean"]:.0f}',
        f'{r["simUs"]["mean"]:.0f} / {r["collectUs"]["mean"]:.0f} / {r["submitUs"]["mean"]:.0f}',
        f'{r.get("bodiesResident", 0):.0f} ({r.get("bodyGpuMb", 0):.1f} MB)',
        f'{r.get("bodyReadMsMax", 0):.0f} / {r.get("bodyUploadMsMax", 0):.1f}',
        f'{r.get("rssMiBMax", 0):.0f}',
        f'{r.get("governorLevelMax", 0):.0f}',
    ]


def main(paths):
    rows = sorted((row(p) for p in paths), key=lambda x: (ORDER.index(x[0]) if x[0] in ORDER else 99, x[1][0]))
    head = ["tier", "CPU ms p50/p95/max", "interval ms p50/p95", "hitches", "triangles mean / cap", "draw calls",
            "sim / collect / submit us", "bodies (GPU)", "body read / upload ms max", "RSS MiB", "governor max"]
    print("| " + " | ".join(head) + " |")
    print("|" + "---|" * len(head))
    for _, r in rows:
        print("| " + " | ".join(r) + " |")


if __name__ == "__main__":
    main(sys.argv[1:])
