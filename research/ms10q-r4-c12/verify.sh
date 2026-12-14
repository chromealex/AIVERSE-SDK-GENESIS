#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/ms10q-r4-c12
: "${BUILD_ROOT:?Set external BUILD_ROOT}"
mkdir -p "$BUILD_ROOT"
run=$(mktemp -d "$BUILD_ROOT/contact.XXXXXXXX")
export PYTHONPATH="$run" PYTHONDONTWRITEBYTECODE=1 GIT_NO_LAZY_FETCH=1
unset PYTHONOPTIMIZE
mkdir -p "$run/morphospace/r4"
touch "$run/morphospace/__init__.py"
git show 8558f9816f8e20aeef382d0cc75a3305467a0c5e:morphospace/sections.py > "$run/morphospace/sections.py"
git show c4d85e082c7330b2c6a12dafb2de27aa9dd0a215:morphospace/r4/field.py > "$run/morphospace/r4/field.py"
git show e07733912c66c909793f4c527ddfd26bccb855a4:morphospace/r4/union.py > "$run/morphospace/r4/union.py"
git show b8dfa9c59e340b9f83cf07418d48de37f3808f03:morphospace/r4/__init__.py > "$run/morphospace/r4/__init__.py"
for module in mesh q1;do
  git show "8558f9816f8e20aeef382d0cc75a3305467a0c5e:morphospace/$module.py" > "$run/morphospace/$module.py"
done
cp morphospace/r4/contacts.py "$run/morphospace/r4/"
for seed in 0 43; do
  PYTHONHASHSEED=$seed python3 -B "$d/tests.py" > "$run/$seed.txt"
done
cmp "$run/0.txt" "$run/43.txt"
cat "$run/0.txt"
