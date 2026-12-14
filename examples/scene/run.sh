#!/usr/bin/env bash
# Build and run the GENESIS live scene.
#   run.sh [--capture out.png] [--frames N] [request-json]
# Needs AIVERSE_ROOT (pinned engine checkout). Builds in BUILD_ROOT (default ~/.cache/genesis-build).
# --capture: grab frame N (default 90) and exit; headless Linux runs under xvfb-run.
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
capture="" frames=90 request=""
while [[ $# -gt 0 ]]; do
  case "$1" in
    --capture) capture="$2"; shift 2 ;;
    --frames) frames="$2"; shift 2 ;;
    -h|--help) sed -n 2,5p "$0"; exit 0 ;;
    *) request="$1"; shift ;;
  esac
done
: "${AIVERSE_ROOT:?set AIVERSE_ROOT to the pinned AIVERSE checkout}"
build="${BUILD_ROOT:-$HOME/.cache/genesis-build}/scene"
gen=()
if command -v ninja >/dev/null 2>&1; then gen=(-G Ninja); fi
if [[ ! -f "$build/CMakeCache.txt" ]]; then
  cmake ${gen[@]+"${gen[@]}"} -S "$here" -B "$build" -DCMAKE_BUILD_TYPE=Release -DAIVERSE_ROOT="$AIVERSE_ROOT"
fi
cmake --build "$build" --target genesis_scene --parallel
bin="$build/genesis_scene"
[[ -x "$bin" ]] || bin="$(find "$build" -name genesis_scene -type f -perm -u+x | head -1)"
args=()
[[ -n "$request" ]] && args=("$request")
if [[ -z "$capture" ]]; then exec "$bin" ${args[@]+"${args[@]}"}; fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
wrap=()
if [[ "$(uname)" == Linux && -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]]; then wrap=(xvfb-run -a -s "-screen 0 1280x720x24"); fi
AIVERSE_SCREENSHOT="$tmp/frame.ppm" AIVERSE_EXIT_AFTER_FRAMES="$frames" ${wrap[@]+"${wrap[@]}"} "$bin" ${args[@]+"${args[@]}"}
if [[ "$capture" == *.ppm ]]; then cp "$tmp/frame.ppm" "$capture"
elif python3 -c "import PIL" 2>/dev/null; then
  python3 -c "import sys; from PIL import Image; Image.open(sys.argv[1]).save(sys.argv[2])" "$tmp/frame.ppm" "$capture"
else
  capture="${capture%.*}.ppm"; cp "$tmp/frame.ppm" "$capture"; echo "PIL not found, kept PPM" >&2
fi
echo "captured $capture"
