#!/bin/sh
# Focused review-cache correctness. Every invocation executes the real explorer.
set -eu
root=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-explain-reuse.XXXXXX")
trap 'rc=$?; if [ "$rc" != 0 ]; then cat "$work/errors" >&2; fi; rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir "$work/cache" "$work/source"
cp -R src/stdlib "$work/stdlib"
cp build/explain/explorer.bc "$work/explorer.bc"
cp bootstrap/compiler-v10.bc "$work/compiler.bc"
cp panack-vm "$work/vm"
export PANACKELTY_BOOTSTRAP_ROOT="$work/source" PANACKELTY_STDLIB_PATH="$work/stdlib"
export PANACKELTY_EXPLAIN_CACHE_DIR="$work/cache" PANACKELTY_EXPLORER_PATH="$work/explorer.bc"
export PANACKELTY_COMPILER_PATH="$work/compiler.bc" PANACKELTY_VM_PATH="$work/vm" PANACKELTY_EXPLAIN_CACHE_TRACE=1
printf 'import project/helper as helper\nmain(): Void { print(helper.cached_value()) }\n' > "$work/source/main.panack"
printf 'pub pure cached_value(): Nat { 7 }\n' > "$work/source/helper.panack"
run() { printf 'resize\n80\n30\nopen\nopen\nopen\nback\nquit\n' | "$work/vm" run "$work/explorer.bc" "$work/source/main.panack" --function "${1:-main}" > "$work/output" 2> "$work/errors"; }
trace() { grep -q "explain cache: $1" "$work/errors" || { cat "$work/errors"; exit 1; }; }
run; trace stored; cp "$work/output" "$work/fresh"
run; trace hit; cmp "$work/fresh" "$work/output"
(PANACKELTY_EXPLAIN_CACHE=0 run); cmp "$work/fresh" "$work/output"
test ! -s "$work/errors"
printf 'PASS fresh, replay and disabled complete output match\n'
cp "$work/source/helper.panack" "$work/helper.original"
printf 'pub pure cached_value(): Nat { 8 }\n' > "$work/source/helper.panack"
touch -r "$work/helper.original" "$work/source/helper.panack"
run main; trace miss; trace stored
run cached_value; trace miss; trace stored
cp "$work/output" "$work/edited"
run cached_value; trace hit; cmp "$work/edited" "$work/output"
run main; trace miss
printf 'PASS dependency content and selector invalidation\n'
printf 'pub pure cached_value(): Nat { missing_name }\n' > "$work/source/helper.panack"
run; trace miss; ! grep -q 'explain cache: stored' "$work/errors"
grep -q 'Compilation failed' "$work/output"
cp "$work/helper.original" "$work/source/helper.panack"
run; trace miss; trace stored
run; trace hit
# No filename search: an unrelated candidate does not shadow the exact import.
printf 'not a source module\n' > "$work/source/helper"
run; trace hit
printf 'PASS imported error and deterministic import resolution\n'
cp "$work/cache/review-v1.cache" "$work/valid.cache"
for corruption in empty truncated checksum; do
 case "$corruption" in
 empty) : > "$work/cache/review-v1.cache" ;;
 truncated) head -c 45 "$work/valid.cache" > "$work/cache/review-v1.cache" ;;
 checksum) cp "$work/valid.cache" "$work/cache/review-v1.cache"; printf x >> "$work/cache/review-v1.cache" ;;
 esac
 run; trace miss; trace stored; cmp "$work/fresh" "$work/output"
done
printf 'PASS corrupt and incomplete entries fall back\n'
cp "$work/cache/review-v1.cache" "$work/cache-target"
rm "$work/cache/review-v1.cache"
ln -s "$work/cache-target" "$work/cache/review-v1.cache"
run; trace miss; ! grep -q 'explain cache: stored' "$work/errors"
cmp "$work/valid.cache" "$work/cache-target"
rm "$work/cache/review-v1.cache"
cp "$work/cache-target" "$work/cache/review-v1.cache"
(unset PANACKELTY_STDLIB_PATH; if run; then exit 1; fi; ! grep -q 'explain cache: hit' "$work/errors")
printf 'PASS linked cache refusal and missing library configuration\n'
cp "$work/source/helper.panack" "$work/helper.target"
rm "$work/source/helper.panack"
ln -s "$work/helper.target" "$work/source/helper.panack"
if run; then echo 'linked source unexpectedly accepted' >&2; exit 1; fi
trace miss; ! grep -q 'explain cache: stored' "$work/errors"
grep -q 'symbolic link' "$work/errors"
rm "$work/source/helper.panack"
cp "$work/helper.target" "$work/source/helper.panack"
run; trace hit
printf '\n// changed stdlib\n' >> "$work/stdlib/core.panack"
run; trace miss; trace stored
printf 'PASS symlink refusal and standard-library invalidation\n'
# Tool identity changes can be observed without executing a modified tool.
printf '\nchanged identity\n' >> "$work/compiler.bc"
run; trace miss; trace stored
cp "$work/compiler.bc" "$work/other-compiler.bc"
(PANACKELTY_COMPILER_PATH="$work/other-compiler.bc" run); trace miss; trace stored
printf 'PASS exact tool bytes and tool path invalidation\n'
rm "$work/cache/review-v1.cache"
run & left=$!
# Separate output files for concurrent publication; never share test captures.
(printf 'resize\n80\n30\nquit\n' | "$work/vm" run "$work/explorer.bc" "$work/source/main.panack" --function main > "$work/concurrent.out" 2> "$work/concurrent.err") & right=$!
wait "$left"; wait "$right"
run; trace hit
printf 'PASS concurrent atomic publication\n'
mkdir "$work/moved"
cp "$work/source/main.panack" "$work/source/helper.panack" "$work/moved/"
PANACKELTY_BOOTSTRAP_ROOT="$work/moved" sh -c 'printf "resize\n80\n30\nquit\n" | "$PANACKELTY_VM_PATH" run "$PANACKELTY_EXPLORER_PATH" "$PANACKELTY_BOOTSTRAP_ROOT/main.panack" --function main' > "$work/moved.out" 2> "$work/errors"
trace miss; trace stored
printf 'PASS relocated project invalidation\n'
# The miss marker follows capture of the original tool identities.
# Change an identity while the real compiler workload prepares its review.
rm "$work/cache/review-v1.cache"
(export PANACKELTY_BOOTSTRAP_ROOT="$root"; printf 'resize\n80\n30\nquit\n' | "$work/vm" run "$work/explorer.bc" "$root/src/compiler/main.panack" --function prior_index > "$work/changing.out" 2> "$work/changing.err") & preparing=$!
attempt=0
while ! grep -q 'explain cache: miss' "$work/changing.err"; do
 attempt=$((attempt + 1))
 if [ "$attempt" -ge 500 ] || ! kill -0 "$preparing" 2>/dev/null; then
  cat "$work/changing.err" >&2
  wait "$preparing" || :
  exit 1
 fi
 sleep 0.02
done
printf '\nchanged during preparation\n' >> "$work/compiler.bc"
wait "$preparing"
grep -q 'Project compiles' "$work/changing.out"
test ! -e "$work/cache/review-v1.cache"
printf 'PASS changed tool identity during preparation prevents publication\n'
