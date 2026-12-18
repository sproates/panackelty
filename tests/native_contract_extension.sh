#!/bin/sh
# A fixture toolchain with ordinary and pure declarations, wrappers and implementations.
# Only the isolated copy receives the fixture declarations and v10 backend contracts.
set -eu
unset PANACKELTY_EXPERIMENTAL_TYPED PANACKELTY_COMPILE_CACHE_DIR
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
    print "    NativeContract(\"http_stream_probe\", [\"Nat\"], NativeFallible(\"Bytes\", \"Str\"), false, false,"
    print "      [NativeOwner(\"network/native_contract_probe.panack\", \"probe\")],"
    print "      \"http_stream_call\", \"BUILTIN_ORDINARY\", \"read\", \"http_transport\"),"
    print "    NativeContract(\"path_probe\", [\"Str\"], NativeValue(\"Str\"), false, true,"
    print "      [NativeOwner(\"network/native_contract_probe.panack\", \"pure_probe\")],"
    print "      \"host_type_call\", \"BUILTIN_ORDINARY\", \"value\", \"host_value\"),"
    print "    NativeContract(\"http_stream_untyped\", [\"Nat\"], NativeFallible(\"Bytes\", \"Str\"), false, false,"
    print "      [NativeOwner(\"network/native_contract_probe.panack\", \"untyped\")],"
    print "      \"http_stream_call\", \"BUILTIN_ORDINARY\", \"read\", \"http_transport\"),"
    print "    NativeContract(\"path_untyped\", [\"Str\"], NativeValue(\"Str\"), false, true,"
    print "      [NativeOwner(\"network/native_contract_probe.panack\", \"pure_untyped\")],"
    print "      \"host_type_call\", \"BUILTIN_ORDINARY\", \"value\", \"host_value\"),"
    declarations=0; next
  }
  { print }
' src/compiler/native_contracts.panack > "$work/declarations"
mv "$work/declarations" src/compiler/native_contracts.panack
cat > src/stdlib/network/native_contract_probe.panack <<'SOURCE'
pub probe(value: Nat): Result[Bytes, Str] { http_stream_probe(value) }
pub pure pure_probe(value: Str): Str { path_probe(value) }
pub untyped(value: Nat): Result[Bytes, Str] { http_stream_untyped(value) }
pub pure pure_untyped(value: Str): Str { path_untyped(value) }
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
awk '
  /^Value \*host_type_call\(/ { implementation=1 }
  implementation && /^\{$/ {
    print
    print "    if (!strcmp(name, \"path_probe\")) {"
    print "        REQUIRE(a[0]->kind == V_STR, \"invalid pure probe argument\");"
    print "        return value_data(V_STR, a[0]->as.bytes.data, a[0]->as.bytes.length);"
    print "    }"
    implementation=0; next
  }
  { print }
' src/vm/host_types.c > "$work/host-types"
mv "$work/host-types" src/vm/host_types.c
# Only the positive pair has a lowering rule. Both pairs have the same
# signatures, wrapper ownership and generated callback registration.
sed -e '/^pure typed_http_name(name: Str): Bool {/a\
  if name == "http_stream_probe" { return true }
' -e '/^pure typed_scalar_helper(name: Str): Bool {/a\
  if name == "path_probe" { return true }
' -e 's/"path_join", "path_suffix"/"path_probe", "path_join", "path_suffix"/' \
    src/bytecode/typed_body_codec.panack > "$work/codec"
mv "$work/codec" src/bytecode/typed_body_codec.panack
export PANACKELTY_VM_PATH="$PWD/panack-vm"
export PANACKELTY_BOOTSTRAP_ROOT="$PWD" PANACKELTY_STDLIB_PATH="$PWD/src/stdlib"
# Build from the old include, emit the new registry and rebuild through the
# public target. Its initial VM does not know the probe; execution below proves
# regeneration also rebuilt the VM. The root VM only compiles the new compiler.
make native > "$work/initial-native.log" 2>&1 || { cat "$work/initial-native.log"; exit 1; }
# Make's timestamp resolution must not decide whether registration is current.
# Future-date both stale outputs so the proof also covers clock skew.
touch -t 203001010000 build/vm/builtins.o panack-vm
make native-registry-write > "$work/native.log" 2>&1 || { cat "$work/native.log"; exit 1; }
"$root/panack-vm" run bootstrap/compiler-v10.bc compile src/compiler/main.panack -o "$work/compiler.bc" > "$work/compiler.log"
cat > proof.panack <<'SOURCE'
import stdlib/network/native_contract_probe as fixture
main(): Void {
  match fixture.probe(7) {
    Ok(value) => { print(value.decode_utf8()) },
    Error(message) => { print(message) }
  }
  print(fixture.pure_probe("pure proof"))
}
SOURCE
# Declarations alone cannot grant typed execution, even for a pure function.
for name in http_stream_untyped path_untyped; do
    case "$name" in
        http_stream_untyped) sed 's/fixture.probe(/fixture.untyped(/' proof.panack ;;
        path_untyped) sed 's/fixture.pure_probe(/fixture.pure_untyped(/' proof.panack ;;
    esac > rejected.panack
    if ./panack-vm run "$work/compiler.bc" compile rejected.panack -o "$work/rejected.bc" > "$work/rejected.log" 2>&1; then
        echo "typed compiler accepted $name without a contract" >&2; exit 1
    fi
    grep -Fq "unsupported typed native call: $name" "$work/rejected.log" || { cat "$work/rejected.log"; exit 1; }
    test ! -e "$work/rejected.bc"
done
./panack-vm run "$work/compiler.bc" compile proof.panack -o "$work/proof.bc" > "$work/compile.log"
test "$(od -An -tu1 -j9 -N2 "$work/proof.bc" | awk 'NF {print $1, $2}')" = '0 10'

# Check each operation in isolation so one rejection cannot mask the other.
for name in http_stream_probe path_probe; do
    case "$name" in
        http_stream_probe) sed '/print(fixture.pure_probe/d' proof.panack ;;
        path_probe) sed '/match fixture.probe/,/^  }/d' proof.panack ;;
    esac > single.panack
    ./panack-vm run "$work/compiler.bc" compile single.panack -o "$work/$name.bc" > "$work/single.log"
    if ./panack-vm check "$work/$name.bc" > "$work/unsupported.log" 2>&1; then
        echo "VM accepted $name without a typed contract" >&2; exit 1
    fi
    grep -Fq 'unsupported typed execution profile' "$work/unsupported.log" || { cat "$work/unsupported.log"; exit 1; }
