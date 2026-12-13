#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/core20-integration
export PYTHONDONTWRITEBYTECODE=1
stage=inputs
trap 'if [ "$?" -ne 0 ]; then echo "Core20 verification failed at $stage" >&2; fi' EXIT
(cd "$d/results" && shasum -a 256 -c primary.sha256 && shasum -a 256 -c extras.sha256)
python3 -B "$d/inputs.py" 2>/dev/null
case "${1:-}" in
    --readback) exit ;;
    ""|--audit) ;;
    *) exit 2 ;;
esac
: "${BUILD_ROOT:?external build directory}" "${AIVERSE_ROOT:?pinned engine}"
n="${CORE20_NATIVE:-$BUILD_ROOT/native}"
if [ "${1:-}" != --audit ];then
    stage=build
    sh "$d/build.sh"
    stage=matrix
    python3 -B "$d/matrix.py" "$n" 2>/dev/null
    python3 -B "$d/plateau.py" "$n" --replay 2>/dev/null
else
    stage=readback
    python3 -B "$d/matrix.py" "$n" --readback 2>/dev/null
fi
stage=journal
cmp "$n/series.csv" "$d/results/series.csv"
cmp "$n/plateau.csv" "$d/results/plateau.csv"
cmp "$n/journal.jsonl.gz" "$d/results/journal.jsonl.gz"
stage=diagnostics
for m in 0 1;do
    "$n/boundaries_$m" >"$n/boundary$m.txt" 2>/dev/null
    python3 -B "$d/diagnostics.py" "$n/boundary$m.txt" 2>/dev/null
    "$n/core20_$m" 2>/dev/null
    sh "$d/run.sh" "$m" docs/core20/input.json > "$n/sample$m.jsonl" 2>/dev/null
    cmp "$n/sample$m.jsonl" "$d/results/sample.jsonl"
done
cmp "$n/boundary0.txt" "$n/boundary1.txt"
echo 'Verified core20/1 M19 replay, budgets, checkpoint, diagnostic and plateau.'
