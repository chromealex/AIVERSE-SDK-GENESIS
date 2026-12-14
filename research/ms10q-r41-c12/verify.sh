#!/bin/sh
set -eu
d=research/ms10q-r41-c12
root=$(mktemp -d "${BUILD_ROOT:?}/contacts.XXXXXXXX")
m=$root/morphospace/r4
mkdir -p "$m"
git show 8558f981:morphospace/sections.py > "$root/morphospace/sections.py"
git show fcdac53d723c1ec0340b3f839fb73b215d23ad04:morphospace/r4/contacts.py > "$root/old.py"
git show faf202f1617e9cdbff60a20873ebebb574fce68f:morphospace/r4/union.py > "$m/union.py"
for file in proof controls; do
  git show 27cd1c1801bdb2437ca95818cca703b05f906601:research/ms10q-r41-c25/$file.py > "$root/$file.py"
done
cp morphospace/r4/contacts.py "$m/"
cp "$d/tests.py" "$root/"
export PYTHONPATH="$root"
for c6 in c4d85e082c7330b2c6a12dafb2de27aa9dd0a215 7fe30d6477a5b68bef4d27c850233fb3185c14a6; do
  git show "$c6:morphospace/r4/field.py" > "$m/field.py"
  (cd "$root"
   python3.11 -B controls.py
   for seed in 1 2; do PYTHONHASHSEED=$seed python3.11 -B tests.py > "$seed.txt"; done
   cmp 1.txt 2.txt
   cat 1.txt)
done
