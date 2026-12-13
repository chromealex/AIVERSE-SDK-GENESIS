#!/bin/sh
# Execute from GENESIS root after the packaged Release build.
set -eu
: "${BUILD_ROOT:?Set an external build root}" "${AIVERSE_ROOT:?Set the pinned engine checkout}"
export PYTHONDONTWRITEBYTECODE=1
ctest --test-dir "$BUILD_ROOT/native" --output-on-failure
sh research/ocean-nutrients/check.sh
cd research/planetary-biogeochemistry
sh build.sh
python3 -B checks.py
python3 -B biopump/check.py
python3 -B biopump/supplement.py
python3 -B horizontal/map.py
sh carbon/check.sh
python3 -B trace/binding.py
python3 -B trace/test_trace.py
python3 -B observations/test_sections.py
python3 -B observations/report.py
python3 -B experiment.py
python3 -B coupling.py
python3 -B linked.py
python3 -B joint.py
echo 'Planetary biogeochemistry replay complete'
