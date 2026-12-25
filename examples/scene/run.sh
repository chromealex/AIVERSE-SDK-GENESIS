#!/usr/bin/env bash
# Build and run the GENESIS live scene.
#   run.sh [--capture out.png | --video out.mp4] [--frames N] [request-json]
# Needs AIVERSE_ROOT (pinned engine checkout). Builds in BUILD_ROOT (default ~/.cache/genesis-build).
# --capture: grab frame N (default 90) and exit; --video: record N frames (default 300 = 10 s at 30 fps)
# and encode them with ffmpeg. Headless Linux runs under xvfb-run; on macOS both run with
# AIVERSE_BACKGROUND=1 (off-screen window, no focus change).
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
capture="" video="" frames="" request=""
while [[ $# -gt 0 ]]; do
  case "$1" in
    --capture) capture="$2"; shift 2 ;;
    --video) video="$2"; shift 2 ;;
    --frames) frames="$2"; shift 2 ;;
    -h|--help) sed -n 2,7p "$0"; exit 0 ;;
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
# Baked creature GLBs (Creatures.h) live next to the build; a scripted run waits for its bakes.
export GENESIS_SCENE_CACHE="${GENESIS_SCENE_CACHE:-${BUILD_ROOT:-$HOME/.cache/genesis-build}/creatures}"
[[ -x "$bin" ]] || bin="$(find "$build" -name genesis_scene -type f -perm -u+x | head -1)"
args=()
[[ -n "$request" ]] && args=("$request")
if [[ -z "$capture" && -z "$video" ]]; then exec "$bin" ${args[@]+"${args[@]}"}; fi

export GENESIS_SCENE_BAKE_WAIT="${GENESIS_SCENE_BAKE_WAIT:-1}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
wrap=()
if [[ "$(uname)" == Linux && -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]]; then wrap=(xvfb-run -a -s "-screen 0 1280x720x24"); fi
# A scripted run on a Mac must not pop a window over the person's work or take focus.
if [[ "$(uname)" == Darwin ]]; then export AIVERSE_BACKGROUND="${AIVERSE_BACKGROUND:-1}"; fi
if [[ -n "$video" ]]; then
  command -v ffmpeg >/dev/null 2>&1 || { echo "--video needs ffmpeg" >&2; exit 1; }
  GENESIS_SCENE_RECORD="$tmp/frames" GENESIS_SCENE_RECORD_FRAMES="${frames:-300}" ${wrap[@]+"${wrap[@]}"} "$bin" ${args[@]+"${args[@]}"}
  # Even dimensions for yuv420p (a Retina framebuffer can be odd in either axis).
  ffmpeg -loglevel error -y -framerate 30 -i "$tmp/frames/f%05d.ppm" -vf "scale=trunc(iw/2)*2:trunc(ih/2)*2" \
    -c:v libx264 -pix_fmt yuv420p -crf 20 -movflags +faststart "$video"
  echo "recorded $video"
  exit 0
fi
AIVERSE_SCREENSHOT="$tmp/frame.ppm" AIVERSE_EXIT_AFTER_FRAMES="${frames:-90}" ${wrap[@]+"${wrap[@]}"} "$bin" ${args[@]+"${args[@]}"}
if [[ "$capture" == *.ppm ]]; then cp "$tmp/frame.ppm" "$capture"
elif python3 -c "import PIL" 2>/dev/null; then
  python3 -c "import sys; from PIL import Image; Image.open(sys.argv[1]).save(sys.argv[2])" "$tmp/frame.ppm" "$capture"
else
  capture="${capture%.*}.ppm"; cp "$tmp/frame.ppm" "$capture"; echo "PIL not found, kept PPM" >&2
fi
echo "captured $capture"
