#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=research/core21-integration
n="${CORE21_NATIVE:-$BUILD_ROOT/native}"
export TMPDIR="$BUILD_ROOT/tmp"
for m in 0 1;do
    "${CXX:-c++}" -std=c++20 -O1 -DNDEBUG "-DAIVERSE_NUMERIC_FLOAT=$m" \
      -I "$n/package/macos/plugins/genesis/src" -isystem "$AIVERSE_ROOT" \
      -isystem "$AIVERSE_ROOT/libraries/include" "$d/restart.cpp" \
      "$n/libhost$m.a" -o "$n/restart$m" >"$n/restart$m.log" 2>&1
done
python3 -B - "$n" "$d" <<'PY'
import gzip,hashlib,subprocess,sys
from pathlib import Path
native,d=map(Path,sys.argv[1:])
def require(ok):
    if not ok:
        raise ValueError("Core21 process boundary")
with gzip.open(d/"results/journal.jsonl.gz","rb") as f:
    for _ in range(24*2049):
        next(f)
    for i in range(4):
        k=f"v19p{i:02}"
        for _ in range(1024):
            next(f)
        ref=b"".join(next(f) for _ in range(1024))
        next(f)
        for m in (0,1):
            exe=native/f"restart{m}"
            snapshot=subprocess.check_output([exe,k],timeout=300)
            trusted=hashlib.sha256(snapshot).hexdigest()
            trial=[exe,k,trusted]
            require(subprocess.check_output(trial,input=snapshot,timeout=300)==ref)
            damaged=bytearray(snapshot)
            damaged[len(snapshot)//2]^=1
            r=subprocess.run(trial,input=damaged,capture_output=True,timeout=300)
            require(r.returncode==2 and not r.stdout)
            print(k,m,1024,trusted,hashlib.sha256(ref).hexdigest(),flush=True)
    require(not f.readline())
PY
