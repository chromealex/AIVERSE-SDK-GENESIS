#!/usr/bin/env bash
# Run genesis_wild once per quality tier and compare what each costs (src/FrameReport.h).
#
#   wild_tiers.sh <genesis_wild binary> <out dir> [tiers...]      default tiers: mobile low medium high ultra
#
# Env: FRAMES (default 900 = 30 s at 30 fps), SCRIPT (walk), CORES (e.g. 2: pin the run to the first N
# hardware threads with taskset, a stand-in for a weak CPU; Linux only), GOVERNOR (1: let the look adapt,
# 0: the tier as is), plus anything genesis_wild reads (GENESIS_SCENE_CACHE, GENESIS_VEGETATION_DIR...).
# Headless Linux runs under xvfb-run; on macOS the window stays in the background.
# Writes <out>/<tier>.json and <out>/<tier>.log and prints a table (tools/bench/table.py).
set -euo pipefail
bin="${1:?genesis_wild binary}"; out="${2:?out dir}"; shift 2
tiers=("$@"); [[ ${#tiers[@]} -gt 0 ]] || tiers=(mobile low medium high ultra)
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
mkdir -p "$out"
wrap=()
if [[ "$(uname)" == Linux && -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]]; then wrap=(xvfb-run -a -s "-screen 0 1280x720x24"); fi
if [[ "$(uname)" == Darwin ]]; then export AIVERSE_BACKGROUND="${AIVERSE_BACKGROUND:-1}"; fi
if [[ -n "${CORES:-}" && "$(uname)" == Linux ]]; then wrap+=(taskset -c "0-$((CORES-1))"); fi
for t in "${tiers[@]}"; do
  echo "== $t"
  GENESIS_QUALITY="$t" GENESIS_WILD_SCRIPT="${SCRIPT:-walk}" GENESIS_WILD_QUIT_AFTER="${FRAMES:-900}" \
  GENESIS_WILD_GOVERNOR="${GOVERNOR:-1}" GENESIS_WILD_REPORT="$out/$t.json" GENESIS_WILD_STATS="${STATS:-300}" \
    ${wrap[@]+"${wrap[@]}"} "$bin" > "$out/$t.log" 2>&1 || echo "   $t exited with $?"
done
python3 "$here/table.py" "$out"/*.json
