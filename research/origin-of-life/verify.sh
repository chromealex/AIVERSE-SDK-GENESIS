#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export PYTHONDONTWRITEBYTECODE=1
python3 -m unittest discover -v
python3 environments.py | cmp - environments.csv
python3 information.py | cmp - information.csv
python3 plot.py records.csv | cmp - dynamics.svg
python3 regions.py | cmp - regions.json
python3 run.py
if [[ ${1:-} == --native ]]; then
    : "${AIVERSE_ROOT:?set the pinned engine checkout}"
    : "${BUILD_ROOT:?set an external build directory}"
    python3 "$AIVERSE_ROOT/tools/agents/consumer_check.py" --engine "$AIVERSE_ROOT" \
        --rev c5e0fffd57dd87bfadba64f05ce50342fc02ab11 --target native
    mkdir -p "$BUILD_ROOT"
    for mode in 0 1; do
        c++ -std=c++20 -O2 -DAIVERSE_NUMERIC_FLOAT="$mode" -I"$AIVERSE_ROOT" -I../../src \
            environment_probe.cpp ../../src/Solvents.cpp ../../src/Geochemistry.cpp \
            ../../src/Redox.cpp -o "$BUILD_ROOT/probe$mode"
        "$BUILD_ROOT/probe$mode"
    done
    cmake -S ../.. -B "$BUILD_ROOT/native" -DCMAKE_BUILD_TYPE=Release -DAIVERSE_ROOT="$AIVERSE_ROOT"
    cmake --build "$BUILD_ROOT/native" --parallel 4 --target check0 check1 specimens0 specimens1
    ctest --test-dir "$BUILD_ROOT/native" --output-on-failure
    python3 ../../tests/check_prebiotic.py "$BUILD_ROOT/native"
fi
