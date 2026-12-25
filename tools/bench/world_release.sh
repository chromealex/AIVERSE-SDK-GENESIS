#!/usr/bin/env bash
# Builds the scenes of several commits and compares them in pairs with world_release.mjs, one after another. With the pinned emsdk active (AGENTS.md), in a folder where playwright is found.
#   AIVERSE_ROOT=... WORK=/empty/folder tools/bench/world_release.sh LIST          PREPARE=1: only builds. A second run builds and measures only what is not there yet.
# LIST, a line for a pair: NAME NOW NEXT [options of world_release.mjs], NOW and NEXT are commits, or `site`: what is published (SITE: the commit of the last release, unless WORK/site is there); either may carry an address, 6db062663?packs=1, a commit also a patch, 6db062663+/path/soil.patch.
#   lethe  6db062663 58af7f29d --card --only "лес Леты,лес Аэры"
# On a Mac nothing starts, and no pair begins, while somebody is there: IDLE seconds without a hand on the machine (300), no call and no open microphone. It waits up to WAIT seconds (0) and then ends with 3.
set -euo pipefail
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT to the pinned AIVERSE checkout}" "${WORK:?Set WORK to a folder for the builds and the results}"
here=$(cd "$(dirname "$0")" && pwd); repo=$(git -C "$here" rev-parse --show-toplevel); list=$(cd "$(dirname "${1:?The list of pairs}")" && pwd)/$(basename "$1"); mkdir -p "$WORK"; WORK=$(cd "$WORK" && pwd)
busy() {
  [ "$(uname)" = Darwin ] || return 1
  pgrep -x CptHost > /dev/null && { echo "a Zoom call"; return 0; }
  pmset -g assertions | grep -qiE 'audio-in|in a call|facetime.*call' && { echo "an open microphone or a call"; return 0; }
  local idle; idle=$(ioreg -c IOHIDSystem | awk '/HIDIdleTime/ {print int($NF/1000000000); exit}'); [ "${idle:-0}" -lt "${IDLE:-300}" ] && { echo "somebody was here ${idle:-0} s ago"; return 0; }
  return 1
}
free() { local until=$(( $(date +%s) + ${WAIT:-0} )) why; while why=$(busy); do [ "$(date +%s)" -ge "$until" ] && { echo "Not now: $why"; exit 3; }; sleep 30; done; }
site() {        # a stub that only leads elsewhere has no maps and no models
  [ -d "$WORK/site" ] || { git init -q "$WORK/site"; git -C "$WORK/site" fetch -q --depth 1 "$(git -C "$repo" remote get-url origin)" "${SITE:?Set SITE to the commit of the last release of the site}"; git -C "$WORK/site" checkout -q FETCH_HEAD; }
  [ -f "$WORK/site/world/engine.wasm" ] || { echo "$WORK/site is not a whole site: put one there, or name its commit in SITE"; exit 2; }
}
name() { local c=${1%%\?*} p=; [ "$c" = site ] && { echo site; return; }; [ "$c" = "${c%%+*}" ] || p=+$(basename "${c#*+}" .patch); echo "$(git -C "$repo" rev-parse --short=9 "${c%%+*}^{commit}")$p"; }
build() {      # one checkout and one folder of objects for all: the engine is built once
  local id c=${1%%\?*} at="$WORK/source"; id=$(name "$1"); [ "$id" = site ] || [ -f "$WORK/$id/COMMIT.txt" ] && return
  [ -d "$at" ] || git -C "$repo" worktree add -q --detach "$at" "${id%%+*}"; git -C "$at" checkout -q --force --detach "${id%%+*}"; git -C "$at" clean -fdq; [ "$id" = "${id%%+*}" ] || git -C "$at" apply "${c#*+}"; echo "building $id"; mkdir -p "$WORK/$id/alien" "$WORK/$id/films"
  BUILD_ROOT="$WORK/objects" "$at/examples/world/build.sh" "$WORK/$id/world" > "$WORK/$id.log" 2>&1 || { tail -20 "$WORK/$id.log"; exit 2; }
  for d in alien films; do cp "$at/examples/site/$d/systems.json" "$WORK/$id/$d/"; done; echo "$id" > "$WORK/$id/COMMIT.txt"
}
place() { local c=${1%%\?*} ask=; [ "$c" = "$1" ] || ask="?${1#*\?}"; echo "$WORK/$(name "$1")$ask"; }
free; site; while read -r name now next rest <&3; do [ -z "$name" ] || [ "${name#\#}" != "$name" ] || { build "$now"; build "$next"; }; done 3< "$list"
[ -n "${PREPARE:-}" ] && exit 0
worst=0; while read -r name now next rest <&3; do
  [ -z "$name" ] || [ "${name#\#}" != "$name" ] && continue; [ -f "$WORK/$name.md" ] && continue
  free; echo "== $name"; code=0; eval "set -- $rest"
  node "$here/world_release.mjs" "$(place "$now")" "$(place "$next")" "$WORK/$name.json" --rest "$WORK/site" --shots "$WORK/$name" "$@" > "$WORK/$name.part" < /dev/null || code=$?
  cat "$WORK/$name.part"; [ "$code" = 2 ] || mv "$WORK/$name.part" "$WORK/$name.md"; [ "$code" -gt "$worst" ] && worst=$code || true
done 3< "$list"; exit "$worst"
