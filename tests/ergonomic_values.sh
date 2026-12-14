#!/bin/sh
set -eu
work=$(mktemp -d build/ergonomic-values-cache.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
compiler=${PANACK_TEST_COMPILER:-bootstrap/compiler-v10.bc}
export PANACKELTY_STDLIB_PATH="$PWD/src/stdlib"
export PANACKELTY_VM_PATH="$PWD/panack-vm"
mkdir "$work/project" "$work/cache"
chmod 700 "$work/cache"
case "$compiler" in
    /*) export PANACKELTY_COMPILER_PATH="$compiler" ;;
    *) export PANACKELTY_COMPILER_PATH="$PWD/$compiler" ;;
esac
export PANACKELTY_COMPILE_CACHE_DIR="$PWD/$work/cache" PANACKELTY_COMPILE_CACHE_TRACE=1
export PANACKELTY_COMPILE_CODE_CACHE=1
cp tests/functional/cases/ergonomic_values/library.panack "$work/project/library.panack"
cat > "$work/project/main.panack" <<'SOURCE'
import "library.panack" as library
main(): Void {
  item: library.Item = { number: library.choose(None()), label: "cache" }
  print(item.label)
  print(item.number)
  print(library.factory()(3))
}
SOURCE
compile() {
    ./panack-vm run "$compiler" --local-compile-cache compile "$work/project/main.panack" -o "$work/$1.bc" > "$work/$1.out" 2> "$work/$1.err"
}
compile cold
compile warm
cmp "$work/cold.bc" "$work/warm.bc"
grep -q 'compile cache: hit' "$work/warm.err"
printf '\n// Rebind against cached imported record and callable signatures.\n' >> "$work/project/main.panack"
compile caller
./panack-vm run "$work/caller.bc" > "$work/actual"
printf 'cache\n9\n4\n' > "$work/expected"
cmp "$work/actual" "$work/expected"
grep -q 'compile cache: code module hits ' "$work/caller.err"
if grep -q 'compile cache: code module hits 0' "$work/caller.err"; then
    echo 'Value ergonomics test did not reuse code modules' >&2
    exit 1
fi
sed 's/label: Str, number: Nat/number: Nat, label: Str/; s/number ?? 9/number ?? 10/' "$work/project/library.panack" > "$work/changed"
mv "$work/changed" "$work/project/library.panack"
compile changed
./panack-vm run "$work/changed.bc" > "$work/actual"
printf 'cache\n10\n4\n' > "$work/expected"
cmp "$work/actual" "$work/expected"
printf '%s\n' 'Value ergonomics retain cached imports and invalidate changed layout/defaults: ok'

# The concise forms must retain the ordinary lowering, including field order.
# Use one source identity so this comparison isolates syntax, not module names.
cat > "$work/project/equivalent.panack" <<'SOURCE'
record Pair { x: Nat, y: Nat }
pure choose(value: Option[Nat]): Nat { value ?? 4 }
pure pair(): Pair { { y: 2, x: 1 } }
pure increment(value: Nat): Nat { value + 1 }
pure invoke(): Nat { callback = @increment; callback(2) }
main(): Void { print(choose(None())); print(pair().x); print(invoke()) }
SOURCE
./panack-vm run "$compiler" compile "$work/project/equivalent.panack" -o "$work/concise.bc" > "$work/concise.out"
cat > "$work/project/equivalent.panack" <<'SOURCE'
record Pair { x: Nat, y: Nat }
pure choose(value: Option[Nat]): Nat { match value { Some(number) => number, None() => 4 } }
pure pair(): Pair { y = 2; x = 1; Pair(x, y) }
pure increment(value: Nat): Nat { value + 1 }
pure invoke(): Nat { callback = @increment; callback.call(2) }
main(): Void { print(choose(None())); print(pair().x); print(invoke()) }
SOURCE
./panack-vm run "$compiler" compile "$work/project/equivalent.panack" -o "$work/explicit.bc" > "$work/explicit.out"
./panack-vm run "$compiler" disasm "$work/concise.bc" > "$work/concise.disasm"
./panack-vm run "$compiler" disasm "$work/explicit.bc" > "$work/explicit.disasm"
# Bytecode retains local labels. Rename only the three generated labels in
# this fixed fixture; every instruction and all other operands must agree.
sed -E 's/\|\$option[0-9]+$/|number/; s/\|\$record0$/|y/; s/\|\$record1$/|x/' "$work/concise.disasm" > "$work/normalised.disasm"
cmp "$work/normalised.disasm" "$work/explicit.disasm"
./panack-vm run "$work/concise.bc" > "$work/actual"
printf '4\n1\n3\n' > "$work/expected"
cmp "$work/actual" "$work/expected"
printf '%s\n' 'Concise values and calls emit equivalent instructions apart from generated local labels: ok'
