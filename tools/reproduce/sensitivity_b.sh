#!/usr/bin/env bash
# Run after building the packaged SDK. Outputs are kept outside the checkout.
set -euo pipefail
: "${BUILD_ROOT:?Set BUILD_ROOT to the SDK build directory}"
: "${AIVERSE_ROOT:?Set AIVERSE_ROOT to the pinned engine checkout}"
cd "$(dirname "$0")/../.."
pkg=$(find "$BUILD_ROOT/package" -name ExoplanetBiosphere.h -print -quit)
test -n "$pkg" || { echo "Build package_genesis first" >&2; exit 1; }
for mode in 0 1; do
    "${CXX:-c++}" -std=c++20 -O3 -ffp-contract=off -pthread -DAIVERSE_NUMERIC_FLOAT=$mode \
        -I"$(dirname "$pkg")" -isystem "$AIVERSE_ROOT" -isystem "$AIVERSE_ROOT/libraries/include" \
        -ffile-prefix-map="$BUILD_ROOT"=build -ffile-prefix-map="$AIVERSE_ROOT"=aiverse \
        tools/reproduce/SensitivityB.cpp -o "$BUILD_ROOT/sensitivity$mode"
    "$BUILD_ROOT/sensitivity$mode" > "$BUILD_ROOT/sensitivity$mode.csv"
done
cmp "$BUILD_ROOT/sensitivity0.csv" "$BUILD_ROOT/sensitivity1.csv"
python3 - "$BUILD_ROOT/sensitivity0.csv" paper/B/data/fig4-planets.csv <<'PY'
# Check the unperturbed control against the independent paper-B run.
import csv, sys
with open(sys.argv[2]) as source:
    published={(r['planet'],r['hypothesis'],r['step']):r for r in csv.DictReader(source)}
with open(sys.argv[1]) as source:
    rows=list(csv.DictReader(source))
keys={(r['planet'],r['scenario'],r['hypothesis']) for r in rows}
assert len(keys)==len(rows)
expected={(planet,h) for planet,h,step in published}
assert {(p,h) for p,s,h in keys if s=='baseline'}==expected
for r in rows:
    p,h=r['planet'],r['hypothesis']
    assert (p,'without_ltt',h) in keys
    assert 0<=float(r['light_gyr'])<=float(r['liquid_gyr'])<=20
    assert 0<=float(r['intelligence_ever'])<=float(r['animals_ever'])<=1
    if r['scenario']=='baseline':
        for name,step,field in [('liquid_gyr','life','liquid_gyr'),('light_gyr','life','light_gyr'),
                               ('oxygen_now','oxygen','by_now'),('animals_now','animals','by_now'),
                               ('animals_ever','animals','ever'),('intelligence_ever','intelligence','ever')]:
            assert r[name]==published[p,h,step][field], (p,h,name)
print(len(rows),'scenarios and readings, all baseline values match figure 4')
PY
