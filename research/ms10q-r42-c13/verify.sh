#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${BUILD_ROOT:?external build directory required}"
export PYTHONDONTWRITEBYTECODE=1
pin=a671a602201e57dca8bfc03adfbf071d0acd683f
check() {
    expected=$1
    shift
    python3 -B "$@" > "$BUILD_ROOT/c13-check.json"
    cmp "$expected" "$BUILD_ROOT/c13-check.json"
}
check control.json audit.py control
check early.json audit.py freeze 7c3a60329d424ff3d750e6d21baeb5900441642d
check frozen.json audit.py freeze "$pin"
check synthetic.json audit.py synthetic
check cylinders.json stage.py
check final-cylinders.json stage.py "$pin"
case "${1:-}" in
    --existing) ;;
    "")
        : "${MORPH_NATIVE:?native drivers required}"
        for mode in 0 1; do
            for seed in 1 2; do
                PYTHONHASHSEED=$seed python3 -B compare.py "$mode" > "$BUILD_ROOT/job$mode$seed.json"
            done
        done
        PYTHONHASHSEED=2 python3 -B compare.py 0 peer > "$BUILD_ROOT/jobpeer.json"
        ;;
    *) exit 2 ;;
esac
check result.json summary.py
cat result.json
