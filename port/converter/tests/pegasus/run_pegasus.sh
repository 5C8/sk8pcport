#!/bin/sh
# Pegasus lane checks: extracts every pegasus / ArenaDictionary object of the data set (pegdump) and
# runs each registered description over all of them (pegcheck: BE -> LE, every byte claimed,
# LE -> BE == input). The whole-arena check is `sk8convert swap-test` (tests/run_tests.sh).
#   tests/pegasus/run_pegasus.sh [data root] [build dir] [dump dir]
#   build dir: cmake -S tests/pegasus -B build-peg -G Ninja ... && cmake --build build-peg
here=$(cd "$(dirname "$0")" && pwd)
data=${1:-skate1/data}
build=${2:-$here/../../build-peg}
dump=${3:-${TMPDIR:-/tmp}/sk8conv_pegdump}
mkdir -p "$dump"
"$build/pegdump" "$data" "$dump" || exit 1
"$build/pegcheck" "$dump"
