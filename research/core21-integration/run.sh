#!/bin/sh
set -eu
case "${1:-}" in 0|1) ;; *) exit 2 ;; esac
: "${BUILD_ROOT:?external build directory}"
b="${CORE21_NATIVE:-$BUILD_ROOT/native}"
if [ ! -x "$b/core21_$1" ]; then
    CORE20_NATIVE="$b" sh "$(dirname "$0")/../core20-integration/build.sh" >&2
fi
exec "$b/core21_$1" "$2"
