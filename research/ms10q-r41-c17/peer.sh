#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
s="$BUILD_ROOT/r41"
git archive 4cb2994d research/ms10q-r41-c13 | tar -xf - -C "$s"
export GIT_DIR=$(git rev-parse --absolute-git-dir) GIT_WORK_TREE="$PWD"
export MORPH_NATIVE="$s/native"
unset PYTHONPATH
sh "$s/research/ms10q-r41-c13/verify.sh"
