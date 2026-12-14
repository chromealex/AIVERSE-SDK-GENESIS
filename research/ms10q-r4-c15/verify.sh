#!/bin/bash
set -eu
cd "$(dirname "$0")/../.."
export PYTHONPATH="$PWD:$PWD/tests"
python3.11 -B research/ms10q-r4-c15/check.py
