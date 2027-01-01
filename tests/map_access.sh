#!/bin/sh
set -eu
make native build/vm/test_modules
root=$(pwd -P)
work=$(mktemp -d "$root/build/map-access.XXXXXX")
trap 'result=$?; if [ "$result" -ne 0 ]; then for log in "$work"/*.err "$work"/*.out; do [ ! -f "$log" ] || tail -15 "$log" >&2; done; fi; rm -rf "$work"' 0
panack=$root/bin/panack
export PANACKELTY_COMPILE_CACHE_DIR="$root/build/map-access-cache"
build/vm/test_modules map-access
(cd bootstrap; if command -v sha256sum >/dev/null 2>&1; then sha256sum -c compiler-v10.bc.sha256; else shasum -a 256 -c compiler-v10.bc.sha256; fi)
PANACKELTY_BOOTSTRAP_ROOT="$root" "$panack" compile src/compiler/main.panack -o "$work/compiler.bc" > "$work/seed.out" 2> "$work/seed.err"
cmp bootstrap/compiler-v10.bc "$work/compiler.bc"
sh scripts/native_registry.sh --check
sh tests/native_registry_contracts.sh
sh tests/run_probe.sh tests/runner/native_contracts_unit.panack
cp src/compiler/body_cache_codec.panack "$work/codec.panack"
node scripts/generate_body_cache_codec.cjs
cmp "$work/codec.panack" src/compiler/body_cache_codec.panack
sh tests/run_probe.sh --compile tests/runner/typed_execution.panack "$work/typed.bc"
node tests/typed_cache_intrinsics.cjs "$work/typed.bc"
for name in map_access collections owned_intrinsics owned_core_methods; do
  source=tests/functional/cases/$name/main.panack
  "$panack" compile "$source" -o "$work/$name.bc" > "$work/compile.out" 2> "$work/compile.err"
  for input in "$source" "$work/$name.bc"; do
    "$panack" run "$input" > "$work/result.out" 2> "$work/result.err"
    cmp "tests/functional/cases/$name/expected.stdout" "$work/result.out"
    test ! -s "$work/result.err"
  done
done
# A repeated compilation must retain the new intrinsic and generic core method.
"$panack" compile tests/functional/cases/map_access/main.panack -o "$work/warm.bc" > "$work/compile.out" 2> "$work/compile.err"
cmp "$work/map_access.bc" "$work/warm.bc"
"$panack" compile examples/group_orders.panack -o "$work/group.bc" > "$work/compile.out" 2> "$work/compile.err"
for input in examples/group_orders.panack "$work/group.bc"; do
  "$panack" run "$input" > "$work/group.out" 2> "$work/group.err"
  cmp tests/functional/expected/examples/group_orders.stdout "$work/group.out"
  test ! -s "$work/group.err"
done
for name in private wrong_key wrong_arity wrong_receiver wrong_output spoof; do
  if "$panack" compile "tests/fixtures/map_access/$name.panack" -o "$work/$name.bc" > "$work/reject.out" 2> "$work/reject.err"; then
    echo "accepted invalid $name input" >&2; exit 1
  fi
  test ! -e "$work/$name.bc"
  test -s "$work/reject.err"
done
"$panack" compile tests/fixtures/map_access/missing_get.panack -o "$work/missing.bc" > "$work/compile.out" 2> "$work/compile.err"
for input in tests/fixtures/map_access/missing_get.panack "$work/missing.bc"; do
  if "$panack" run "$input" > "$work/missing.out" 2> "$work/missing.err"; then exit 1; fi
  grep -q 'map key was not found' "$work/missing.err"
done
sh tests/fixture_inventory.sh
sh tests/fixture_inventory_test.sh
printf '%s\n' 'Map traversal, optional lookup and grouped-order replay passed.'
