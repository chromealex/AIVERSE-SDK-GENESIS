#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${BUILD_ROOT:?external build directory}" "${BUILD_VOLUME:?external build volume}"
export CORE20_NATIVE="${CORE20_NATIVE:-$BUILD_ROOT/native}"
d="$BUILD_ROOT/owner-checks"
mkdir -p "$d"
for f in audit.py ci.sh guard.py m19.sha256 nightly.json run.py stand.py suite.py tests.py; do
    git show "2aa063f:research/core20-regression/$f" > "$d/$f"
done
git show "088d406:research/core20-performance/run.py" > "$d/workers.py"
sh "$d/ci.sh" fixtures
sh "$d/ci.sh" quick --build > "$d/quick.json" || { cat "$d/quick.json";exit 1; }
sh "$d/ci.sh" nightly > "$d/nightly-status.json" || { cat "$d/nightly-status.json";exit 1; }
for n in 1 2;do python3 -B "$d/workers.py" --mode 0 --workers "$n" --capacity 8 > "$d/workers$n.json";done
python3 -B - "$d" <<'PY'
from pathlib import Path
import json,sys
d=Path(sys.argv[1])
for status in ("quick","nightly-status"):
    r=json.loads((d/(status+".json")).read_text())
    assert r["status"]=="ok"
    print(status,len(r["cases"]),sum(q["windows"] for q in r["cases"]),"windows per mode")
a,b=[json.loads((d/("workers"+str(i)+".json")).read_text()) for i in (1,2)]
assert a["sha256"]==b["sha256"]
print("workers",a["windows"],a["sha256"],round(a["wall_s"],4),round(b["wall_s"],4))
PY
