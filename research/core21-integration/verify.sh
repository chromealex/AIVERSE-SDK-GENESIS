#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/core21-integration
export PYTHONDONTWRITEBYTECODE=1
stage=inputs
trap 'if [ "$?" -ne 0 ];then echo "Core21 failed at $stage" >&2;fi' EXIT
python3 -B "$d/inputs.py" 2>/dev/null
(cd "$d/results" && shasum -a 256 -c primary.sha256 && shasum -a 256 -c long.sha256)
: "${BUILD_ROOT:?external build directory}"
b="$BUILD_ROOT/series21"
mkdir -p "$b"
case "${1:-}" in
    --audit) flag=--readback ;;
    "") flag=
        stage=build
        export CORE20_NATIVE="${CORE21_NATIVE:-$BUILD_ROOT/native}"
        sh research/core20-integration/build.sh
        stage=restart
        sh "$d/restart.sh" >"$b/restart.txt"
        cmp "$b/restart.txt" "$d/results/restart.txt"
        stage=control
        sh "$d/legacy.sh"
        for m in 0 1;do ln -sf "$CORE20_NATIVE/core21_$m" "$b/core21_$m";done ;;
    *) exit 2 ;;
esac
for stage in journal long;do
    python3 -B "$d/matrix.py" "$b" "$stage" $flag 2>/dev/null
    cmp "$b/$stage.csv" "$d/results/$stage.csv"
done
echo 'Verified core21/1 series SHA256 and all C13 accounts'
