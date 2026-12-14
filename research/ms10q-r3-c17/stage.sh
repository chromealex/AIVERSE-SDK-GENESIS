#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
: "${BUILD_ROOT:?}"
base=8558f9816f8e20aeef382d0cc75a3305467a0c5e
s="$BUILD_ROOT/r3/source"
mkdir -p "$s"
git archive "$base" | tar -xf - -C "$s"
for pair in 5a4545e3daf7ec799ec77ccb68c60ed773f6dd81:junctions f162f57d6de21dde9f168fcf52994ac3613b83b8:mesh 3d19a5d6c139b8597d6057b1fe0454350c6e25cb:sections f19c61b1674adcfa1ba729e92cc75e85784edb59:protected_joins;do
    f=morphospace/${pair#*:}.py
    git show "${pair%:*}:$f" >"$s/$f"
done
test ! -e "$s/src/Core20Types.h"
git show c447e308:research/ms10q-r3-c4/FREEZE.md >/dev/null
git show c447e308:research/ms10q-r3-c4/morphospace_sections_s11.py >"$s/morphospace_sections_s11.py"
git show 641b3118:morphospace/events.py | cmp - "$s/morphospace/events.py"
for f in audit2.py mid2.py repeat.py; do cp "$s/research/ms10q-relative-c17/$f" "$s/"; done
cp "$s/research/ms10q-events-package/SCHEDULE.json" "$s/"
