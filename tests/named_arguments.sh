#!/bin/sh
set -eu
work=$(mktemp -d build/named-arguments-cache.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
compiler=${PANACK_TEST_COMPILER:-bootstrap/compiler-v10.bc}
export PANACKELTY_STDLIB_PATH="$PWD/src/stdlib"
export PANACKELTY_VM_PATH="$PWD/panack-vm"
case "$compiler" in
    /*) export PANACKELTY_COMPILER_PATH="$compiler" ;;
    *) export PANACKELTY_COMPILER_PATH="$PWD/$compiler" ;;
esac
mkdir "$work/project" "$work/cache"
chmod 700 "$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR="$PWD/$work/cache" PANACKELTY_COMPILE_CACHE_TRACE=1
export PANACKELTY_COMPILE_CODE_CACHE=1
cat > "$work/project/library.panack" <<'SOURCE'
pub record Item { value: Nat }
pure increment(value: Nat): Nat { value + 1 }
pub pure total(first: Nat, second: Nat = increment(first)): Nat { first + second }
pub pure read({ value }: Item): Nat { value }
SOURCE
cat > "$work/project/main.panack" <<'SOURCE'
import "library.panack" as library
main(): Void {
  print(library.total(first: 1))
  print(library.read({ value: 7 }))
}
SOURCE
compile() {
    if ! ./panack-vm run "$compiler" --local-compile-cache compile "$work/project/main.panack" -o "$work/$1.bc" > "$work/$1.out" 2> "$work/$1.err"; then
        cat "$work/$1.err" >&2
        return 1
    fi
}
verify() {
    ./panack-vm run "$work/$1.bc" > "$work/actual"
    printf '%s\n7\n' "$2" > "$work/expected"
    cmp "$work/actual" "$work/expected"
}
compile cold
compile warm
cmp "$work/cold.bc" "$work/warm.bc"
verify warm 3
grep -q 'compile cache: hit' "$work/warm.err"
printf '\n// Rebind caller against cached declaration metadata.\n' >> "$work/project/main.panack"
compile caller
verify caller 3
grep -q 'compile cache: typed function hits ' "$work/caller.err"
if grep -q 'compile cache: typed function hits 0' "$work/caller.err"; then
    echo 'Named arguments test did not reuse code modules' >&2
    exit 1
fi
sed 's/first/base/g' "$work/project/library.panack" > "$work/changed"
mv "$work/changed" "$work/project/library.panack"
if compile old-label; then
    echo 'Changed parameter label accepted through a stale cache' >&2
    exit 1
fi
grep -q 'unknown named argument' "$work/old-label.err"
sed 's/first:/base:/' "$work/project/main.panack" > "$work/changed"
mv "$work/changed" "$work/project/main.panack"
compile renamed
verify renamed 3
sed 's/value + 1/value + 2/' "$work/project/library.panack" > "$work/changed"
mv "$work/changed" "$work/project/library.panack"
compile changed-default
verify changed-default 4
sed 's/library.read({ value: 7 })/library.read(value: { value: 7 })/' "$work/project/main.panack" > "$work/changed"
mv "$work/changed" "$work/project/main.panack"
if compile destructured-label; then
    echo 'Cached destructured parameter incorrectly exposed a label' >&2
    exit 1
fi
grep -q 'unknown named argument' "$work/destructured-label.err"
printf '%s\n' 'Named/default arguments and destructured parameters preserve cache contracts: ok'
