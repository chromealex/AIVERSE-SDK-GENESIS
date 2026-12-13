#!/bin/sh
set -eu
: "${BUILD_ROOT:?Set BUILD_ROOT}" "${AIVERSE_ROOT:?Set AIVERSE_ROOT}"
here=research/biosphere
export PYTHONDONTWRITEBYTECODE=1
python3 "$AIVERSE_ROOT/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" \
    --rev c5e0fffd57dd87bfadba64f05ce50342fc02ab11 --target native
python3 "$here/check.py"
out=$(mktemp -d "$BUILD_ROOT/biosphere.XXXXXX")
for mode in 0 1; do
    "${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -DAIVERSE_NUMERIC_FLOAT=$mode \
        -I. -isystem "$AIVERSE_ROOT" -isystem "$AIVERSE_ROOT/libraries/include" \
        "$here/owner.cpp" -o "$out/check$mode"
    "$out/check$mode" < "$here/ledger.csv"
done
if [ "${1:-}" = --local ]; then exit 0; fi
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror "$here/refugia/driver.cpp" -o "$out/refugia"
for mode in 0 1; do
    bridge="$BUILD_ROOT/native/specimens$mode"
    python3 "$here/audit.py" "$bridge"
    python3 "$here/refugia/replay.py" "$bridge" "$out/refugia"
done
sh "$here/traits/check.sh"
python3 "$here/behavior/reproduce.py" "$BUILD_ROOT"
python3 tests/check_earth_ocean.py "$BUILD_ROOT/native"
