#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
native=()
owners=()
for arg in "$@"; do
    case "$arg" in
        --native) native=(--native) ;;
        --owners) owners=(--owners) ;;
        *) echo "Use --native and/or --owners" >&2; exit 2 ;;
    esac
done
python3 baseline.py ${native[@]+"${native[@]}"}
python3 series.py
python3 extension.py
python3 provenance/check.py
python3 information/check.py
python3 interfaces.py ${owners[@]+"${owners[@]}"}
python3 verification.py
python3 dynamics.py | cmp - dynamics.svg
echo "C5 continuity replay OK"
