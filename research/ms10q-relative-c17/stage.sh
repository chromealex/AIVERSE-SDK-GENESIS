#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-relative-c17
rev=641b3118db33c9d6ef857d6044f8b5905276d420
root=$(mktemp -d "$BUILD_ROOT/e2.XXXXXXXX")
git archive "$rev" morphospace research/ms10q-events-package research/ms10q-relative-c25 tests research/ms10q-package | tar -xf - -C "$root"
cp "$d/relative_snapshot.py" "$root/morphospace/"
cp "$d/audit2.py" "$root/research/ms10q-events-package/"
cd "$root"
export PYTHONPATH="$root:$root/tests:$root/research/ms10q-package"
test -s research/ms10q-relative-c25/FREEZE.md
python3 -B research/ms10q-relative-c25/lock.py >lock.json
cmp lock.json research/ms10q-relative-c25/lock.json
printf '%s\n' "${root##*/}"
