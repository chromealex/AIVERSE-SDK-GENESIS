#!/bin/bash
set -eu
cd "$(dirname "$0")/../.."
export PYTHONPATH="$PWD:$PWD/tests:$PWD/research/ms10q-package"
d=research/ms10q-r42-c15
python3.10 -B "$d/cases.py"
python3.10 -B "$d/check.py"
python3.10 -B "$d/synthetic.py"
python3.10 -B "$d/compare.py"
