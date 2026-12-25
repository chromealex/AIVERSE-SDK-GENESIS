#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r2-c17
e=research/ms10q-relative-c17
python3 -B "$d/stage.py"
cmp "$e/audit.jsonl.gz" "$d/audit.jsonl.gz"
cmp "$d/references-0.jsonl" "$d/references-1.jsonl"
python3 -B "$e/modes.py" "$d/mid.jsonl"
case ${1:-evidence} in
  evidence) exit 0 ;;
  live) ;;
  *) exit 2 ;;
esac
: "${BUILD_ROOT:?external build}" "${AIVERSE_ROOT:?pinned engine}"
export BUILD_ROOT="$BUILD_ROOT/r2"
mkdir -p "$BUILD_ROOT"
unset MORPH_NATIVE
rc=0
sh research/morphospace10-integration/build.sh "-DPython3_EXECUTABLE=$(command -v python3)" || rc=$?
for mode in 0 1;do cmp "$d/references-$mode.jsonl" "$BUILD_ROOT/native/q1-references-$mode.jsonl";done
root="$BUILD_ROOT/$(sh "$d/candidate.sh")"
cp "$root/research/ms10q-events-package/SCHEDULE.json" "$root/"
export PYTHONPATH="$root:$root/tests:$root/research/ms10q-package:$root/research/ms10q-events-package"
(cd "$root";python3 -B audit2.py .)
cmp "$root/audit.jsonl.gz" "$d/audit.jsonl.gz"
(cd "$root";python3 -B mid2.py mid.jsonl) || rc=1
cmp "$root/mid.jsonl" "$d/mid.jsonl"
(cd "$root";python3 -B repeat.py) | cmp - "$d/repeat.json"
exit "$rc"
