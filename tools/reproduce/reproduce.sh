#!/usr/bin/env bash
# Reproduce paper A of GENESIS from scratch, through the AIVERSE engine.
#
#   tools/reproduce/reproduce.sh [--tests all|science|none] [--samples N] [--jobs N]
#
# 1. fetches AIVERSE at the revision pinned in AGENTS.md (or checks AIVERSE_ROOT
#    is at it), 2. builds the GENESIS plugin against it in both numeric modes,
# 3. runs CTest (default: the whole suite, both modes and their parity checks),
# 4. writes the data of every figure with genesis_paper0 and genesis_paper1 and
#    checks the two are byte-identical, 5. draws the figures.
#
# Output: paper/A/data/figN-*.csv, paper/A/figures/figN-*.pdf|png and
# paper/A/data/provenance.txt (commits, compiler, test summary). Work files go to
# REPRODUCE_ROOT (default ~/.cache/genesis-reproduce), never into the checkout.
# Needs: git, cmake >= 3.24, a C++20 compiler, python3 with tools/reproduce/requirements.txt.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
tests=all; samples=256; jobs="$( (nproc || sysctl -n hw.ncpu) 2>/dev/null || echo 4)"
while [ $# -gt 0 ]; do
  case "$1" in
    --tests) tests="$2"; shift 2 ;;
    --samples) samples="$2"; shift 2 ;;
    --jobs) jobs="$2"; shift 2 ;;
    -h|--help) sed -n '2,17p' "$0"; exit 0 ;;
    *) echo "reproduce: unknown option $1" >&2; exit 2 ;;
  esac
done

rev="$(grep -oE '[0-9a-f]{40}' "$here/AGENTS.md" | head -1)"
[ -n "$rev" ] || { echo "reproduce: no engine pin in AGENTS.md" >&2; exit 1; }
work="${REPRODUCE_ROOT:-${XDG_CACHE_HOME:-$HOME/.cache}/genesis-reproduce}"
mkdir -p "$work"
step() { printf '\n== %s\n' "$*"; }

step "AIVERSE engine at $rev"
if [ -n "${AIVERSE_ROOT:-}" ]; then
  have="$(git -C "$AIVERSE_ROOT" rev-parse HEAD)"
  [ "$have" = "$rev" ] || { echo "reproduce: AIVERSE_ROOT is at $have, the paper needs $rev (unset AIVERSE_ROOT to fetch it)" >&2; exit 1; }
else
  export AIVERSE_ROOT="$work/aiverse"
  if [ "$(git -C "$AIVERSE_ROOT" rev-parse HEAD 2>/dev/null || true)" != "$rev" ]; then
    rm -rf "$AIVERSE_ROOT"
    git init -q "$AIVERSE_ROOT"
    git -C "$AIVERSE_ROOT" remote add origin https://github.com/chromealex/AIVERSE.git
    git -C "$AIVERSE_ROOT" fetch -q --depth 1 origin "$rev"
    git -C "$AIVERSE_ROOT" checkout -q FETCH_HEAD
  fi
fi
echo "engine: $AIVERSE_ROOT"

step "Build GENESIS (numeric modes 0 and 1)"
build="${BUILD_ROOT:-$work/build}"
gen=(); command -v ninja >/dev/null && gen=(-G Ninja)
cmake -S "$here" -B "$build" "${gen[@]}" -DCMAKE_BUILD_TYPE=Release >/dev/null
if [ "$tests" = none ]; then
  cmake --build "$build" --parallel "$jobs" --target genesis_paper0 genesis_paper1
else
  cmake --build "$build" --parallel "$jobs"
fi

summary="not run"
if [ "$tests" != none ]; then
  step "CTest ($tests)"
  filter=()
  [ "$tests" = science ] && filter=(-R '^exoplanet')
  ctest --test-dir "$build" --parallel "$jobs" --output-on-failure --timeout 1200 "${filter[@]}" | tee "$work/ctest.log"
  summary="$(grep -E 'tests passed' "$work/ctest.log" | tail -1)"
fi

step "Figure data in both numeric modes"
rm -rf "$work/data0" "$work/data1"; mkdir -p "$work/data0" "$work/data1"
"$build/genesis_paper0" "$work/data0" --samples "$samples"
"$build/genesis_paper1" "$work/data1" --samples "$samples" >/dev/null
diff -r "$work/data0" "$work/data1" >/dev/null || { echo "reproduce: figure data differ between numeric modes" >&2; diff -r "$work/data0" "$work/data1" | head; exit 1; }
echo "modes 0 and 1: identical"

step "Figures"
python3 -c 'import matplotlib' 2>/dev/null || { echo "reproduce: pip install -r tools/reproduce/requirements.txt" >&2; exit 1; }
mkdir -p "$here/paper/A/data" "$here/paper/A/figures"
cp "$work"/data0/*.csv "$here/paper/A/data/"
python3 "$here/tools/reproduce/figures.py" "$here/paper/A/data" "$here/paper/A/figures"

{
  echo "GENESIS commit:  $(git -C "$here" rev-parse HEAD)$(git -C "$here" diff --quiet HEAD -- src tools || echo ' (with local changes)')"
  echo "AIVERSE commit:  $rev"
  echo "compiler:        $(c++ --version 2>/dev/null | head -1)"
  echo "cmake:           $(cmake --version | head -1)"
  echo "python:          $(python3 --version 2>&1), matplotlib $(python3 -c 'import matplotlib; print(matplotlib.__version__)')"
  echo "CTest ($tests):  $summary"
  echo "samples/planet:  $samples (catalogue errors, fig8)"
  echo "numeric modes:   figure data byte-identical in modes 0 and 1"
} > "$here/paper/A/data/provenance.txt"
cat "$here/paper/A/data/provenance.txt"
step "Done: paper/A/figures"
