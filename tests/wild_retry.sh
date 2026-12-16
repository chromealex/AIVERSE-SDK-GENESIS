#!/usr/bin/env bash
# ROADMAP 7, 9. Native window smoke test (macOS, or Linux under a display).
set -euo pipefail
: "${BUILD_ROOT:?Set BUILD_ROOT to the SDK build directory}"
bin="$BUILD_ROOT/scene/genesis_wild"
test -x "$bin"
run=$(mktemp -d "$BUILD_ROOT/retry.XXXXXX")
trap 'rm -rf "$run"' EXIT
export AIVERSE_BACKGROUND=1 GENESIS_SCENE_CACHE="$run/cache" GENESIS_SCENE_BAKER="$run/baker"
export GENESIS_WILD_FAUNA="$run/empty" GENESIS_WILD_QUIT_AFTER=5 GENESIS_WILD_FIGURE=0
export GENESIS_WILD_REALM=0 GENESIS_SCENE_BAKE=1 GENESIS_SCENE_BAKE_TIMEOUT=300
mkdir "$GENESIS_WILD_FAUNA"
# A delayed worker must be cancelled on exit without writing failure markers.
printf '%s\n' '#!/bin/sh' 'exec sleep 300' > "$GENESIS_SCENE_BAKER"
chmod +x "$GENESIS_SCENE_BAKER"
"$bin" > "$run/first.log" 2>&1
grep -q 'bake cancelled grazer' "$run/first.log"
test -z "$(find "$GENESIS_SCENE_CACHE" -name '*.failed' -print -quit)"
# The same key must be retried. A real failure still records its diagnostic.
printf '%s\n' '#!/bin/sh' 'echo "intentional bake failure" >&2' 'exit 1' > "$GENESIS_SCENE_BAKER"
"$bin" > "$run/second.log" 2>&1
key=$(awk '/bake start grazer/{print $NF; exit}' "$run/first.log")
test -n "$key"
grep -q "key $key" "$run/second.log"
grep -q 'intentional bake failure' "$GENESIS_SCENE_CACHE/$key.failed"
echo 'Cancelled bake retried, genuine failure cached.'
