#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-relative-c17
python3 -B "$d/compare.py"
case ${1:-evidence} in
  evidence) python3 -B "$d/modes.py" "$d/mid.jsonl" ; exit ;;
  live) ;;
  *) exit 2 ;;
esac
: "${BUILD_ROOT:?external build with both package drivers}"
unset MORPH_NATIVE
root="$BUILD_ROOT/$(sh "$d/stage.sh")"
sh "$d/native.sh" "$root"
cp "$d/mid2.py" "$root/"
export PYTHONPATH="$root:$root/tests:$root/research/ms10q-package:$root/research/ms10q-events-package"
(
    cd "$root"
    python3 -B research/ms10q-events-package/audit2.py . >audit.json
)
cmp "$root/audit.json" "$d/audit.json"
gzip -dc "$root/audit.jsonl.gz" >"$root/plain"
gzip -dc "$d/audit.jsonl.gz" | cmp - "$root/plain"
rc=0
(cd "$root";python3 -B mid2.py mid.jsonl) || rc=$?
cmp "$root/mid.jsonl" "$d/mid.jsonl"
python3 -B "$d/modes.py" "$root/mid.jsonl"
cp "$d/repeat.py" "$root/"
(cd "$root";python3 -B repeat.py) | cmp - "$d/repeat.json"
exit "$rc"
