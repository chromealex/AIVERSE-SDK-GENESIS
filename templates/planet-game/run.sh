#!/usr/bin/env bash
# Build and play the GENESIS Planet Safari template.
#   run.sh [--capture out.png] [--frames N] [request] [seed]
# Needs AIVERSE_ROOT (pinned engine checkout). Builds in BUILD_ROOT (default ~/.cache/genesis-build).
# --capture plays frame N (default 600) on autopilot, saves it and exits; headless Linux uses xvfb-run,
# macOS runs it with AIVERSE_BACKGROUND=1 (off-screen window, no focus change).
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
capture="" frames="" args=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --capture) capture="$2"; shift 2 ;;
    --frames) frames="$2"; shift 2 ;;
    -h|--help) sed -n 2,6p "$0"; exit 0 ;;
    *) args+=("$1"); shift ;;
  esac
done
: "${AIVERSE_ROOT:?set AIVERSE_ROOT to the pinned AIVERSE checkout}"
build="${BUILD_ROOT:-$HOME/.cache/genesis-build}/planet-game"
gen=()
if command -v ninja >/dev/null 2>&1; then gen=(-G Ninja); fi
if [[ ! -f "$build/CMakeCache.txt" ]]; then
  cmake ${gen[@]+"${gen[@]}"} -S "$here" -B "$build" -DCMAKE_BUILD_TYPE=Release -DAIVERSE_ROOT="$AIVERSE_ROOT"
fi
cmake --build "$build" --target planet_game --parallel
bin="$build/planet_game"
[[ -x "$bin" ]] || bin="$(find "$build" -name planet_game -type f -perm -u+x | head -1)"
if [[ -z "$capture" ]]; then exec "$bin" ${args[@]+"${args[@]}"}; fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
wrap=()
if [[ "$(uname)" == Linux && -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]]; then wrap=(xvfb-run -a -s "-screen 0 1280x720x24"); fi
if [[ "$(uname)" == Darwin ]]; then export AIVERSE_BACKGROUND="${AIVERSE_BACKGROUND:-1}"; fi
PLANET_GAME_AUTOPILOT=1 AIVERSE_SCREENSHOT="$tmp/frame.ppm" AIVERSE_EXIT_AFTER_FRAMES="${frames:-600}" \
  ${wrap[@]+"${wrap[@]}"} "$bin" ${args[@]+"${args[@]}"}
if [[ "$capture" == *.ppm ]]; then cp "$tmp/frame.ppm" "$capture"
elif python3 -c "import PIL" 2>/dev/null; then
  python3 -c "import sys; from PIL import Image; Image.open(sys.argv[1]).save(sys.argv[2])" "$tmp/frame.ppm" "$capture"
else
  capture="${capture%.*}.ppm"; cp "$tmp/frame.ppm" "$capture"; echo "PIL not found, kept PPM" >&2
fi
echo "captured $capture"
