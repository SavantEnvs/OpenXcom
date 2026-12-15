#!/usr/bin/env bash
#
# mayhem/test.sh — RUN the engine self-test built by mayhem/build.sh (upstream ships no test suite).
# mayhem/selftest/selftest.cpp holds known-answer checks of the code the fuzz targets reach: Unicode
# conversion/case functions, Surface SCR and SurfaceSet PCK decoding (exact pixel values),
# Language::loadFile on the shipped en-US translation (an exact string), and MapDataSet MCD records. Each check prints
# PASS/FAIL; a no-op binary prints nothing and fails every check.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

BIN=build/mayhem-test/selftest
EXPECTED=12   # number of checks in selftest.cpp
if [ ! -x "$BIN" ]; then
  echo "test.sh: $BIN missing — mayhem/build.sh should have built it" >&2
  emit_ctrf "openxcom-selftest" 0 "$EXPECTED"
  exit 1
fi

out="$("$BIN" "$SRC" 2>&1)"
rc=$?
echo "$out"
passed=$(grep -c '^PASS ' <<<"$out" || true)
failed=$(grep -c '^FAIL ' <<<"$out" || true)
# Checks that never reported (binary crashed or was neutered) count as failures.
missing=$(( EXPECTED - passed - failed ))
[ "$missing" -gt 0 ] && failed=$(( failed + missing ))
[ "$rc" -ne 0 ] && [ "$failed" -eq 0 ] && failed=1
emit_ctrf "openxcom-selftest" "$passed" "$failed"
