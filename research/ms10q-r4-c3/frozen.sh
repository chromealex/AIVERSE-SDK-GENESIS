#!/bin/sh
set -eu
: "${BUILD_ROOT:?}" "${PY312:?}" "${MORPH_NATIVE:?}"
d=research/ms10q-r4-c3
f=research/ms10q-r4-c23
rev=35cca8e9a265993a49dbd00c06dfd8561cc1a9f1
git cat-file -e "$rev:$f/FREEZE.md"
tmp=$(mktemp -d "$BUILD_ROOT/frozen.XXXXXXXX")
mkdir "$tmp/owner"
git archive "$rev" "$f" morphospace/r4/__init__.py | tar xf - -C "$tmp/owner"
export PYTHONDONTWRITEBYTECODE=1
export GIT_DIR=$(git rev-parse --absolute-git-dir)
(cd "$tmp/owner" && BUILD_ROOT="$tmp" "$PY312" -B "$f/stage.py")
git show 97e4e488cb4ec875c3d638a691251e3610cac67a:research/ms10q-r4-c5/check.py > "$tmp/r4/fixture5.py"
export PYTHONPATH="$tmp/r4:$tmp/r4/tests:$tmp/r4/research/ms10q-package:$tmp/owner/$f"
case ${1:-frozen} in
    frozen|analytic|r4|bicone) "$PY312" -B "$d/test.py" "${1:-frozen}" ;;
    *) exit 2 ;;
esac
