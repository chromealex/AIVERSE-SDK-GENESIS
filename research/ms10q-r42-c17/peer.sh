#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
s="$BUILD_ROOT/r42"
git archive 21ac815d research/ms10q-r42-c13 | tar -xf - -C "$s"
export GIT_DIR=$(git rev-parse --absolute-git-dir) GIT_WORK_TREE="$PWD"
export MORPH_NATIVE="$s/native" BUILD_ROOT="$BUILD_ROOT/r42-peer"
mkdir -p "$BUILD_ROOT"
unset PYTHONPATH
sh "$s/research/ms10q-r42-c13/verify.sh"
