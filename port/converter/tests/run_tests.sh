#!/bin/sh
# Runs every self test of the converter and leaves the reports in tests/reports.
#   tests/run_tests.sh [data root] [sk8convert binary]
here=$(cd "$(dirname "$0")" && pwd)
data=${1:-skate1/data}
exe=${2:-$here/../build/sk8convert}
reports=$here/reports
temp=${TMPDIR:-/tmp}/sk8conv_tests
mkdir -p "$reports"
failed=""

run() {
    name=$1
    shift
    echo "== $name"
    "$exe" "$@" --quiet --report "$reports/$name.txt" | head -12
    # the exit code of the tool is lost behind the pipe; the report's last "failures:" line decides
    grep -q "failures: 0" "$reports/$name.txt" || failed="$failed $name"
}

run refpack-test refpack-test
run typedesc-test typedesc-test
run big-test big-test "$data" --temp "$temp"
run arena-test arena-test "$data"
run swap-test swap-test "$data"

echo "== convert --dry-run (blocking types)"
"$exe" convert "$data" "$temp/out" --dry-run --quiet --report "$reports/convert-dry-run.txt" | head -3

if [ -n "$failed" ]; then
    echo "FAILED:$failed"
    exit 1
fi
echo "all self tests passed"
