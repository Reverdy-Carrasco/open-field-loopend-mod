#!/bin/sh
# loopend's gesture and jump on a computer, against a model of TE's transport, under the sanitizers:
#   sh loopend/tests/run_tests.sh
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=$(mktemp -d)
c++ -std=c++11 -O1 -fsanitize=address,undefined -I "$HERE/.." -o "$WORK/loopend_test" "$HERE/loopend_test.cpp"
"$WORK/loopend_test"
rm -rf "$WORK"
