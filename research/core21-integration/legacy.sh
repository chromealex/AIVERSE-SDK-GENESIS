#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/core20-integration
n="${CORE21_NATIVE:-$BUILD_ROOT/native}"
old="$BUILD_ROOT/control20"
mkdir -p "$old"
for name in core20_0 core20_1 boundaries_0 boundaries_1;do
    ln -sf "$n/$name" "$old/$name"
done
python3 -B "$d/matrix.py" "$old"
python3 -B "$d/plateau.py" "$old" --replay
CORE20_NATIVE="$old" C17_OFFLINE=1 sh "$d/verify.sh" --audit
