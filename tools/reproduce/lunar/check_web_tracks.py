"""Check the real packed route data with the WebGround contact grid.

Run from the SDK with AIVERSE_ROOT and BUILD_ROOT set:
    python3 tools/reproduce/lunar/check_web_tracks.py
"""
# GPU-TWIN: exempt — deterministic regression test driver.
import json
import os
from pathlib import Path
import subprocess
import tempfile

from web_stage import HERE, SDK, ENGINE, route_pack


def main():
    dataset = json.loads((SDK / "docs/lunar/sites.json").read_text())
    payload, targets, _ = route_pack(dataset["tracks"])
    locations = "".join(f"{key} {s['lat']} {s['lon']}\n" for key, s in targets.items())
    locations += "approach 0.67416 23.47314\ncontrol 34 32\n"
    locations += "eva 34 32\n"
    for site in dataset["objects"]:
        if site["id"] in ("A11_PSE","Luna17","Luna21","Lunokhod1","Lunokhod2","Yutu1","ChangE3"):
            locations += f"{site['id']} {site['lat']} {site['lon']}\n"
    with tempfile.TemporaryDirectory(dir=os.environ["BUILD_ROOT"]) as temp:
        (Path(temp) / "tracks.bin").write_bytes(payload)
        runner = Path(temp) / "check_web_tracks"
        compile_result = subprocess.run(
            [os.environ.get("CXX", "c++"), "-std=c++20", "-O2", "-I", str(ENGINE),
             "check_web_tracks.cpp", str(ENGINE / "engine/game/gen/GenNoise.cpp"), "-o", str(runner)], cwd=HERE, capture_output=True)
        if compile_result.returncode:
            raise SystemExit("Cannot build track regression. Check CXX and AIVERSE_ROOT.")
        result = subprocess.run([str(runner)], input=locations, cwd=temp, text=True)
        if result.returncode:
            raise SystemExit("Track regression failed")


if __name__ == "__main__":
    main()
