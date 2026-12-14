#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-repair-c17
rev=$1
shift
root=$(python3 -B "$d/stage.py" "9=$rev" "$@")
p="$BUILD_ROOT/$root/research/ms10q-repair-c9"
mkdir -p "$p" "$BUILD_ROOT/$root/research/ms10q-events-package"
git show a6201108:research/ms10q-events-package/references.jsonl > "$BUILD_ROOT/$root/research/ms10q-events-package/references.jsonl"
git show "$rev:research/ms10q-repair-c9/check.py" > "$p/check.py"
exec python3 -B "$p/check.py"
