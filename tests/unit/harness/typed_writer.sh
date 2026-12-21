#!/bin/sh
. tests/unit/harness/common.sh
unset PANACKELTY_BOOTSTRAP_ROOT PANACKELTY_EXPERIMENTAL_TYPED
prefix=$work/toolchain
project=$work/project
cache=$work/cache
mkdir -p "$prefix/bin" "$prefix/libexec/panackelty" "$prefix/share/panackelty" "$project" "$cache"
chmod 700 "$cache"
cp bin/panack "$prefix/bin/"
cp panack-vm "$prefix/libexec/panackelty/"
cp build/tools/application-runner "$prefix/libexec/panackelty/application-runner"
cp "${PANACK_TEST_COMPILER:-bootstrap/compiler-v10.bc}" "$prefix/share/panackelty/compiler-v10.bc"
cp build/tools/panack-packages.bc "$prefix/share/panackelty/panack-packages-v1.bc"
cp VERSION "$prefix/share/panackelty/"
cp -R src/stdlib "$prefix/share/panackelty/stdlib"
panack=$prefix/bin/panack
export PANACKELTY_COMPILE_CACHE_DIR=$cache PANACKELTY_COMPILE_CACHE_TRACE=1
cat > "$project/main.panack" <<'SOURCE'
import "value.panack" as value
import stdlib/host as host
main(): Void { print(value.answer()); print(host.arguments().len()) }
SOURCE
printf 'pub pure answer(): Nat { 41 }\n' > "$project/value.panack"
version_is() {
    actual=$(od -An -tu1 -j9 -N2 "$1" | awk 'NF {print $1, $2}')
    [ "$actual" = "0 $2" ] || fail "unexpected artifact version: $actual"
}
case_name=typed-writer-rejects-rollback
capture 0 30 "$panack" --version
contains "$work/stdout" "(bytecode 10)"
capture 2 30 env PANACKELTY_EXPERIMENTAL_TYPED=0 "$panack" --version
contains "$work/stderr" "v9 output has been retired"
capture 2 30 env PANACKELTY_EXPERIMENTAL_TYPED=bad "$panack" --version
contains "$work/stderr" "must be 1 or unset"
capture 2 30 env PANACKELTY_EXPERIMENTAL_TYPED=0 "$panack" compile "$project/main.panack" -o "$work/v9.bc"
test ! -e "$work/v9.bc" || fail "legacy request published output"
capture 0 30 "$panack" compile "$project/main.panack" -o "$work/v10.bc"
version_is "$work/v10.bc" 10
contains "$work/stderr" 'compile cache: miss'
contains "$work/stderr" 'compile cache: stored'
absent "$work/stderr" 'module code hit'
capture 0 30 "$panack" compile "$project/main.panack" -o "$work/warm.bc"
contains "$work/stderr" 'compile cache: source inputs hit'
equal_files "$work/v10.bc" "$work/warm.bc"
capture 0 30 "$panack" check "$project/main.panack"
printf 'ok\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
capture 0 30 "$panack" run "$project/main.panack" first second
printf '41\n2\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
capture 2 30 env PANACKELTY_EXPERIMENTAL_TYPED=0 "$panack" compile "$project/main.panack" -o "$work/rollback.bc"
test ! -e "$work/rollback.bc" || fail "warm rollback request published output"
contains "$work/stderr" 'v9 output has been retired'
# Preserve the current key and recompute the digest over a real legacy artifact.
node - "$cache/compilation-v1.cache" "$work/v9.bc" <<'JS'
const fs = require('node:fs'), crypto = require('node:crypto');
const [cache, file] = process.argv.slice(2);
const artifact = Buffer.from(fs.readFileSync('tests/fixtures/bytecode/minimal-v9.hex','utf8').trim(), 'hex');
fs.writeFileSync(file, artifact);
const key = fs.readFileSync(cache).subarray(0, Buffer.byteLength('PANACK-COMPILE-1\n') + 32);
fs.writeFileSync(cache, Buffer.concat([key, crypto.createHash('sha256').update(artifact).digest(), artifact]));
JS
version_is "$work/v9.bc" 9
capture 0 30 "$panack" compile "$project/main.panack" -o "$work/rebuilt.bc"
contains "$work/stderr" 'compile cache: miss'
equal_files "$work/v10.bc" "$work/rebuilt.bc"
# A numeric handle must never name a resource in the typed table.
cat > "$project/handles.panack" <<'SOURCE'
import stdlib/digest as legacy
import stdlib/digest/sha256 as digest
main(): Void {
  match digest.create() {
    Error(problem) => print(false),
    Ok(context) => {
      print(match legacy.close(1) { Error(problem) => true, Ok(done) => false })
      match legacy.sha256_open() {
        Error(problem) => print(false),
        Ok(handle) => {
          print(match legacy.close(handle) { Error(problem) => false, Ok(done) => true })
          print(match digest.finish(context) { Error(problem) => false, Ok(bytes) => bytes.length() == 32 })
        }
      }
    }
  }
}
SOURCE
capture 0 30 "$panack" compile "$project/handles.panack" -o "$work/handles.bc"
version_is "$work/handles.bc" 10
capture 0 30 "$panack" run "$work/handles.bc"
printf 'true\ntrue\ntrue\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
pass

