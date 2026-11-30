#!/bin/sh
# A real fixture toolchain: one declaration, one wrapper and one implementation.
# No compiler query table is patched and no test operation enters the product.
set -eu
root=$(pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-native-extension.XXXXXX")
trap 'rm -r "$work"' EXIT HUP INT TERM
mkdir -p "$work/project/tests"
cp -R src bootstrap scripts "$work/project/"
cp Makefile VERSION "$work/project/"
cp tests/profile_command.sh "$work/project/tests/"
cp -R tests/unit "$work/project/tests/"
cd -P "$work/project"
awk '
  /pub pure native_contracts\(\)/ { declarations=1 }
  declarations && /^  \[$/ {
    print
    print "    NativeContract(\"http_stream_probe\", [\"Nat\"], NativeFallible(\"Bytes\", \"Str\"), false,"
    print "      [NativeOwner(\"network/native_contract_probe.panack\", \"probe\")],"
    print "      \"http_stream_call\", \"BUILTIN_ORDINARY\", \"read\", \"http_transport\"),"
    declarations=0; next
  }
  { print }
' src/compiler/native_contracts.panack > "$work/declarations"
mv "$work/declarations" src/compiler/native_contracts.panack
cat > src/stdlib/network/native_contract_probe.panack <<'SOURCE'
pub probe(value: Nat): Result[Bytes, Str] { http_stream_probe(value) }
SOURCE
# The callback exists already; add only its implementation, not registration.
awk '
  /^Value \*http_stream_call\(/ { implementation=1 }
  implementation && /^\{$/ {
    print
    print "    if (!strcmp(name, \"http_stream_probe\")) {"
    print "        if (arguments[0]->kind != V_NAT) return stream_error(\"invalid probe argument\");"
    print "        Value *bytes = value_data(V_BYTES, (const uint8_t *)\"proof\", 5);"
    print "        Value *result = named_value(V_VARIANT, \"Ok\", NULL, &bytes, 1);"
    print "        release(bytes);"
    print "        return result;"
    print "    }"
    implementation=0; next
  }
  { print }
' src/vm/http_transport.c > "$work/transport"
mv "$work/transport" src/vm/http_transport.c
export PANACKELTY_BOOTSTRAP_ROOT="$PWD" PANACKELTY_STDLIB_PATH="$PWD/src/stdlib"
# Build from the old include, emit the new registry and rebuild through the
# public target. Its initial VM does not know the probe; execution below proves
# regeneration also rebuilt the VM. The root VM only compiles the new compiler.
make native > "$work/initial-native.log" 2>&1 || { cat "$work/initial-native.log"; exit 1; }
# Make's timestamp resolution must not decide whether registration is current.
# Future-date both stale outputs so the proof also covers clock skew.
touch -t 203001010000 build/vm/builtins.o panack-vm
make native-registry-write > "$work/native.log" 2>&1 || { cat "$work/native.log"; exit 1; }
"$root/panack-vm" run bootstrap/compiler-v9.bc compile src/compiler/main.panack -o "$work/compiler.bc" > "$work/compiler.log"
cat > proof.panack <<'SOURCE'
import stdlib/network/native_contract_probe as fixture
main(): Void {
  match fixture.probe(7) {
    Ok(value) => { print(value.decode_utf8()) },
    Error(message) => { print(message) }
  }
}
SOURCE
./panack-vm run "$work/compiler.bc" run proof.panack > "$work/source.out"
./panack-vm run "$work/compiler.bc" compile proof.panack -o "$work/proof.bc" > "$work/compile.log"
./panack-vm run "$work/compiler.bc" check "$work/proof.bc" > "$work/panack-check.log"
./panack-vm check "$work/proof.bc" > "$work/native-check.log"
./panack-vm run "$work/proof.bc" > "$work/bytecode.out"
printf 'proof\n' > "$work/expected"
cmp "$work/expected" "$work/source.out"
cmp "$work/expected" "$work/bytecode.out"
echo 'Native extension proof passed: one declaration, wrapper and implementation; source, both verifiers and saved bytecode.'

make native-module-build > "$work/normal-build.log" 2>&1 || { cat "$work/normal-build.log"; exit 1; }
build/vm/test_modules network-io > "$work/normal-network.log" 2>&1 || { cat "$work/normal-network.log"; exit 1; }
echo 'Unmodified generated registry passed native networking contracts.'

# A supported identifier can still select the wrong operation. Swap equal-arity
# read/close dispatch in the maintained declarations, then require the native
# HTTP behaviour tests to reject the generated result.
sed 's/BUILTIN_HTTP_STREAM_READ/BUILTIN_SWAP_TEMP/g; s/BUILTIN_HTTP_STREAM_CLOSE/BUILTIN_HTTP_STREAM_READ/g; s/BUILTIN_SWAP_TEMP/BUILTIN_HTTP_STREAM_CLOSE/g' src/compiler/native_contracts.panack > "$work/swapped"
mv "$work/swapped" src/compiler/native_contracts.panack
if sh scripts/native_registry.sh --check > "$work/stale.log" 2>&1; then
    echo 'stale native registry was accepted' >&2; exit 1
fi
grep -q 'native registry is stale' "$work/stale.log"
sh scripts/native_registry.sh --write
make native-module-build > "$work/mutation-build.log" 2>&1 || { cat "$work/mutation-build.log"; exit 1; }
ulimit -c 0
if build/vm/test_modules network-io > "$work/mutation.log" 2>&1; then
    echo 'swapped native dispatch was accepted' >&2; exit 1
fi
grep -q 'typed_stream_execution' "$work/mutation.log"
echo 'Stale registry and swapped async dispatch mutations rejected.'
