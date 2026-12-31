#!/bin/sh
set -eu
make native package-tool
root=$(pwd -P)
work=$(mktemp -d "$root/build/ledger.XXXXXX")
phase=setup
cleanup() {
  status=$?
  if [ "$status" != 0 ]; then
    printf 'Ledger failed: %s\n' "$phase" >&2
    for file in "$work"/*.log "$work"/*.err "$work"/*.out; do
      [ ! -f "$file" ] || { printf '%s\n' "$file" >&2; tail -10 "$file" >&2; }
    done
  fi
  rm -r "$work"
  return "$status"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
panack="$root/bin/panack"
vm="$root/panack-vm"
project="$root/examples/tools/ledger/panack.json"
phase=compile
"$panack" compile --project "$project" -o "$work/ledger.bc" > "$work/compile.log" 2>&1
mkdir "$work/probe"
cp examples/tools/ledger/src/*.panack "$work/probe/"
cp tests/fixtures/ledger/contracts.panack "$work/probe/main.panack"
"$panack" compile "$work/probe/main.panack" -o "$work/contracts.bc" >> "$work/compile.log" 2>&1
"$panack" compile tests/fixtures/ledger/generate.panack -o "$work/generate.bc" >> "$work/compile.log" 2>&1
for name in ledger contracts generate; do "$vm" check "$work/$name.bc" > /dev/null; done
"$panack" run "$work/probe/main.panack" > "$work/contracts-source.out"
"$panack" run "$work/contracts.bc" > "$work/contracts-saved.out"
printf 'Ledger contract and exact reconciliation passed\n' > "$work/expected"
cmp "$work/expected" "$work/contracts-source.out"
cmp "$work/expected" "$work/contracts-saved.out"
cat > "$work/balanced.expected" <<'TEXT'
Ledger EUR
Transactions: 2
Opening: 100
Net movement: -10.05
Expected closing: 89.95
Calculated closing: 89.95
Difference (calculated - expected): 0
Checkpoints: 2; mismatches: 0
Result: reconciled
Entries:
purchase: amount=-12.55; balance=87.45; expected=87.45; difference=0
refund: amount=2.5; balance=89.95; expected=89.95; difference=0
TEXT
cat > "$work/discrepancy.expected" <<'JSON'
{"version":1,"unit":"EUR","opening":0,"expected_closing":0,"calculated_closing":0,"net_movement":0,"difference":0,"checkpoints":2,"mismatches":1,"reconciled":false,"entries":[{"id":"receipt","amount":10,"balance":10,"expected_balance":8,"difference":2},{"id":"reversal","amount":-10,"balance":0,"expected_balance":0,"difference":0}]}
JSON
cat > "$work/exact.json" <<'JSON'
{"version":1,"unit":"EUR","opening":0,"expected_closing":0.3,"transactions":[{"id":"a","amount":0.1},{"id":"b","amount":0.2}]}
JSON
cat > "$work/exact.expected" <<'JSON'
{"version":1,"unit":"EUR","opening":0,"expected_closing":0.3,"calculated_closing":0.3,"net_movement":0.3,"difference":0,"checkpoints":0,"mismatches":0,"reconciled":true,"entries":[{"id":"a","amount":0.1,"balance":0.1,"expected_balance":null,"difference":null},{"id":"b","amount":0.2,"balance":0.3,"expected_balance":null,"difference":null}]}
JSON
invoke() {
  if [ "$mode" = source ]; then "$panack" run --project "$project" "$@"
  else "$panack" run "$work/ledger.bc" "$@"; fi
}
expect() {
  wanted=$1; shift; code=0
  invoke "$@" > "$work/result.out" 2> "$work/result.err" || code=$?
  test "$code" = "$wanted" || { echo "expected $wanted, got $code" >&2; exit 1; }
}
for mode in source saved; do
  phase="$mode-report"
  expect 0 reconcile examples/tools/ledger/balanced.json
  cmp "$work/balanced.expected" "$work/result.out"
  test ! -s "$work/result.err"
  expect 1 reconcile examples/tools/ledger/discrepancy.json --json
  cmp "$work/discrepancy.expected" "$work/result.out"
  test ! -s "$work/result.err"
  expect 0 reconcile "$work/exact.json" --json
  cmp "$work/exact.expected" "$work/result.out"
  expect 0 reconcile - --json < "$work/exact.json"
  cmp "$work/exact.expected" "$work/result.out"
done
phase=boundaries
"$vm" run "$work/generate.bc" "$work/large.json" 1024
"$vm" run "$work/generate.bc" "$work/too-many.json" 1025
"$vm" run "$work/generate.bc" "$work/late-duplicate.json" 1024 duplicate
expect 0 reconcile "$work/large.json" --json
grep -q '"calculated_closing":10.24' "$work/result.out"
grep -q '"checkpoints":1024,"mismatches":0,"reconciled":true' "$work/result.out"
test "$(grep -o '"id":' "$work/result.out" | wc -l)" -eq 1024
test "$(wc -c < "$work/result.out")" -gt 16384
cp "$work/result.out" "$work/large.expected"
expect 0 reconcile "$work/large.json"
grep -qx 'Transactions: 1024' "$work/result.out"
grep -qx 'entry-1023: amount=0.01; balance=10.24; expected=10.24; difference=0' "$work/result.out"
expect 2 reconcile "$work/too-many.json"
test ! -s "$work/result.out"
grep -q 'At most 1024' "$work/result.err"
expect 2 reconcile "$work/late-duplicate.json" --json
test ! -s "$work/result.out"
grep -q 'Duplicate transaction ID: entry-0' "$work/result.err"
for bad in '{' '{}' 'null'; do
  printf '%s' "$bad" > "$work/bad.json"
  expect 2 reconcile "$work/bad.json"
  test ! -s "$work/result.out"
done
printf '\377' > "$work/bad.json"
expect 2 reconcile "$work/bad.json"
grep -q 'UTF-8' "$work/result.err"
printf '%262145s' '' > "$work/oversized.json"
expect 3 reconcile "$work/oversized.json"
expect 3 reconcile - < "$work/oversized.json"
expect 3 reconcile "$work/missing.json"
expect 2
expect 2 reconcile
expect 2 reconcile "$work/exact.json" --other
expect 0 --help
grep -q '^Usage:' "$work/result.out"
if [ -e /dev/full ]; then
  code=0
  invoke reconcile examples/tools/ledger/discrepancy.json > /dev/full 2> "$work/write.err" || code=$?
  test "$code" = 4
fi
phase=installed
(cd examples/tools/ledger; "$panack" pack --output "$work/ledger.tar.gz") > "$work/pack.log" 2>&1
mkdir "$work/unpacked" "$work/home" "$work/elsewhere"
tar -xzf "$work/ledger.tar.gz" -C "$work/unpacked"
test -f "$work/unpacked/balanced.json"
env HOME="$work/home" "$panack" install --path "$work/unpacked" --offline > "$work/install.log" 2>&1
mv "$work/unpacked" "$work/moved-source"
(cd "$work/elsewhere"; env HOME="$work/home" "$panack" ledger reconcile "$work/moved-source/balanced.json") > "$work/installed.out"
cmp "$work/balanced.expected" "$work/installed.out"
code=0
(cd "$work/elsewhere"; env HOME="$work/home" "$panack" ledger reconcile "$work/moved-source/discrepancy.json" --json) > "$work/installed.out" || code=$?
test "$code" = 1
cmp "$work/discrepancy.expected" "$work/installed.out"
env HOME="$work/home" "$panack" ledger reconcile "$work/large.json" --json > "$work/installed-large.out"
cmp "$work/large.expected" "$work/installed-large.out"
cp "$work/exact.json" "$work/elsewhere/λ ledger.json"
(cd "$work/elsewhere"; env HOME="$work/home" "$panack" ledger reconcile 'λ ledger.json' --json) > "$work/installed.out"
cmp "$work/exact.expected" "$work/installed.out"
printf 'Ledger: exact arithmetic, checkpoints, strict input, bounds, source/saved and installed relocation passed.\n'