case_name=typed-writer-edited-and-invalid-inputs
printf 'pub pure answer(): Nat { 42 }\n' > "$project/value.panack"
capture 0 30 "$panack" compile --incremental "$project/main.panack" -o "$work/edited.bc"
version_is "$work/edited.bc" 10
contains "$work/stderr" 'compile cache: miss'
capture 0 30 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile "$project/main.panack" -o "$work/fresh.bc"
equal_files "$work/edited.bc" "$work/fresh.bc"
# Keep one sibling reachable while editing a leaf behind a forwarding module.
# A newly reachable function needs a fresh snapshot, even in a matching module.
reuse=$work/reuse
mkdir "$reuse"
cat > "$reuse/main.panack" <<'SOURCE'
import "left.panack" as left
import "right.panack" as right
main(): Void { print(left.value()); print(right.first()) }
SOURCE
printf 'import "leaf.panack" as leaf\npub pure value(): Nat { leaf.value() }\n' > "$reuse/left.panack"
printf 'pub pure first(): Nat { 11 }\npub pure other(): Nat { 12 }\n' > "$reuse/right.panack"
typed_edit() {
    {
        printf 'pub pure value(): Nat { %s }\n' "$1"
        if [ "$#" -eq 2 ]; then printf 'pure items(): [Nat] { [%s] }\n' "$2"; fi
    } > "$reuse/leaf.panack"
    capture 0 30 "$panack" compile --incremental "$reuse/main.panack" -o "$work/reused.bc"
    cp "$work/stderr" "$work/reuse.trace"
    capture 0 30 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile "$reuse/main.panack" -o "$work/control.bc"
    equal_files "$work/reused.bc" "$work/control.bc"
}
typed_edit 1
contains "$work/reuse.trace" 'typed function hits 0'
typed_edit 2
grep -qx 'compile cache: typed function hits 1' "$work/reuse.trace" || fail 'expected one reused function'
absent "$work/reuse.trace" 'typed replay discarded'
sed 's/right.first()/right.other()/' "$reuse/main.panack" > "$work/change"
mv "$work/change" "$reuse/main.panack"
typed_edit 2
contains "$work/reuse.trace" 'typed replay discarded'
typed_edit 3
contains "$work/reuse.trace" 'typed module hits 2'
grep -qx 'compile cache: typed function hits 1' "$work/reuse.trace" || fail 'expected one reused function'
for file in "$cache"/*.cache.typed; do
    [ -f "$file" ] || fail 'missing typed module cache'
    printf 'truncated' > "$file"
done
typed_edit 4
contains "$work/reuse.trace" 'typed module hits 0'
contains "$work/reuse.trace" 'typed function hits 0'
typed_edit 5
grep -qx 'compile cache: typed function hits 1' "$work/reuse.trace" || fail 'expected one reused function'
# A type inserted before the saved instructions changes their absolute indices.
typed_edit 'items()[0]' 6
contains "$work/reuse.trace" 'typed replay discarded'
typed_edit 'items()[0]' 7
grep -qx 'compile cache: typed function hits 1' "$work/reuse.trace" || fail 'expected one reused function'
# The rejecting caller must still be checked when its callee is unchanged.
printf 'pub first(): Nat { print(11); 11 }\npub other(): Nat { print(12); 12 }\n' > "$reuse/right.panack"
typed_edit 8
cat > "$reuse/main.panack" <<'SOURCE'
import "left.panack" as left
import "right.panack" as right
pure invalid(): Nat { right.other() }
main(): Void { print(left.value()); print(invalid()) }
SOURCE
capture failure 30 "$panack" compile "$reuse/main.panack" -o "$work/invalid.bc"
[ ! -e "$work/invalid.bc" ] || fail 'cached callee bypassed effect checking'
contains "$work/stderr" 'pure'
absent "$work/stderr" 'compile cache: stored'
printf 'pub pure answer(): Nat { "wrong" }\n' > "$project/value.panack"
capture failure 30 "$panack" compile "$project/main.panack" -o "$work/invalid.bc"
[ ! -e "$work/invalid.bc" ] || fail 'invalid source published output'
absent "$work/stderr" 'compile cache: stored'
printf 'pub pure answer(): Nat { 42 }\n' > "$project/value.panack"
pass

case_name=typed-writer-source-map-replay
capture 0 30 "$panack" compile "$project/main.panack" -o "$work/mapped.bc" --source-map "$work/map.bin"
equal_files "$work/fresh.bc" "$work/mapped.bc"
printf 'PANACKMAP1\nlocal-replay-v10\n' > "$work/expected-header"
head -n 2 "$work/map.bin" > "$work/actual-header"
equal_files "$work/expected-header" "$work/actual-header"
capture 0 30 "$panack" locate "$work/mapped.bc" --source "$project/main.panack" --source-map "$work/map.bin" --function main --instruction 0
contains "$work/stdout" 'source-map: lowered'
contains "$work/stdout" 'function: main'
capture 0 30 "$panack" locate "$work/mapped.bc" --source "$project/main.panack" --source-map "$work/map.bin" --function project/value.panack:answer --instruction 0
contains "$work/stdout" 'expression: 42'
capture 0 30 "$panack" locate "$work/mapped.bc" --source "$project/main.panack" --source-map "$work/map.bin" --source-file project/value.panack --source-at 1 26
contains "$work/stdout" 'Source: 42'
contains "$work/stdout" 'CONST|Nat:42'
capture 0 30 "$panack" locate "$work/mapped.bc" --source "$project/main.panack" --source-map "$work/map.bin" --function absent --instruction 0
printf 'source-map: unavailable\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
capture failure 30 "$panack" compile "$project/main.panack" -o "$work/mapped.bc" --source-map "$work/other-map.bin"
[ ! -e "$work/other-map.bin" ] || fail 'existing artifact caused sidecar publication'
capture 2 30 env PANACKELTY_EXPERIMENTAL_TYPED=0 "$panack" locate "$work/mapped.bc" --source "$project/main.panack" --source-map "$work/map.bin" --function main --instruction 0
contains "$work/stderr" 'v9 output has been retired'
printf 'pub pure answer(): Nat { 43 }\n' > "$project/value.panack"
capture failure 30 "$panack" locate "$work/mapped.bc" --source "$project/main.panack" --source-map "$work/map.bin" --function main --instruction 0
contains "$work/stderr" 'cannot validate the compiled artifact'
printf 'pub pure answer(): Nat { 42 }\n' > "$project/value.panack"
cp "$work/map.bin" "$work/stale-map.bin"
printf 'changed' >> "$work/stale-map.bin"
capture failure 30 "$panack" locate "$work/mapped.bc" --source "$project/main.panack" --source-map "$work/stale-map.bin" --function main --instruction 0
contains "$work/stderr" 'cannot validate the source map'
capture failure 30 env PANACKELTY_EXPERIMENTAL_TYPED=1 PANACKELTY_STDLIB_PATH="$prefix/share/panackelty/stdlib" PANACKELTY_VM_PATH=/usr/bin/false "$root/panack-vm" run "$prefix/share/panackelty/compiler-v10.bc" compile "$project/main.panack" -o "$work/rejected.bc" --source-map "$work/rejected-map.bin"
contains "$work/stderr" 'native verification of typed source-map artifact failed'
[ ! -e "$work/rejected.bc" ] && [ ! -e "$work/rejected-map.bin" ] || fail 'inspection failure published output'
capture failure 30 env -u PANACKELTY_VM_PATH PANACKELTY_EXPERIMENTAL_TYPED=1 PANACKELTY_STDLIB_PATH="$prefix/share/panackelty/stdlib" "$root/panack-vm" run "$prefix/share/panackelty/compiler-v10.bc" compile "$project/main.panack" -o "$work/missing-vm.bc" --source-map "$work/missing-vm.map"
contains "$work/stderr" 'require the native VM path'
[ ! -e "$work/missing-vm.bc" ] && [ ! -e "$work/missing-vm.map" ] || fail 'missing inspector published output'
cp "$work/mapped.bc" "$work/changed.bc"
printf 'changed' >> "$work/changed.bc"
capture failure 30 "$panack" locate "$work/changed.bc" --source "$project/main.panack" --source-map "$work/map.bin" --function main --instruction 0
contains "$work/stderr" 'cannot validate the compiled artifact'
mkdir "$work/map-project"
cp "$project/value.panack" "$work/map-project/value.panack"
cat > "$work/map-project/main.panack" <<'SOURCE'
import "value.panack" as value
pure answer(): Nat { 99 }
pure identity[T](item:T):T { item }
main(): Void {
  label = "été 🚀"
  callback = (n:Nat):Nat => n + 1
  print(identity(callback(value.answer())))
  print("MAP MUST NOT EXECUTE")
}
SOURCE
capture 0 30 "$panack" compile "$work/map-project/main.panack" -o "$work/complex.bc" --source-map "$work/complex.map"
absent "$work/stdout" 'MAP MUST NOT EXECUTE'
capture failure 30 "$panack" locate "$work/complex.bc" --source "$work/map-project/main.panack" --source-map "$work/complex.map" --function answer --instruction 0
contains "$work/stderr" 'ambiguous function selector'
capture 0 30 "$panack" locate "$work/complex.bc" --source "$work/map-project/main.panack" --source-map "$work/complex.map" --function main --instruction 0
contains "$work/stdout" 'start: 5:11'
contains "$work/stdout" 'end: 5:18'
capture 0 30 "$panack" locate "$work/complex.bc" --source "$work/map-project/main.panack" --source-map "$work/complex.map" --source-file project/main.panack --source-at 3 30
contains "$work/stdout" '(shared generic body)'
contains "$work/stdout" 'LOAD|'
capture 0 30 "$panack" locate "$work/complex.bc" --source "$work/map-project/main.panack" --source-map "$work/complex.map" --source-file project/main.panack --source-at 6 31
contains "$work/stdout" 'BINARY|operator=+'
capture 0 30 "$panack" locate "$work/complex.bc" --source "$work/map-project/main.panack" --source-map "$work/complex.map" --source-file project/main.panack --source-at 1 1
contains "$work/stdout" 'This import selects a module at compile time'
pass

case_name=typed-writer-resolved-package-cache
mkdir -p "$work/application/src" "$work/library/src"
sed 's/import "value.panack" as value/import library\/api as value/' "$project/main.panack" > "$work/application/src/main.panack"
cp "$project/value.panack" "$work/library/src/api.panack"
version=$(cat VERSION)
cat > "$work/application/panack.json" <<MANIFEST
{"schema":1,"package":"typed.application","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","entry":"main.panack","exports":{},"dependencies":{"library":{"path":"../library"}}}
MANIFEST
cat > "$work/library/panack.json" <<MANIFEST
{"schema":1,"package":"typed.library","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{"api":"api.panack"},"dependencies":{}}
MANIFEST
capture 0 30 "$panack" deps lock --project "$work/application/panack.json"
capture 0 30 "$panack" compile --incremental --project "$work/application/panack.json" -o "$work/package.bc"
version_is "$work/package.bc" 10
capture 0 30 "$panack" compile --incremental --project "$work/application/panack.json" -o "$work/package-warm.bc"
contains "$work/stderr" 'compile cache: hit'
equal_files "$work/package.bc" "$work/package-warm.bc"
capture 0 30 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile --project "$work/application/panack.json" -o "$work/package-fresh.bc"
equal_files "$work/package.bc" "$work/package-fresh.bc"
capture 0 30 "$panack" run --project "$work/application/panack.json" argument
printf '42\n1\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
pass

case_name=opaque-record-tooling
mkdir "$work/opaque"
cat > "$work/opaque/model.panack" <<'SOURCE'
record Private { stamp: Nat }
pub opaque record Box[T] { value: T, hidden: Private }
pub pure make[T](value: T): Box[T] { Box(value, Private(7)) }
impl[T] Box[T] { pub pure read(): T { self.value } }
SOURCE
cat > "$work/opaque/main.panack" <<'SOURCE'
import "model.panack" as model
record Wrapper { value: model.Box[Int] }
main(): Void {
  box = model.make(42)
  print(box)
  print([box])
  print(box.read())
  widened: model.Box[Int] = box
  print(Wrapper(widened))
}
SOURCE
capture 0 30 "$panack" check "$work/opaque/main.panack"
capture 0 30 "$panack" run "$work/opaque/main.panack"
printf 'Box(<opaque>)\n[Box(<opaque>)]\n42\nWrapper(value: Box(<opaque>))\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
capture 0 30 "$panack" explain "$work/opaque/main.panack" --function main
absent "$work/stdout" 'opaque records require typed bytecode emission'
capture 0 30 "$panack" compile "$work/opaque/main.panack" -o "$work/opaque.bc" --source-map "$work/opaque.map"
capture 0 30 "$panack" locate "$work/opaque.bc" --source "$work/opaque/main.panack" --source-map "$work/opaque.map" --source-file project/main.panack --source-at 1 1
cp "$work/opaque/model.panack" "$work/library/src/api.panack"
capture 0 30 "$panack" deps lock --project "$work/library/panack.json"
capture 0 30 "$panack" check --project "$work/library/panack.json"
# A declaration-only privacy edit must invalidate consumers' cached field access.
printf 'pub record Box { value: Nat }\npub pure make(): Box { Box(1) }\n' > "$work/opaque/model.panack"
printf 'import "model.panack" as model\nmain(): Void { print(model.make().value) }\n' > "$work/opaque/main.panack"
capture 0 30 "$panack" compile --incremental "$work/opaque/main.panack" -o "$work/transparent.bc"
printf 'pub opaque record Box { value: Nat }\npub pure make(): Box { Box(1) }\n' > "$work/opaque/model.panack"
capture 1 30 "$panack" compile --incremental "$work/opaque/main.panack" -o "$work/forbidden.bc"
contains "$work/stderr" 'opaque record representation is private'
test ! -e "$work/forbidden.bc" || fail 'cached access published opaque bytecode'
pass

case_name=direct-compiler-v10-inspection
driver="$prefix/share/panackelty/compiler-v10.bc"
vm="$prefix/libexec/panackelty/panack-vm"
capture 0 30 env PANACKELTY_STDLIB_PATH="$prefix/share/panackelty/stdlib" "$vm" run "$driver" compile "$project/main.panack" -o "$work/direct.bc"
equal_files "$work/edited.bc" "$work/direct.bc"
capture 0 30 env PANACKELTY_EXPERIMENTAL_TYPED=0 PANACKELTY_STDLIB_PATH="$prefix/share/panackelty/stdlib" "$vm" run "$driver" compile "$project/main.panack" -o "$work/direct-override.bc"
equal_files "$work/direct.bc" "$work/direct-override.bc"
capture 0 30 env PANACKELTY_VM_PATH="$vm" "$vm" run "$driver" check "$work/direct.bc"
printf 'ok\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
capture failure 30 env -u PANACKELTY_VM_PATH "$vm" run "$driver" check "$work/direct.bc"
contains "$work/stderr" PANACKELTY_VM_PATH
capture 1 30 env PANACKELTY_VM_PATH="$vm" "$vm" run "$driver" check "$work/v9.bc"
contains "$work/stderr" "unsupported bytecode version"
capture failure 30 env -u PANACKELTY_VM_PATH "$vm" run "$driver" check "$work/v9.bc"
contains "$work/stderr" PANACKELTY_VM_PATH
capture 1 30 env PANACKELTY_VM_PATH="$vm" "$vm" run "$driver" disasm "$work/v9.bc"
[ ! -s "$work/stdout" ] || fail 'direct compiler produced a legacy listing'
contains "$work/stderr" 'unsupported bytecode version'
capture 0 30 "$vm" disasm "$work/direct.bc"
cp "$work/stdout" "$work/native-listing"
capture 0 30 env PANACKELTY_VM_PATH="$vm" "$vm" run "$driver" disasm "$work/direct.bc"
equal_files "$work/native-listing" "$work/stdout"
head -c 12 "$work/direct.bc" > "$work/truncated.bc"
for operation in check disasm; do
    capture failure 30 env PANACKELTY_VM_PATH="$vm" "$vm" run "$driver" "$operation" "$work/truncated.bc"
    [ ! -s "$work/stdout" ] || fail 'invalid v10 artifact produced inspection output'
    contains "$work/stderr" 'error:'
done
pass

case_name=typed-writer-disassembly-without-execution
capture failure 30 "$panack" disasm "$work/v9.bc"
[ ! -s "$work/stdout" ] || fail 'v9 artifact produced a typed listing'
contains "$work/stderr" 'unsupported bytecode version'

capture 0 30 "$panack" disasm "$project/main.panack"
contains "$work/stdout" 'BYTECODE|10'
contains "$work/stdout" 'FUNCTION|"main"|impure|[]'
contains "$work/stdout" 'CALL|"print"|arity=1'
absent "$work/stdout" 'wrote '
awk '$0 == "42" { exit 1 }' "$work/stdout" || fail 'disassembly executed main'
cp "$work/stdout" "$work/source-listing"
capture 0 30 "$panack" disasm "$work/edited.bc"
equal_files "$work/source-listing" "$work/stdout"
capture failure 30 "$panack" disasm "$project/main.panack" extra
printf 'not bytecode' > "$work/invalid-listing.bc"
capture failure 30 "$panack" disasm "$work/invalid-listing.bc"
[ ! -s "$work/stdout" ] || fail 'invalid artifact produced a listing'
contains "$work/stderr" 'not a Panackelty bytecode file'
node - "$work/no-main.bc" <<'JSWIRE'
const fs=require('fs'); const b=Buffer.alloc(65);
Buffer.from('PANACKBC\0').copy(b); b.writeUInt16BE(10,9);
b.writeUInt32BE(20,13); b.writeUInt32BE(8,37); b.writeUInt32BE(12,49);
fs.writeFileSync(process.argv[2],b);
JSWIRE
capture failure 30 "$panack" disasm "$work/no-main.bc"
[ ! -s "$work/stdout" ] || fail 'unverified artifact produced a listing'
contains "$work/stderr" 'main'
cat > "$work/composite.panack" <<'SOURCE'
record Item { value: Nat }
pure identity[T](value: T): T { value }
main(): Void { item = identity(Item(7)); print(item.value) }
SOURCE
capture 0 30 "$panack" compile "$work/composite.panack" -o "$work/composite.bc"
capture 0 30 "$panack" disasm "$work/composite.panack"
contains "$work/stdout" 'TYPED_RECORD|type=t'
contains "$work/stdout" 'TYPED_CALL|"identity"|arity=1|types=[t'
contains "$work/stdout" 'FIELD|'
contains "$work/stdout" 'CONTRACT|'
awk '$0 == "7" { exit 1 }' "$work/stdout" || fail 'composite listing executed main'
cp "$work/stdout" "$work/composite-listing"
rm "$work/composite.panack"
capture 0 30 "$panack" disasm "$work/composite.bc"
equal_files "$work/composite-listing" "$work/stdout"
mkdir "$work/listing-temp"
capture 0 30 env TMPDIR="$work/listing-temp" "$panack" disasm "$project/main.panack"
[ -z "$(ls -A "$work/listing-temp")" ] || fail 'source listing left temporary files'
printf 'not a program' > "$work/bad.panack"
capture failure 30 env TMPDIR="$work/listing-temp" "$panack" disasm "$work/bad.panack"
[ ! -s "$work/stdout" ] || fail 'invalid source produced a listing'
[ -z "$(ls -A "$work/listing-temp")" ] || fail 'failed listing left temporary files'
pass

case_name=typed-writer-source-free-artifacts
rm -rf "$project" "$work/application" "$work/library"
mkdir "$work/execution"
cd "$work/execution"
capture 0 30 "$panack" run "$work/package.bc" one two three
printf '42\n3\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
capture 0 30 "$panack" disasm "$work/edited.bc"
equal_files "$work/source-listing" "$work/stdout"
capture 1 30 "$panack" run "$work/v9.bc"
contains "$work/stderr" "unsupported bytecode version"
test ! -s "$work/stdout" || fail 'unexpected minimal fixture output'
pass
