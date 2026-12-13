#!/bin/sh
set -eu
cd "$(dirname "$0")"
: "${BUILD_ROOT:?Set BUILD_ROOT on the designated external build volume}"
export PYTHONDONTWRITEBYTECODE=1
python3 -B -c 'import sys
if not __debug__ or sys.version_info < (3,10):
    raise SystemExit("Require Python >=3.10 with assertions enabled")'
mkdir -p "$BUILD_ROOT"
run=$(mktemp -d "$BUILD_ROOT/c6-XXXXXXXX")
python3 -B -c 'import bridge; bridge.check()'
python3 -B independent.py
python3 -B study.py "$run"
python3 -B - "$run" <<'PY'
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
actual, expected = Path(sys.argv[1]), Path('observations')
names = {f.name for f in actual.iterdir()}
assert names == {f.name for f in expected.iterdir()}
for name in sorted(names):
    if name.endswith('.svg'):
        ET.parse(actual/name)
    assert (actual/name).read_bytes() == (expected/name).read_bytes(), name
print(f'Byte-identical replay of {len(names)} files')
PY
