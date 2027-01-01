#!/bin/sh
set -eu
make native build/vm/test_modules
root=$(pwd -P)
work=$(mktemp -d "$root/build/checked-numeric.XXXXXX")
trap 'result=$?; if [ "$result" -ne 0 ]; then for log in "$work"/*.err "$work"/*.out; do [ ! -f "$log" ] || tail -15 "$log" >&2; done; fi; rm -rf "$work"' 0
panack=$root/bin/panack
export PANACKELTY_COMPILE_CACHE_DIR="$root/build/checked-numeric-cache"
build/vm/test_modules checked-numeric
# One source-to-seed comparison reuses the accepted local three-stage fixed point.
(cd bootstrap; if command -v sha256sum >/dev/null 2>&1; then sha256sum -c compiler-v10.bc.sha256; else shasum -a 256 -c compiler-v10.bc.sha256; fi)
PANACKELTY_BOOTSTRAP_ROOT="$root" "$panack" compile src/compiler/main.panack -o "$work/compiler.bc" > "$work/seed.out" 2> "$work/seed.err"
cmp bootstrap/compiler-v10.bc "$work/compiler.bc"
sh scripts/native_registry.sh --check
sh tests/native_registry_contracts.sh
sh tests/run_probe.sh tests/runner/native_contracts_unit.panack
fixture=tests/fixtures/checked_numeric
values=tests/functional/cases/checked_numeric
"$panack" compile "$values/main.panack" -o "$work/values.bc" > "$work/compile.out" 2> "$work/compile.err"
for source in "$values/main.panack" "$work/values.bc"; do
  "$panack" run "$source" > "$work/values.out" 2> "$work/values.err"
  cmp "$values/expected.stdout" "$work/values.out"
  test ! -s "$work/values.err"
done
for name in private wrong_type wrong_arity; do
  if "$panack" compile "$fixture/$name.panack" -o "$work/$name.bc" > "$work/reject.out" 2> "$work/reject.err"; then
    echo "accepted invalid $name input" >&2; exit 1
  fi
  test ! -e "$work/$name.bc"
  test -s "$work/reject.err"
done
# Existing partial operation still traps rather than silently rounding.
"$panack" compile "$fixture/partial.panack" -o "$work/partial.bc" > "$work/compile.out" 2> "$work/compile.err"
for source in "$fixture/partial.panack" "$work/partial.bc"; do
  if "$panack" run "$source" > "$work/partial.out" 2> "$work/partial.err"; then exit 1; fi
  grep -q 'not an exact Nat' "$work/partial.err"
done
# Retain the complete existing rational conversion/arithmetic transcript.
rational=tests/functional/cases/rational_unit
"$panack" compile "$rational/main.panack" -o "$work/rational.bc" > "$work/compile.out" 2> "$work/compile.err"
for source in "$rational/main.panack" "$work/rational.bc"; do
  "$panack" run "$source" > "$work/rational.out" 2> "$work/rational.err"
  cmp "$rational/expected.stdout" "$work/rational.out"
done
stock=examples/io/stock_report
"$panack" compile "$stock/main.panack" -o "$work/stock.bc" > "$work/compile.out" 2> "$work/compile.err"
cat > "$work/stock.expected" <<'TEXT'
Minibar stock: Harbour_House (GBP)
Water: 3 x 0.1 = 0.3
Juice: 2 x 0.2 = 0.4
Nuts: 3 x 0.0125 = 0.0375
Total value: 0.7375 GBP
TEXT
for source in "$stock/main.panack" "$work/stock.bc"; do
  "$panack" run "$source" < "$stock/stock.json" > "$work/stock.out" 2> "$work/stock.err"
  cmp "$work/stock.expected" "$work/stock.out"
  test ! -s "$work/stock.err"
done
quantity() {
  value=$1; wanted=$2; message=$3
  printf '{"hotel":"H","currency":"GBP","items":[{"name":"Water","quantity":%s,"unit_price":0.1}]}\n' "$value" > "$work/input.json"
  for source in "$stock/main.panack" "$work/stock.bc"; do
    result=0
    "$panack" run "$source" < "$work/input.json" > "$work/stock.out" 2> "$work/stock.err" || result=$?
    test "$result" -eq "$wanted"
    if [ "$wanted" -eq 0 ]; then
      grep -Fq "Total value: $message GBP" "$work/stock.out"
      test ! -s "$work/stock.err"
    else
      test ! -s "$work/stock.out"
      grep -Fq "$message" "$work/stock.err"
    fi
  done
}
quantity 0 0 0
quantity 3.0 0 0.3
quantity 30e-1 0 0.3
quantity 3e0 0 0.3
quantity -0 0 0
quantity 1.5 2 'fractional value'
quantity -1 2 'negative value'
quantity -1.5 2 'negative value'
quantity 9999 0 999.9
quantity 9999.5 2 'fractional value'
quantity 10000 2 'at most 9999'
quantity 184467440737095516160000 2 'at most 9999'
quantity '"3"' 2 'must be a JSON number'
quantity null 2 'must be a JSON number'
quantity true 2 'must be a JSON number'
printf '%s\n' 'Checked numeric conversion and numeric-quantity stock replay passed.'
