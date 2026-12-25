#!/usr/bin/env bash
# Run genesis_wild on the phone connected over adb once, with the given settings, and fetch its report.
#
#   tools/android/wild_run.sh <out dir> <name> [KEY=value...]
#
# Writes <out>/<name>.json (src/FrameReport.h, from GENESIS_WILD_REPORT) and <out>/<name>.log (logcat of
# the run plus battery and thermal state before and after). The APK (tools/android/wild_apk.sh) must be
# installed. Env: APP_ID (com.aiverse.genesis.wild), TIMEOUT (seconds, default 600), SHOT (seconds after
# the start: a screenshot to <out>/<name>.png, proof that the app was on screen; default 45, 0: none), ADB.
# A desktop-baked creature cache goes to the phone once:
#   adb push <cache>/. /sdcard/Android/data/$APP_ID/files/creatures/
set -euo pipefail
out="${1:?out dir}"; name="${2:?run name}"; shift 2
adb="${ADB:-adb}"
app="${APP_ID:-com.aiverse.genesis.wild}"
dir="/sdcard/Android/data/$app/files"
mkdir -p "$out"
env="$(mktemp)"; trap 'rm -f "$env"' EXIT
{ echo "GENESIS_WILD_REPORT=$name.json"; for kv in "$@"; do echo "$kv"; done; } > "$env"
"$adb" shell mkdir -p "$dir"
"$adb" shell rm -f "$dir/$name.json"
"$adb" push -q "$env" "$dir/genesis.env" >/dev/null 2>&1 || "$adb" push "$env" "$dir/genesis.env" >/dev/null
state() {
  echo "## $1: battery"; "$adb" shell dumpsys battery | grep -E '^ +(AC powered|USB powered|level|temperature|status):' || true
  echo "## $1: thermal"; "$adb" shell dumpsys thermalservice | grep -E '^Thermal Status' || true
}
{ state before; } > "$out/$name.log"
"$adb" shell am force-stop "$app"
"$adb" logcat -c
"$adb" shell input keyevent KEYCODE_WAKEUP
"$adb" shell am start -W -n "$app/com.aiverse.platform.AiverseActivity" >/dev/null
start=$(date +%s)
sleep 3
shot="${SHOT:-45}"
while [[ -n "$("$adb" shell pidof "$app" | tr -d '\r')" ]]; do
  if (( shot > 0 && $(date +%s) - start >= shot )); then
    shot=0; "$adb" exec-out screencap -p > "$out/$name.png" || true
    echo "## on screen at the screenshot: $("$adb" shell dumpsys window | grep -m1 mCurrentFocus | tr -d '\r')" >> "$out/$name.log"
  fi
  if (( $(date +%s) - start > ${TIMEOUT:-600} )); then echo "$name: timeout, stopping"; "$adb" shell am force-stop "$app"; break; fi
  sleep 2
done
echo "$name: $(( $(date +%s) - start )) s"
{ echo "## logcat"; "$adb" logcat -d -s AIVERSE:V DEBUG:V libc:V AndroidRuntime:E; state after; } >> "$out/$name.log"
"$adb" pull "$dir/$name.json" "$out/$name.json" >/dev/null 2>&1 || echo "$name: no report (see $out/$name.log)"
