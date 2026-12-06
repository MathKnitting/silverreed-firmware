#!/bin/sh
# Run the test firmware in simavr and fail if Unity's final summary is missing.
#
# Usage: simavr_test.sh <timeout> <simavr> [simavr arguments...]
#
# Without the summary, the firmware crashed, restarted or did not finish in
# time, and PlatformIO would only count the tests that ran before. Test
# failures themselves are reported by PlatformIO, which parses the output.

output=$(mktemp)
trap 'rm -f "$output"' EXIT

timeout "$@" 2>&1 | tee "$output"

if grep -Eq '[0-9]+ Tests [0-9]+ Failures [0-9]+ Ignored' "$output"; then
  exit 0
fi
echo "Unity's final summary is missing: the test firmware crashed," \
  "restarted or timed out." >&2
exit 1
