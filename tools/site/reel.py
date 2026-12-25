"""The videos of the film about the Universe for phones, from the pictures of tools/site/reel.js.

    python3 tools/site/reel.py PICTURES examples/site/universe-reel [CRF]

H.264, which every phone plays, with a whole picture every half a second, so that the film can be wound. reel.json: how many pictures a second and where each part lies (tests/cosmos.js holds it against the film).
"""
import json
import subprocess
import sys
from pathlib import Path

source, out, crf = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3] if len(sys.argv) > 3 else "25"
out.mkdir(parents=True, exist_ok=True)
told = {}
for shape in ("tall", "wide"):
    if not (source / shape / "told.json").exists():
        continue
    q = json.loads((source / shape / "told.json").read_text())
    want, have = sum(p["count"] for p in q["parts"]), len(list((source / shape).glob("*.jpg")))
    if want != have:
        sys.exit(f"{shape}: {have} pictures, wanted {want}")
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-framerate", str(q["fps"]), "-i", str(source / shape / "%05d.jpg"), "-vf", "scale=in_range=full:out_range=tv:in_color_matrix=bt601:out_color_matrix=bt709,format=yuv420p",
                    "-c:v", "libx264", "-preset", "slow", "-crf", crf, "-profile:v", "high", "-g", str(q["fps"] // 2), "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709", "-color_range", "tv",
                    "-movflags", "+faststart", str(out / f"{shape}.mp4")], check=True)
    told[shape] = q
    print(shape, have, "pictures", (out / f"{shape}.mp4").stat().st_size // 1024, "KB")
(out / "reel.json").write_text(json.dumps(told) + "\n")
