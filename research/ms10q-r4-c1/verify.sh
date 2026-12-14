#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/../.."
h=research/ms10q-r4-c1
export PYTHONDONTWRITEBYTECODE=1
test -z "${PYTHONOPTIMIZE:-}"
mkdir -p "${BUILD_ROOT:?}"
d=$(mktemp -d "$BUILD_ROOT/tree.XXXXXXXX")
export PYTHONPATH="$d" TMPDIR="$d"
python3 -B "${AIVERSE_ROOT:?}/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" --rev c5e0fffd57dd87bfadba64f05ce50342fc02ab11 --target native >/dev/null
git archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e morphospace |tar -xf - -C "$d"
mkdir -p "$d/morphospace/r4"
git show b8dfa9c59e340b9f83cf07418d48de37f3808f03:morphospace/r4/__init__.py > "$d/morphospace/r4/__init__.py"
git show 4afe84fc36a34ee0c7b4b9b8e7b490768a1e16b5:morphospace/r4/extract.py > "$d/morphospace/r4/extract.py"
cp morphospace/r4/tree.py "$d/morphospace/r4/"
git show 560a38d228cf65481e418e44923d958e4eee1633:morphospace/r4/refine.py > "$d/morphospace/r4/refine.py"
for seed in 1 97;do
    PYTHONHASHSEED=$seed python3 -B "$h/check.py" > "$d/$seed.csv"
    PYTHONHASHSEED=$seed python3 -B "$h/integration.py" > "$d/join$seed.csv"
done
cmp -s "$d/1.csv" "$d/97.csv"
cat "$d/1.csv"
cmp -s "$d/join1.csv" "$d/join97.csv"
cat "$d/join1.csv"
cmp -s "$d/1.csv" "$h/controls.csv"
cmp -s "$d/join1.csv" "$h/integration.csv"
echo "Replay matched, including refusals"
