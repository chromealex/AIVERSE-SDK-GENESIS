#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d "$BUILD_ROOT/portable.XXXXXXXX")
git archive edd1b68d research/ms10q-repair-c21 research/ms10q-events-package tests | tar -xf - -C "$tmp"
py=$(awk -F= '/^_Python3_EXECUTABLE:/{print $2}' "$BUILD_ROOT/native/CMakeCache.txt")
PYTHONPATH= "$py" -B "$tmp/research/ms10q-repair-c21/section_test.py"
