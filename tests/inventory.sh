#!/bin/sh
set -eu
make native package-tool
root=$(pwd -P)
work=$(mktemp -d "$root/build/inventory.XXXXXX")
phase=setup
cleanup() {
  status=$?
  if [ "$status" != 0 ]; then
    printf 'Inventory failed: %s\n' "$phase" >&2
    for file in "$work"/*.log "$work"/*.err "$work"/*.out; do
      [ ! -f "$file" ] || { printf '%s\n' "$file" >&2; tail -10 "$file" >&2; }
    done
  fi
  chmod -R u+rwX "$work"
  rm -r "$work"
  return "$status"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
panack="$root/bin/panack"
vm="$root/panack-vm"
project="$root/examples/tools/inventory/panack.json"
phase=compile
"$panack" compile --project "$project" -o "$work/inventory.bc" > "$work/compile.log" 2>&1
mkdir "$work/probe"
cp examples/tools/inventory/src/*.panack "$work/probe/"
cp tests/fixtures/inventory/contracts.panack "$work/probe/main.panack"
"$panack" compile "$work/probe/main.panack" -o "$work/contracts.bc" >> "$work/compile.log" 2>&1
"$panack" run "$work/probe/main.panack" > "$work/contracts-source.out"
cp tests/fixtures/inventory/cleanup.panack "$work/probe/main.panack"
"$panack" compile "$work/probe/main.panack" -o "$work/cleanup.bc" >> "$work/compile.log" 2>&1
for name in inventory contracts cleanup; do "$vm" check "$work/$name.bc" > /dev/null; done
"$panack" run "$work/contracts.bc" > "$work/contracts-saved.out"
printf 'Inventory contracts passed\n' > "$work/expected"
cmp "$work/expected" "$work/contracts-source.out"
cmp "$work/expected" "$work/contracts-saved.out"
mkdir "$work/tree" "$work/tree/sub dir"
printf abc > "$work/tree/a"
printf '\000\377\001' > "$work/tree/sub dir/λ.bin"
: > "$work/tree/empty"
"$panack" run "$work/cleanup.bc" "$work/tree/a" > "$work/cleanup.out"
grep -qx 'Inventory cleanup passed' "$work/cleanup.out"
invoke() {
  if [ "$mode" = source ]; then "$panack" run --project "$project" "$@"
  else "$panack" run "$work/inventory.bc" "$@"; fi
}
expect() {
  wanted=$1; shift; code=0
  invoke "$@" > "$work/result.out" 2> "$work/result.err" || code=$?
  test "$code" = "$wanted" || { echo "expected $wanted, got $code" >&2; exit 1; }
}
for mode in source saved; do
  phase="$mode-snapshot"
  expect 0 snapshot "$work/tree" "$work/$mode"
  grep -qx 'Snapshot published: 3 files' "$work/result.out"
  grep -q 'ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad' "$work/$mode/snapshot.json"
  grep -q 'e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855' "$work/$mode/snapshot.json"
  expect 0 diff "$work/$mode/snapshot.json" "$work/$mode/snapshot.json"
  grep -qx 'Added: 0; removed: 0; changed: 0' "$work/result.out"
done
cmp "$work/source/snapshot.json" "$work/saved/snapshot.json"
phase=chunks
mkdir "$work/chunks"
dd if=/dev/zero of="$work/chunks/data" bs=65536 count=2 2>/dev/null
printf tail >> "$work/chunks/data"
expect 0 snapshot "$work/chunks" "$work/chunk-snapshot"
expected_hash=$(shasum -a 256 "$work/chunks/data" | cut -d ' ' -f 1)
grep -q "$expected_hash" "$work/chunk-snapshot/snapshot.json"
phase=changes

printf xyz > "$work/tree/a"
rm "$work/tree/empty"
printf new > "$work/tree/new"
expect 0 snapshot "$work/tree" "$work/after"
expect 1 diff "$work/source/snapshot.json" "$work/after/snapshot.json" --json
printf '{"version":1,"added":["new"],"removed":["empty"],"changed":["a"]}\n' > "$work/expected"
cmp "$work/expected" "$work/result.out"
expect 1 diff "$work/source/snapshot.json" "$work/after/snapshot.json"
printf 'Added: 1; removed: 1; changed: 1\n+ new\n- empty\n~ a\n' > "$work/expected"
cmp "$work/expected" "$work/result.out"
phase=publication
cp "$work/after/snapshot.json" "$work/original"
find "$work" -maxdepth 1 -type d | sort > "$work/directories-before"
expect 3 snapshot "$work/tree" "$work/after"
cmp "$work/original" "$work/after/snapshot.json"
find "$work" -maxdepth 1 -type d | sort > "$work/directories-after"
cmp "$work/directories-before" "$work/directories-after"
expect 3 snapshot "$work/tree" "$work/missing/destination"
phase=exclusions
ln -s a "$work/tree/link"
expect 3 snapshot "$work/tree" "$work/rejected"
test ! -e "$work/rejected"
expect 0 snapshot "$work/tree" "$work/excluded" --exclude link --exclude 'sub dir'
expect 2 diff "$work/excluded/snapshot.json" "$work/after/snapshot.json"
test ! -s "$work/result.out"
rm "$work/tree/link"
mkfifo "$work/tree/pipe"
expect 3 snapshot "$work/tree" "$work/rejected"
expect 0 snapshot "$work/tree" "$work/without-pipe" --exclude pipe
rm "$work/tree/pipe"
ln -s "$work/tree" "$work/root-link"
expect 3 snapshot "$work/root-link" "$work/rejected"
expect 2 snapshot "$work/tree" "$work/rejected" --exclude a --exclude a
expect 2 snapshot "$work/tree" "$work/rejected" --exclude ../a
expect 2 snapshot "$work/tree" "$work/rejected" --exclude
phase=failures
for bad in '{' '{}' 'null'; do
  printf '%s' "$bad" > "$work/bad.json"
  expect 2 diff "$work/bad.json" "$work/after/snapshot.json"
  test ! -s "$work/result.out"
done
expect 3 diff "$work/missing.json" "$work/after/snapshot.json"
expect 2
expect 2 unknown a b
expect 0 --help
printf x > "$work/tree/unreadable"
chmod 000 "$work/tree/unreadable"
if [ "$(id -u)" != 0 ]; then expect 3 snapshot "$work/tree" "$work/rejected"; fi
chmod 600 "$work/tree/unreadable"
rm "$work/tree/unreadable"
badname=$(printf 'bad\nname')
: > "$work/tree/$badname"
expect 3 snapshot "$work/tree" "$work/rejected"
rm "$work/tree/$badname"
phase=bounds
mkdir "$work/many"
i=0
padding=$(printf "%0220d" 0)
while [ "$i" -lt 256 ]; do : > "$work/many/$padding-$i"; i=$((i + 1)); done
expect 0 snapshot "$work/many" "$work/many-snapshot"
test "$(wc -c < "$work/many-snapshot/snapshot.json")" -gt 65536
expect 0 diff "$work/many-snapshot/snapshot.json" "$work/many-snapshot/snapshot.json" --json
: > "$work/many/extra"
expect 3 snapshot "$work/many" "$work/rejected"
grep -q '256 files' "$work/result.err"
mkdir "$work/deep"
folder="$work/deep"
i=0
while [ "$i" -lt 16 ]; do folder="$folder/d"; mkdir "$folder"; i=$((i + 1)); done
: > "$folder/file"
expect 0 snapshot "$work/deep" "$work/deep-snapshot"
mkdir "$folder/d"
expect 3 snapshot "$work/deep" "$work/rejected"
grep -q '16 directory' "$work/result.err"
mkdir "$work/large"
dd if=/dev/zero of="$work/large/file" bs=1 count=1 seek=8388608 2>/dev/null
expect 3 snapshot "$work/large" "$work/rejected"
grep -q '8 MiB' "$work/result.err"
phase=aggregate-bounds
rm "$work/large/file"
i=0
while [ "$i" -lt 4 ]; do
  dd if=/dev/zero of="$work/large/file-$i" bs=8388608 count=1 2>/dev/null
  i=$((i + 1))
done
expect 0 snapshot "$work/large" "$work/total-limit"
printf x > "$work/large/z-extra"
expect 3 snapshot "$work/large" "$work/rejected"
grep -q '32 MiB' "$work/result.err"
mkdir "$work/entries"
i=0
while [ "$i" -lt 4097 ]; do : > "$work/entries/file-$i"; i=$((i + 1)); done
expect 3 snapshot "$work/entries" "$work/rejected"
grep -q '4096 directory entries' "$work/result.err"
printf '%1048577s' '' > "$work/oversized.json"
expect 3 diff "$work/oversized.json" "$work/after/snapshot.json"
test ! -s "$work/result.out"
if [ -e /dev/full ]; then

  code=0
  invoke diff "$work/source/snapshot.json" "$work/after/snapshot.json" > /dev/full 2> "$work/write.err" || code=$?
  test "$code" = 4
  code=0
  invoke snapshot "$work/tree" "$work/committed" > /dev/full 2> "$work/write.err" || code=$?
  test "$code" = 4
  test -s "$work/committed/snapshot.json"
fi
phase=installed
(cd examples/tools/inventory; "$panack" pack --output "$work/inventory.tar.gz") > "$work/pack.log" 2>&1
mkdir "$work/unpacked" "$work/home" "$work/elsewhere"
tar -xzf "$work/inventory.tar.gz" -C "$work/unpacked"
env HOME="$work/home" "$panack" install --path "$work/unpacked" --offline > "$work/install.log" 2>&1
mv "$work/unpacked" "$work/moved-source"
(cd "$work/elsewhere"; env HOME="$work/home" "$panack" file-inventory snapshot "$work/tree" "$work/installed") > "$work/installed.out"
cmp "$work/after/snapshot.json" "$work/installed/snapshot.json"
(cd "$work/elsewhere"; env HOME="$work/home" "$panack" file-inventory diff "$work/after/snapshot.json" "$work/installed/snapshot.json") > "$work/installed.out"
grep -qx 'Added: 0; removed: 0; changed: 0' "$work/installed.out"
(cd "$work"; env HOME="$work/home" "$panack" file-inventory snapshot tree relative-snapshot) > "$work/relative.out"
cmp "$work/after/snapshot.json" "$work/relative-snapshot/snapshot.json"
printf 'Inventory: schema, content changes, bounds, cleanup, source/saved and installed relocation passed.\n'
