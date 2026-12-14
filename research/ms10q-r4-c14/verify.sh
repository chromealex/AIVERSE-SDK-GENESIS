#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r4-c14
export PYTHONDONTWRITEBYTECODE=1
python3.11 -B "$d/test.py"
python3.11 -B "$d/compare.py" --baseline | cmp - "$d/initial.json"
python3.11 -B "$d/schedule.py" | cmp - "$d/schedule.json"
python3.11 -B "$d/contract.py"
rc=0
result=$(python3.11 -B "$d/owner.py" f95931b2de879e71b462c0718fb3d484288db756) || rc=$?
test "$rc" -eq 1
printf '%s\n' "$result" | cmp - "$d/pending.json"
if [ "${1:-}" = live ]; then
    python3.11 -B "$d/stage.py" --contacts | cmp - "$d/contact.json"
    python3.11 -B "$d/stage.py" | cmp - "$d/probe.json"
fi
