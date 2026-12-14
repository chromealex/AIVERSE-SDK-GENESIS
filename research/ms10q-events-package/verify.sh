#!/bin/sh
# Evidence checks return zero for a faithful record of a failed experiment.
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-events-package
export PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="$PWD:$PWD/tests:$PWD/research/ms10q-package"
python3 -B research/ms10q-fix-package/pins.py
python3 -B "$d/schedule.py" | cmp - "$d/SCHEDULE.json"
python3 -B "$d/cross.py" | cmp - "$d/cross.json"
python3 -B "$d/verify.py"
case ${1:-evidence} in
  evidence) exit 0 ;;
  live) ;;
  *) exit 2 ;;
esac
: "${BUILD_ROOT:?external build}" "${AIVERSE_ROOT:?pinned engine}"
n="$BUILD_ROOT/native"
test -x "$n/morphospace_0" && test -x "$n/morphospace_1" || exit 2
unset MORPH_NATIVE
tmp=$(mktemp -d "$BUILD_ROOT/e1.XXXXXXXX")
python3 -B "$d/ties.py" | cmp - "$d/ties.json"
rc=0
python3 -B "$d/audit.py" "$tmp" > "$tmp/audit.json" || rc=$?
cmp "$tmp/audit.json" "$d/audit.json"
python3 -B - "$tmp" "$d" <<'PY'
import gzip,sys
def read(p):
    with gzip.open(p+"/audit.jsonl.gz") as f:
        return f.read()
if read(sys.argv[1])!=read(sys.argv[2]):
    raise SystemExit("different preflight trace")
PY
python3 -B "$d/mid.py" "$tmp/mid.jsonl" || rc=$?
cmp "$tmp/mid.jsonl" "$d/mid.jsonl"
exit "$rc"
