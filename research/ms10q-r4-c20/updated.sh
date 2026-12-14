#!/bin/sh
set -eu
: "${BUILD_ROOT:?external directory}"
dst="$BUILD_ROOT/updated"
mkdir -p "$dst"
git archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e morphospace | tar xf - -C "$dst"
for pin in 1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0 4afe84fc36a34ee0c7b4b9b8e7b490768a1e16b5 e9a8645eeae4a97b3f9d539a08ab9bb32f942349 b8dfa9c59e340b9f83cf07418d48de37f3808f03 c4d85e082c7330b2c6a12dafb2de27aa9dd0a215 e07733912c66c909793f4c527ddfd26bccb855a4; do
    git archive "$pin" morphospace/r4 | tar xf - -C "$dst"
done
PYTHONPATH="$dst" python3 -B research/ms10q-r4-c20/run.py "$BUILD_ROOT/updated.json"
