#!/bin/sh
set -eu
d=research/ms10q-r42-c12
out=$(mktemp -d "${BUILD_ROOT:?}/control.XXXXXXXX")
m=$out/morphospace/r4
mkdir -p "$m"
git show 8558f9816f8e20aeef382d0cc75a3305467a0c5e:morphospace/sections.py > "$out/morphospace/sections.py"
git show 7abcc3ba93534bb20768c7809ca859dbc6ba7fed:morphospace/r4/field.py > "$m/field.py"
git show c32e170928d0958d89f301014850a8e201a5ffe8:morphospace/r4/union.py > "$m/union.py"
git show 34d7d4ffd438eae62f904fa209878eb396064c9b:morphospace/r4/contacts.py > "$m/old.py"
git show 2fd36ebd271af55367b927db0d2042a9772b99e2:research/ms10q-r42-c25/proof.py > "$out/proof.py"
cp morphospace/r4/contacts.py "$m/"
cp "$d/tests.py" "$out/"
cd "$out"
export PYTHONPATH=$out
for s in 1 2;do PYTHONHASHSEED=$s python3 -B tests.py > "$s.txt";done
cmp 1.txt 2.txt
cat 1.txt
