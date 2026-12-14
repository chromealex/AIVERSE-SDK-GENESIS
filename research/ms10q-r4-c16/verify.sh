#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${BUILD_ROOT:?external directory required}"
mkdir -p "$BUILD_ROOT"
out=$(mktemp -d "$BUILD_ROOT/c16.XXXXXX")
export PYTHONDONTWRITEBYTECODE=1 PYTHONPATH="$out"
mkdir -p "$out/morphospace/r4"
touch "$out/morphospace/__init__.py"
for name in mesh q1; do
    git show "8558f9816f8e20aeef382d0cc75a3305467a0c5e:morphospace/$name.py" > "$out/morphospace/$name.py"
done
stage() {
    git show "$1:morphospace/r4/$2.py" > "$out/morphospace/r4/$2.py"
}
stage b8dfa9c59e340b9f83cf07418d48de37f3808f03 __init__
stage 1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0 tree
stage 6c0457ca780a09e3365e726ee78cb617ee7deb6c refine
stage 436dc3ebfc9650dcc4a3029a13793a75d969795f budget
python3 -B test.py > "$out/result.json"
cmp synthetic.json "$out/result.json"
cat "$out/result.json"
