#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
s="$BUILD_ROOT/r4"
git archive af09c9e3 research/ms10q-r4-c13 | tar -xf - -C "$s"
export GIT_DIR=$(git rev-parse --absolute-git-dir) GIT_WORK_TREE="$PWD"
export MORPH_NATIVE="$s/native"
unset PYTHONPATH
sh "$s/research/ms10q-r4-c13/verify.sh"
