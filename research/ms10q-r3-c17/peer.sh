#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
s="$BUILD_ROOT/r3/source"
git archive d7dda761 research/ms10q-r3-c13 |tar -xf - -C "$s"
export GIT_DIR=$(git rev-parse --absolute-git-dir) GIT_WORK_TREE="$PWD"
sh "$s/research/ms10q-r3-c13/verify.sh"
