#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
export CORE21_NATIVE="${CORE21_NATIVE:-$BUILD_ROOT/native}"
p="$BUILD_ROOT/owner21"
x="$p/research/core21-regression"
mkdir -p "$x"
ln -sfn "$PWD/research/core20-integration" "$p/research/core20-integration"
for name in guard.py matrix.py run.py verify21.py;do
    git show "abcac8091e58f0875196437571c47b2ecef2a521:research/core21-regression/$name" >"$x/$name"
done
python3 -B "$x/run.py" quick
