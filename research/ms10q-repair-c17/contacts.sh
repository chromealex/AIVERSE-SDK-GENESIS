#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-repair-c17
export PYTHONDONTWRITEBYTECODE=1
root=$(python3 -B "$d/stage.py" "12=$1")
export PYTHONPATH="$BUILD_ROOT/$root"
test -n "$root"
cd "$BUILD_ROOT/$root"
# Owner fixtures and helper are read from immutable commits by the parent.
python3 -B "$OLDPWD/$d/contact.py" "$OLDPWD" "$1"