done

# Reuse the exact Nat -> Result[Bytes,Str] schema without changing dispatch.
sed '/^int typed_http_native(const char \*name)$/,/^}/s/    static const char \*const names/    if (!strcmp(name, "http_stream_probe")) name = "http_stream_read";\
    static const char *const names/' src/vm/typed_native.c > "$work/typed-native"
mv "$work/typed-native" src/vm/typed_native.c
sed 's/"path_join", "path_suffix"/"path_probe", "path_join", "path_suffix"/' src/vm/verify.c > "$work/verify"
mv "$work/verify" src/vm/verify.c
make native > "$work/typed-build.log" 2>&1 || { cat "$work/typed-build.log"; exit 1; }
./panack-vm run "$work/compiler.bc" run proof.panack > "$work/source.out"
rm proof.panack single.panack rejected.panack src/stdlib/network/native_contract_probe.panack
printf 'ok\n' > "$work/ok"
for name in http_stream_probe path_probe; do
    ./panack-vm check "$work/$name.bc" > "$work/single-check.log"
    cmp "$work/ok" "$work/single-check.log"
done
./panack-vm run "$work/compiler.bc" check "$work/proof.bc" > "$work/panack-check.log"
./panack-vm check "$work/proof.bc" > "$work/native-check.log"
cmp "$work/ok" "$work/panack-check.log"
cmp "$work/ok" "$work/native-check.log"
./panack-vm disasm "$work/proof.bc" > "$work/listing"
grep -Fq '|TYPED_HTTP_CALL|"http_stream_probe"|arity=1|' "$work/listing"
grep -Fq '|CALL|"path_probe"|arity=1' "$work/listing"
./panack-vm run "$work/proof.bc" > "$work/bytecode.out"
printf 'proof\npure proof\n' > "$work/expected"
cmp "$work/expected" "$work/source.out"
cmp "$work/expected" "$work/bytecode.out"
echo 'Native extension proof passed: ordinary/pure declarations, wrappers and implementations; source, compiler and VM checks, and saved v10 execution.'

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
