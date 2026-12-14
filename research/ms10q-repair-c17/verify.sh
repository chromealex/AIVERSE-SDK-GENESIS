#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-repair-c17
e=research/ms10q-events-package
f=research/ms10q-fix-package
export PYTHONPATH="$PWD:$PWD/tests:$PWD/research/ms10q-package:$PWD/$e"
export PYTHONDONTWRITEBYTECODE=1
python3 -B "$d/stage.py"
cmp "$e/audit.jsonl.gz" "$d/audit.jsonl.gz"
case ${1:-evidence} in
  evidence)
    git show 63f99a5a:research/ms10q-repair-c13/review.py | python3 -B - "$(git rev-parse HEAD)" "$d"
    exit ;;
  live) ;;
  *) exit 2 ;;
esac
: "${BUILD_ROOT:?external directory required}" "${AIVERSE_ROOT:?pinned engine}"
n="$BUILD_ROOT/native"
unset MORPH_NATIVE
tmp=$(mktemp -d "$BUILD_ROOT/r1.XXXXXXXX")
rc=0
sh research/morphospace10-integration/build.sh || rc=$?
case $rc in 0|8) ;; *) exit "$rc" ;; esac
for mode in 0 1;do
    cmp "$n/q1-references-$mode.jsonl" "$d/references-$mode.jsonl"
done
python3 -B "$f/compare.py" "$n"
python3 -B research/morphospace10-integration/wire.py
python3 -B research/morphospace10-integration/transition_check.py "$tmp/grid.csv"
cmp "$tmp/grid.csv" research/morphospace10-integration/results/grid.csv
python3 -B "$e/audit.py" "$tmp" >"$tmp/audit.json" || rc=1
cmp "$d/audit.json" "$tmp/audit.json"
gzip -dc "$tmp/audit.jsonl.gz" >"$tmp/raw"
gzip -dc "$d/audit.jsonl.gz" | cmp - "$tmp/raw"
python3 -B "$d/mid.py" "$tmp/mid.jsonl" || rc=1
cmp "$d/mid.jsonl" "$tmp/mid.jsonl"
python3 -B "$d/guard.py" | cmp - "$d/guard.json"
python3 -B "$f/platform_check.py" "$n/q1-references-0.jsonl" | cmp - "$d/platform.json"
exit "$rc"
