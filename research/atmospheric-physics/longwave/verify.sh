#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${BUILD_ROOT:?Set BUILD_ROOT to an existing external build directory}"
case "$BUILD_ROOT" in /*) ;; *) echo "Use an absolute BUILD_ROOT" >&2; exit 1 ;; esac
tmp=$(mktemp -d "$BUILD_ROOT/longwave.XXXXXXXX")
trap 'rm -f "$tmp/run" "$tmp/check.csv" && rmdir "$tmp"' EXIT
for pair in check:contrasts overlap:overlap; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -pedantic -O2 "${pair%:*}.cpp" -o "$tmp/run"
    "$tmp/run" > "$tmp/check.csv"
    if [ "${1:-}" = --write ]; then
        cp "$tmp/check.csv" "${pair#*:}.csv"
    fi
    diff -u "${pair#*:}.csv" "$tmp/check.csv"
    echo "Verified ${pair#*:}.csv"
done
