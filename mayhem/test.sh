#!/usr/bin/env bash
# mayhem/test.sh — run upstream's unit tests (ctest over tests/*.c, built by build.sh with normal
# flags) plus golden-output checks of the real fastfetch binary on fixed JSONC configs.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"
cd "${SRC:-/mayhem}"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-${SRC:-/mayhem}/ctrf-report.json}" <<JSON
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

BIN=build-tests/fastfetch
if [ ! -x "$BIN" ] || [ ! -f build-tests/CTestTestfile.cmake ]; then
  echo "test build missing (mayhem/build.sh should have produced build-tests/)" >&2
  emit_ctrf "cmake-ctest+golden" 0 1
  exit 1
fi

passed=0; failed=0
out=$(cd build-tests && ctest -j"$MAYHEM_JOBS" --output-on-failure 2>&1); echo "$out"
summary=$(printf '%s\n' "$out" | grep -E '[0-9]+% tests passed, [0-9]+ tests failed out of [0-9]+' | tail -1)
if [ -n "$summary" ]; then
  f=$(sed -E 's/.* ([0-9]+) tests failed out of ([0-9]+).*/\1/' <<<"$summary")
  t=$(sed -E 's/.* tests failed out of ([0-9]+).*/\1/' <<<"$summary")
  passed=$((passed + t - f)); failed=$((failed + f))
else
  echo "FAIL: no ctest summary" >&2; failed=$((failed + 1))
fi

# Golden output: fastfetch renders fixed configs (custom modules, a data logo with padding).
for c in custom logo; do
  if "$BIN" -c "mayhem/testdata/$c.jsonc" > "build-tests/golden-$c.out" 2>&1 \
     && cmp -s "build-tests/golden-$c.out" "mayhem/testdata/$c.expected"; then
    echo "PASS golden-$c"; passed=$((passed + 1))
  else
    echo "FAIL golden-$c"; diff "mayhem/testdata/$c.expected" "build-tests/golden-$c.out" | head -20
    failed=$((failed + 1))
  fi
done

emit_ctrf "cmake-ctest+golden" "$passed" "$failed"
