#!/usr/bin/env bash
# Build and play the GENESIS Planet Safari template.
#   run.sh [--capture out.png] [--frames N] [--show what] [--bench [seconds]] [request] [seed]
# Needs AIVERSE_ROOT (pinned engine checkout). Builds in BUILD_ROOT (default ~/.cache/genesis-build).
# --capture plays frame N (default 240) on autopilot, saves it and exits (4 s of play at 60 steps a second;
# a software renderer draws 1-3 frames a second, --frames 30 is enough for a look there); headless Linux uses xvfb-run,
# macOS runs it with AIVERSE_BACKGROUND=1 (off-screen window, no focus change).
# --show village|fire|storm|ride starts before one of the game's systems (Systems.h), alone or with --capture.
# --bench walks on autopilot without vsync for 20 s (or the given seconds) and prints frame, CPU and GPU times.
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
capture="" frames="" bench="" args=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --capture) capture="$2"; shift 2 ;;
    --show) export PLANET_GAME_SHOW="$2"; shift 2 ;;
    --frames) frames="$2"; shift 2 ;;
    --bench) bench=20; shift; if [[ "${1:-}" =~ ^[0-9]+$ ]]; then bench="$1"; shift; fi ;;
    -h|--help) sed -n 2,10p "$0"; exit 0 ;;
    *) args+=("$1"); shift ;;
  esac
done
: "${AIVERSE_ROOT:?set AIVERSE_ROOT to the pinned AIVERSE checkout}"
AIVERSE_ROOT="$(cd "$AIVERSE_ROOT" && pwd)"
# One build folder per copy of the template: two games never share a cache.
build="${BUILD_ROOT:-$HOME/.cache/genesis-build}/$(basename "$here")-$(printf %s "$here" | cksum | cut -d' ' -f1)"
gen=()
if command -v ninja >/dev/null 2>&1; then gen=(-G Ninja); fi
if [[ ! -f "$build/build.ninja" && ! -f "$build/Makefile" ]] || ! grep -qxF "AIVERSE_ROOT:PATH=$AIVERSE_ROOT" "$build/CMakeCache.txt"; then
  cmake ${gen[@]+"${gen[@]}"} -S "$here" -B "$build" -DCMAKE_BUILD_TYPE=Release -DAIVERSE_ROOT="$AIVERSE_ROOT"
fi
cmake --build "$build" --target planet_game --parallel
bin="$build/planet_game"
[[ -x "$bin" ]] || bin="$(find "$build" -name planet_game -type f -perm -u+x | head -1)"
if [[ -n "$bench" ]]; then
  export PLANET_GAME_BENCH="$bench" PLANET_GAME_AUTOPILOT=1 AIVERSE_BENCH_UNCAPPED=1 AIVERSE_RENDER_SLOW_MS="${AIVERSE_RENDER_SLOW_MS:-10000}"
fi
if [[ -z "$capture" ]]; then exec "$bin" ${args[@]+"${args[@]}"}; fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
wrap=()
if [[ "$(uname)" == Linux && -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]]; then wrap=(xvfb-run -a -s "-screen 0 1280x720x24"); fi
if [[ "$(uname)" == Darwin ]]; then export AIVERSE_BACKGROUND="${AIVERSE_BACKGROUND:-1}"; fi
PLANET_GAME_AUTOPILOT=1 AIVERSE_SCREENSHOT="$tmp/frame.ppm" AIVERSE_EXIT_AFTER_FRAMES="${frames:-240}" \
  AIVERSE_RENDER_SLOW_MS="${AIVERSE_RENDER_SLOW_MS:-10000}" \
  ${wrap[@]+"${wrap[@]}"} "$bin" ${args[@]+"${args[@]}"}
if [[ "$capture" == *.ppm ]]; then cp "$tmp/frame.ppm" "$capture"
elif python3 -c "import PIL" 2>/dev/null; then
  python3 -c "import sys; from PIL import Image; Image.open(sys.argv[1]).save(sys.argv[2])" "$tmp/frame.ppm" "$capture"
else
  capture="${capture%.*}.ppm"; cp "$tmp/frame.ppm" "$capture"; echo "PIL not found, kept PPM" >&2
fi
echo "captured $capture"
