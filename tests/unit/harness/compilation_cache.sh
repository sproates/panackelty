#!/bin/sh
. tests/unit/harness/common.sh
unset PANACKELTY_BOOTSTRAP_ROOT
unset PANACKELTY_EXPERIMENTAL_TYPED PANACKELTY_COMPILE_CODE_CACHE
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
printf 'pub pure answer(): Nat { 1 }\n' > "$project/value.panack"
case_name=compilation-cache-cold-warm-and-fresh-execution
capture 0 15 "$panack" compile "$project/main.panack" -o "$work/first.bc"
contains "$work/stderr" 'compile cache: miss'
contains "$work/stderr" 'compile cache: stored'
capture 0 15 "$panack" compile "$project/main.panack" -o "$work/second.bc"
contains "$work/stderr" 'compile cache: hit'
equal_files "$work/first.bc" "$work/second.bc"
capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: hit'
printf 'ok\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
capture 0 15 "$panack" run "$project/main.panack" first
contains "$work/stderr" 'compile cache: hit'
printf '1\n1\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
capture 0 15 "$panack" run "$project/main.panack" first second
contains "$work/stderr" 'compile cache: hit'
printf '1\n2\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
pass

case_name=compilation-cache-launcher-and-vm-identity
capture 0 15 env PANACKELTY_STDLIB_PATH="$prefix/share/panackelty/stdlib" PANACKELTY_COMPILER_PATH="$prefix/share/panackelty/compiler-v10.bc" PANACKELTY_VM_PATH="$root/panack-vm" "$root/panack-vm" run "$prefix/share/panackelty/compiler-v10.bc" check "$project/main.panack"
contains "$work/stderr" 'compile cache: disabled'
absent "$work/stderr" 'compile cache: hit'
cp "$root/panack-vm" "$work/alternate-vm"
capture 0 15 env PANACKELTY_STDLIB_PATH="$prefix/share/panackelty/stdlib" PANACKELTY_COMPILER_PATH="$prefix/share/panackelty/compiler-v10.bc" PANACKELTY_VM_PATH="$work/alternate-vm" "$work/alternate-vm" run "$prefix/share/panackelty/compiler-v10.bc" --local-compile-cache check "$project/main.panack"
contains "$work/stderr" 'compile cache: miss'
capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: miss'
pass

case_name=compilation-cache-content-not-timestamps
cp -p "$project/value.panack" "$work/source-time"
printf 'pub pure answer(): Nat { 2 }\n' > "$project/value.panack"
touch -r "$work/source-time" "$project/value.panack"
capture 0 15 "$panack" run "$project/main.panack"
contains "$work/stderr" 'compile cache: miss'
printf '2\n0\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
pass

case_name=compilation-cache-failures-and-confinement-stay-fresh
cp "$project/value.panack" "$work/good-source"
printf 'pub pure answer(value: Nat): Nat { value }\n' > "$project/value.panack"
capture failure 15 "$panack" check "$project/main.panack"
absent "$work/stderr" 'compile cache: hit'
absent "$work/stderr" 'compile cache: stored'
rm "$project/value.panack"
capture failure 15 "$panack" check "$project/main.panack"
absent "$work/stderr" 'compile cache: hit'
ln -s "$work/good-source" "$project/value.panack"
capture failure 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'symbolic link'
absent "$work/stderr" 'compile cache: hit'
rm "$project/value.panack"
cp "$work/good-source" "$project/value.panack"
capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: hit'
pass

case_name=compilation-cache-corrupt-truncated-and-oversized-entries
printf 'extra' >> "$cache/compilation-v1.cache"
capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: miss'
contains "$work/stderr" 'compile cache: stored'
printf 'partial' > "$cache/compilation-v1.cache"
capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: miss'
dd if=/dev/zero of="$cache/compilation-v1.cache" bs=1 count=0 seek=16777217 2>/dev/null
capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: miss'
pass

case_name=compilation-cache-optional-and-outside-project
PANACKELTY_COMPILE_CACHE_DIR= capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: disabled'
PANACKELTY_COMPILE_CACHE_DIR="$project" capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: disabled'
test ! -e "$project/compilation-v1.cache" || fail 'cache written inside project'
export PANACKELTY_COMPILE_CACHE_DIR=$cache
rm "$cache/compilation-v1.cache"
mkdir "$cache/compilation-v1.cache"
capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: not stored'
rmdir "$cache/compilation-v1.cache"
pass

case_name=compilation-cache-concurrent-publication
"$panack" compile "$project/main.panack" -o "$work/concurrent-one.bc" > "$work/one.out" 2> "$work/one.err" &
first=$!
"$panack" compile "$project/main.panack" -o "$work/concurrent-two.bc" > "$work/two.out" 2> "$work/two.err" &
second=$!
wait "$first" || fail 'first compiler failed'
wait "$second" || fail 'second compiler failed'
equal_files "$work/concurrent-one.bc" "$work/concurrent-two.bc"
capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: hit'
pass

case_name=compilation-cache-compiler-content-identity
compiler=$prefix/share/panackelty/compiler-v10.bc
cp "$compiler" "$work/compiler-original.bc"
# Change one string byte without changing length or the bytecode format. The
# altered compiler still works, but must not borrow the old compiler's cache.
position=$(LC_ALL=C grep -abo 'compile cache: ' "$compiler" | head -1 | cut -d: -f1)
test -n "$position" || fail 'cache trace constant missing'
printf '!' | dd of="$compiler" bs=1 seek=$((position + 13)) conv=notrunc 2>/dev/null
"$root/panack-vm" check "$compiler" > "$work/verified"
capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache! miss'
cp "$work/compiler-original.bc" "$compiler"
capture 0 15 "$panack" check "$project/main.panack"
contains "$work/stderr" 'compile cache: miss'
pass

case_name=compilation-cache-resolved-project
mkdir -p "$work/application/src" "$work/library/src"
sed 's/import "value.panack" as value/import library\/api as value/' "$project/main.panack" > "$work/application/src/main.panack"
cp "$project/value.panack" "$work/library/src/api.panack"
version=$(cat VERSION)
cat > "$work/application/panack.json" <<MANIFEST
{"schema":1,"package":"cache.application","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","entry":"main.panack","exports":{},"dependencies":{"library":{"path":"../library"}}}
MANIFEST
cat > "$work/library/panack.json" <<MANIFEST
{"schema":1,"package":"cache.library","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{"api":"api.panack"},"dependencies":{}}
MANIFEST
capture 0 15 "$panack" deps lock --project "$work/application/panack.json"
capture 0 15 "$panack" run --project "$work/application/panack.json"
contains "$work/stderr" 'compile cache: miss'
capture 0 15 "$panack" run --project "$work/application/panack.json" argument
contains "$work/stderr" 'compile cache: hit'
printf '2\n1\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
sed 's/"version":"1.0.0"/"version":"1.0.1"/' "$work/application/panack.json" > "$work/manifest-new"
mv "$work/manifest-new" "$work/application/panack.json"
capture failure 15 "$panack" check --project "$work/application/panack.json"
contains "$work/stderr" "PKG_LOCK_STALE"
absent "$work/stderr" "compile cache: hit"
cp "$work/application/panack.lock.json" "$work/unchanged-lock"
capture failure 15 "$panack" run --project "$work/application/panack.json"
contains "$work/stderr" "PKG_TRANSACTION"
contains "$work/stderr" "Manifest differs from its lock; use deps update explicitly"
absent "$work/stderr" "compile cache: hit"
equal_files "$work/unchanged-lock" "$work/application/panack.lock.json"
capture 0 15 "$panack" deps update --project "$work/application/panack.json"
capture 0 15 "$panack" run --project "$work/application/panack.json"
contains "$work/stderr" 'compile cache: miss'
pass

case_name=incremental-managed-one-shot-cache
mkdir -p "$work/managed-project" "$work/user-cache"
printf 'import "value.panack" as value\nmain(): Void { print(value.answer()) }\n' > "$work/managed-project/main.panack"
printf 'pub pure answer(): Nat { 10 }\n' > "$work/managed-project/value.panack"
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/user-cache" "$panack" compile --incremental "$work/managed-project/main.panack" -o "$work/managed.bc"
contains "$work/stderr" 'compile cache: miss'
test -f "$work/user-cache/panackelty/compiler/compilation-v1.cache" || fail 'automatic cache missing'
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/user-cache" "$panack" compile --incremental "$work/managed-project/main.panack" -o "$work/managed-warm.bc"
contains "$work/stderr" 'compile cache: hit'
equal_files "$work/managed.bc" "$work/managed-warm.bc"
pass

case_name=incremental-entry-edit-reuses-unchanged-modules
printf '\n// entry edit\n' >> "$work/managed-project/main.panack"
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/user-cache" "$panack" compile --incremental "$work/managed-project/main.panack" -o "$work/edited.bc"
contains "$work/stderr" 'compile cache: typed module hits 2'
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile "$work/managed-project/main.panack" -o "$work/edited-fresh.bc"
equal_files "$work/edited.bc" "$work/edited-fresh.bc"
pass

case_name=incremental-transitive-invalidation-and-fresh-diagnostics
printf 'pub pure answer(): Nat { 20 }\n' > "$work/managed-project/value.panack"
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/user-cache" "$panack" compile --incremental "$work/managed-project/main.panack" -o "$work/value-edited.bc"
contains "$work/stderr" 'compile cache: typed module hits 1'
capture 0 15 "$panack" run "$work/value-edited.bc"
printf '20\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
printf 'pub pure answer(value: Nat): Nat { value }\n' > "$work/managed-project/value.panack"
capture failure 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/user-cache" "$panack" check --incremental "$work/managed-project/main.panack"
cp "$work/stderr" "$work/incremental-error"
capture failure 15 env PANACKELTY_COMPILE_CACHE_DIR= PANACKELTY_COMPILE_CACHE_TRACE= "$panack" check "$work/managed-project/main.panack"
sed '/^compile cache: /d' "$work/incremental-error" > "$work/incremental-error-clean"
equal_files "$work/incremental-error-clean" "$work/stderr"
pass

case_name=incremental-corrupt-module-falls-back
printf 'pub pure answer(): Nat { 20 }\n' > "$work/managed-project/value.panack"
rm "$work/user-cache/panackelty/compiler/compilation-v1.cache"
for file in "$work/user-cache/panackelty/compiler"/module-*.cache.typed; do printf 'broken' > "$file"; done
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/user-cache" "$panack" compile --incremental "$work/managed-project/main.panack" -o "$work/recovered.bc"
contains "$work/stderr" 'compile cache: typed module hits 0'
equal_files "$work/value-edited.bc" "$work/recovered.bc"
# A previous module-format header must also fall back, even with otherwise
# intact payload bytes and content digest.
rm "$work/user-cache/panackelty/compiler/compilation-v1.cache"
for file in "$work/user-cache/panackelty/compiler"/module-*.cache.typed; do
    node - "$file" <<'JS'
const fs = require('node:fs'), crypto = require('node:crypto'), assert = require('node:assert/strict');
const file = process.argv[2], payload = fs.readFileSync(file).subarray(32);
assert.ok(payload.toString('ascii', 0, 23).startsWith('PANACK-TYPED-MODULES-3\n'));
payload.write('PANACK-TYPED-MODULES-1\n');
fs.writeFileSync(file, Buffer.concat([crypto.createHash('sha256').update(payload).digest(), payload]));
JS
done
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/user-cache" "$panack" compile --incremental "$work/managed-project/main.panack" -o "$work/version-recovered.bc"
contains "$work/stderr" 'compile cache: typed module hits 0'
equal_files "$work/value-edited.bc" "$work/version-recovered.bc"
pass

case_name=incremental-unavailable-default-storage-is-optional
printf 'not a directory' > "$work/blocked-cache"
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/blocked-cache" "$panack" check --incremental "$work/managed-project/main.panack"
contains "$work/stderr" 'compile cache: disabled'
pass

case_name=incremental-global-type-source-invalidates-all-modules
printf 'pub record Box { value: Nat }\npub pure answer(): Nat { 20 }\n' > "$work/managed-project/value.panack"
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/user-cache" "$panack" compile --incremental "$work/managed-project/main.panack" -o "$work/type-change.bc"
contains "$work/stderr" 'compile cache: typed module hits 0'
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile "$work/managed-project/main.panack" -o "$work/type-change-fresh.bc"
equal_files "$work/type-change.bc" "$work/type-change-fresh.bc"
pass

# Independent sibling makes actual reuse visible after changing a typed module.
case_name=incremental-body-edit-in-type-module
printf 'import "value.panack" as value\nimport "other.panack" as other\nmain(): Void { print(value.answer()); print(other.answer()) }\n' > "$work/managed-project/main.panack"
printf 'pub pure answer(): Nat { 7 }\n' > "$work/managed-project/other.panack"
cat > "$work/managed-project/value.panack" <<'SOURCE'
pub record Box { value: Nat }
pub enum Choice { First, Second }
pub type Small = Nat where n => n <= 50
pub pure answer(): Nat { 20 }
SOURCE
incremental_compare() {
    capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/user-cache" "$panack" compile --incremental "$work/managed-project/main.panack" -o "$work/narrow.bc"
    contains "$work/stderr" "compile cache: typed module hits $1"
    capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile "$work/managed-project/main.panack" -o "$work/narrow-fresh.bc"
    equal_files "$work/narrow.bc" "$work/narrow-fresh.bc"
}
replace_typed_source() {
    sed "$1" "$work/managed-project/value.panack" > "$work/replacement"
    mv "$work/replacement" "$work/managed-project/value.panack"
}
incremental_compare 0
replace_typed_source 's/{ 20 }/{ 123 }/'
incremental_compare 2
capture 0 15 "$panack" run "$work/narrow.bc"
printf '123\n7\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
pass

case_name=incremental-type-coordinate-change-invalidates
# A leading multibyte character changes offsets and source locations.
{ printf '// λ\n'; cat "$work/managed-project/value.panack"; } > "$work/replacement"
mv "$work/replacement" "$work/managed-project/value.panack"
incremental_compare 0
pass

case_name=incremental-guard-change-invalidates
replace_typed_source 's/n <= 50/n <= 60/'
incremental_compare 0
pass

case_name=incremental-record-change-invalidates
replace_typed_source 's/value: Nat/value: Int/'
incremental_compare 0
pass

case_name=incremental-enum-change-invalidates
replace_typed_source 's/First, Second/First, Second, Third/'
incremental_compare 0
pass

case_name=incremental-declaration-removal-invalidates
replace_typed_source '/pub enum Choice/d'
incremental_compare 0
pass

case_name=incremental-body-error-in-type-module-stays-fresh
replace_typed_source 's/{ 123 }/{ "wrong" }/'
capture failure 15 env PANACKELTY_COMPILE_CACHE_DIR= XDG_CACHE_HOME="$work/user-cache" "$panack" check --incremental "$work/managed-project/main.panack"
contains "$work/stderr" 'compile cache: typed replay discarded'
absent "$work/stderr" 'compile cache: stored'
sed '/^compile cache: /d' "$work/stderr" > "$work/narrow-error"
capture failure 15 env PANACKELTY_COMPILE_CACHE_DIR= PANACKELTY_COMPILE_CACHE_TRACE= "$panack" check "$work/managed-project/main.panack"
equal_files "$work/narrow-error" "$work/stderr"
replace_typed_source 's/{ "wrong" }/{ 321 }/'
incremental_compare 2
pass

case_name=incremental-function-edit-before-type-preserves-coordinates
# Even when declaration text is identical, moving it invalidates its origins.
{ printf 'pure helper(): Nat { 1 }\n'; cat "$work/managed-project/value.panack"; } > "$work/replacement"
mv "$work/replacement" "$work/managed-project/value.panack"
incremental_compare 0
replace_typed_source 's/helper(): Nat { 1 }/helper(): Nat { 2 }/'
incremental_compare 2
replace_typed_source 's/helper(): Nat { 2 }/helper(): Nat { 22 }/'
incremental_compare 0
pass

case_name=incremental-import-alias-change-invalidates
printf 'import "value.panack" as renamed\nimport "other.panack" as other\nmain(): Void { print(renamed.answer()); print(other.answer()) }\n' > "$work/managed-project/main.panack"
incremental_compare 0
pass

# Exercise typed function reuse, including changes in core reachability.
export PANACKELTY_COMPILE_CODE_CACHE=1
export PANACKELTY_COMPILE_CACHE_DIR=$work/code-cache
mkdir -p "$work/code-cache" "$work/code-project"
code_project=$work/code-project
printf 'pub pure answer(): Nat { 1 }\n' > "$code_project/value.panack"
printf 'pub pure other(): Nat { 2 }\n' > "$code_project/other.panack"
cat > "$code_project/main.panack" <<'SOURCE'
import "value.panack" as value
import "other.panack" as other
main(): Void { print(value.answer()); print(other.other()) }
SOURCE
code_compare() {
    capture 0 15 "$panack" compile --incremental "$code_project/main.panack" -o "$work/code.bc"
    contains "$work/stderr" "compile cache: typed module hits $1"
    if [ "$case_name" = encoded-functions-new-core-reachability ]; then contains "$work/stderr" "typed replay discarded"; fi
    capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= PANACKELTY_COMPILE_CACHE_TRACE= "$panack" compile "$code_project/main.panack" -o "$work/code-fresh.bc"
    equal_files "$work/code.bc" "$work/code-fresh.bc"
}
case_name=encoded-functions-cold-and-unchanged
code_compare 0
capture 0 15 "$panack" compile --incremental "$code_project/main.panack" -o "$work/code-warm.bc"
contains "$work/stderr" 'compile cache: hit'
equal_files "$work/code.bc" "$work/code-warm.bc"
pass

case_name=encoded-functions-new-core-reachability
cat > "$code_project/main.panack" <<'SOURCE'
import "value.panack" as value
import "other.panack" as other
main(): Void { print("hello".has_no_control_characters()); print(value.answer()); print(other.other()) }
SOURCE
code_compare 0
capture 0 15 "$root/panack-vm" run "$work/code.bc"
printf 'true\n1\n2\n' > "$work/code-expected"
equal_files "$work/code-expected" "$work/stdout"
pass

case_name=encoded-functions-body-edit-and-exact-diagnostics
printf 'pub pure answer(): Nat { 3 }\n' > "$code_project/value.panack"
code_compare 2
printf 'pub pure answer(): Nat { print(3); 3 }\n' > "$code_project/value.panack"
capture failure 15 "$panack" check --incremental "$code_project/main.panack"
contains "$work/stderr" 'pure function cannot call impure function print'
sed '/^compile cache: /d' "$work/stderr" > "$work/code-error"
capture failure 15 env PANACKELTY_COMPILE_CACHE_DIR= PANACKELTY_COMPILE_CACHE_TRACE= "$panack" check "$code_project/main.panack"
equal_files "$work/code-error" "$work/stderr"
printf 'pub pure answer(): Nat { 4 }\n' > "$code_project/value.panack"
code_compare 2
pass

case_name=encoded-functions-graph-order-invalidates
cat > "$code_project/main.panack" <<'SOURCE'
import "other.panack" as other
import "value.panack" as value
main(): Void { print("hello".has_no_control_characters()); print(value.answer()); print(other.other()) }
SOURCE
code_compare 0
pass

case_name=encoded-functions-corruption-falls-back
rm "$work/code-cache/compilation-v1.cache"
for file in "$work/code-cache"/module-*.cache.typed; do printf 'broken\n' > "$file"; done
code_compare 0
pass

case_name=encoded-functions-resolved-package-project
capture 0 15 "$panack" compile --incremental --project "$work/application/panack.json" -o "$work/code-package.bc"
contains "$work/stderr" 'compile cache: typed module hits 0'
printf '\n// package entry edit\n' >> "$work/application/src/main.panack"
capture 0 15 "$panack" compile --incremental --project "$work/application/panack.json" -o "$work/code-package.bc"
contains "$work/stderr" 'compile cache: typed module hits '
absent "$work/stderr" 'compile cache: typed module hits 0'
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= PANACKELTY_COMPILE_CACHE_TRACE= "$panack" compile --project "$work/application/panack.json" -o "$work/code-package-fresh.bc"
equal_files "$work/code-package.bc" "$work/code-package-fresh.bc"
capture 0 15 "$panack" run --project "$work/application/panack.json" first second
contains "$work/stderr" 'compile cache: hit'
printf '2\n2\n' > "$work/code-package-output"
equal_files "$work/code-package-output" "$work/stdout"
pass

# Source closure fast hits must preserve content-based invalidation and commands.
export PANACKELTY_COMPILE_INPUT_CACHE=1
export PANACKELTY_COMPILE_CACHE_DIR=$work/input-cache
mkdir -p "$work/input-cache" "$work/input-project"
input_project=$work/input-project
printf 'pub pure answer(): Nat { 1 }\n' > "$input_project/value.panack"
printf 'import "value.panack" as value\nimport stdlib/host as host\nmain(): Void { print(value.answer()); print(host.arguments().len()) }\n' > "$input_project/main.panack"
input_compile() {
    capture 0 15 "$panack" compile --incremental "$input_project/main.panack" -o "$work/input.bc"
}
case_name=source-inputs-unchanged-check-compile-and-fresh-execution
input_compile
absent "$work/stderr" 'compile cache: source inputs hit'
cp "$work/input.bc" "$work/input-cold.bc"
input_compile
contains "$work/stderr" 'compile cache: source inputs hit'
equal_files "$work/input.bc" "$work/input-cold.bc"
capture 0 15 "$panack" check --incremental "$input_project/main.panack"
contains "$work/stderr" 'compile cache: source inputs hit'
capture 0 15 "$panack" run "$input_project/main.panack" one two
contains "$work/stderr" 'compile cache: source inputs hit'
printf '1\n2\n' > "$work/input-expected"
equal_files "$work/input-expected" "$work/stdout"
capture failure 15 "$panack" compile --incremental "$input_project/main.panack" -o "$input_project/main.panack"
contains "$work/stderr" 'bytecode output cannot overwrite the source file'
pass

case_name=source-inputs-content-not-timestamps-and-exact-fresh-output
cp -p "$input_project/value.panack" "$work/input-time"
printf 'pub pure answer(): Nat { 9 }\n' > "$input_project/value.panack"
touch -r "$work/input-time" "$input_project/value.panack"
input_compile
absent "$work/stderr" 'compile cache: source inputs hit'
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile "$input_project/main.panack" -o "$work/input-fresh.bc"
equal_files "$work/input.bc" "$work/input-fresh.bc"
input_compile
contains "$work/stderr" 'compile cache: source inputs hit'
pass

case_name=source-inputs-added-import-and-missing-source
cp "$input_project/main.panack" "$work/input-original"
printf 'import "new.panack" as added\n' > "$input_project/main.panack"
cat "$work/input-original" >> "$input_project/main.panack"
capture failure 15 "$panack" check --incremental "$input_project/main.panack"
absent "$work/stderr" 'compile cache: source inputs hit'
printf 'pub pure extra(): Nat { 2 }\n' > "$input_project/new.panack"
input_compile
absent "$work/stderr" 'compile cache: source inputs hit'
input_compile
contains "$work/stderr" 'compile cache: source inputs hit'
rm "$input_project/new.panack"
capture failure 15 "$panack" check --incremental "$input_project/main.panack"
absent "$work/stderr" 'compile cache: source inputs hit'
cp "$work/input-original" "$input_project/main.panack"
input_compile
pass

case_name=source-inputs-unreferenced-files-and-symlink-replacement
printf 'this is not valid source\n' > "$input_project/unreferenced.panack"
input_compile
contains "$work/stderr" 'compile cache: source inputs hit'
mv "$input_project/value.panack" "$work/input-value"
ln -s "$work/input-value" "$input_project/value.panack"
capture failure 15 "$panack" check --incremental "$input_project/main.panack"
absent "$work/stderr" 'compile cache: source inputs hit'
contains "$work/stderr" 'symbolic link'
rm "$input_project/value.panack"
mv "$work/input-value" "$input_project/value.panack"
input_compile
pass

case_name=source-inputs-corrupt-ledger-and-artifact-fall-back
printf 'broken\n' > "$work/input-cache/compilation-v1.cache.inputs"
input_compile
absent "$work/stderr" 'compile cache: source inputs hit'
# A normal whole-artifact hit need not rewrite its missing ledger. Force a miss.
printf 'broken\n' > "$work/input-cache/compilation-v1.cache"
input_compile
absent "$work/stderr" 'compile cache: source inputs hit'
input_compile
contains "$work/stderr" 'compile cache: source inputs hit'
printf 'broken again\n' > "$work/input-cache/compilation-v1.cache"
input_compile
absent "$work/stderr" 'compile cache: source inputs hit'
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile "$input_project/main.panack" -o "$work/input-fresh.bc"
equal_files "$work/input.bc" "$work/input-fresh.bc"
pass

case_name=project-inputs-resolved-project-reuses-validated-closure
capture 0 15 "$panack" compile --incremental --project "$work/application/panack.json" -o "$work/input-package.bc"
capture 0 15 "$panack" compile --incremental --project "$work/application/panack.json" -o "$work/input-package.bc"
contains "$work/stderr" 'compile cache: hit'
contains "$work/stderr" 'compile cache: project inputs hit'
absent "$work/stderr" 'compile cache: source inputs hit'
capture 0 15 env PANACKELTY_COMPILE_INPUT_CACHE=0 "$panack" compile --incremental --project "$work/application/panack.json" -o "$work/input-package-loaded.bc"
absent "$work/stderr" 'compile cache: project inputs hit'
equal_files "$work/input-package.bc" "$work/input-package-loaded.bc"
capture 0 15 "$panack" run --project "$work/application/panack.json" first second
contains "$work/stderr" 'compile cache: project inputs hit'
printf '2\n2\n' > "$work/expected"
equal_files "$work/expected" "$work/stdout"
pass

case_name=project-inputs-dependency-content-and-fresh-diagnostics
cp -p "$work/library/src/api.panack" "$work/project-api-original"
printf 'pub pure answer(): Nat { 8 }\n' > "$work/library/src/api.panack"
touch -r "$work/project-api-original" "$work/library/src/api.panack"
capture 0 15 "$panack" compile --incremental --project "$work/application/panack.json" -o "$work/input-package.bc"
absent "$work/stderr" 'compile cache: project inputs hit'
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile --project "$work/application/panack.json" -o "$work/input-package-fresh.bc"
equal_files "$work/input-package.bc" "$work/input-package-fresh.bc"
capture 0 15 "$panack" check --incremental --project "$work/application/panack.json"
contains "$work/stderr" 'compile cache: project inputs hit'
printf 'pub pure answer(): Nat { "wrong" }\n' > "$work/library/src/api.panack"
capture failure 15 "$panack" check --incremental --project "$work/application/panack.json"
absent "$work/stderr" 'compile cache: project inputs hit'
sed '/^compile cache: /d' "$work/stderr" > "$work/project-error"
capture failure 15 env PANACKELTY_COMPILE_CACHE_DIR= PANACKELTY_COMPILE_CACHE_TRACE= "$panack" check --project "$work/application/panack.json"
equal_files "$work/project-error" "$work/stderr"
cp "$work/project-api-original" "$work/library/src/api.panack"
capture 0 15 "$panack" check --incremental --project "$work/application/panack.json"
pass

case_name=project-inputs-transitive-import-and-missing-file
printf 'import "extra.panack" as extra\npub pure answer(): Nat { extra.answer() }\n' > "$work/library/src/api.panack"
printf 'pub pure answer(): Nat { 2 }\n' > "$work/library/src/extra.panack"
capture 0 15 "$panack" check --incremental --project "$work/application/panack.json"
absent "$work/stderr" 'compile cache: project inputs hit'
capture 0 15 "$panack" check --incremental --project "$work/application/panack.json"
contains "$work/stderr" 'compile cache: project inputs hit'
rm "$work/library/src/extra.panack"
capture failure 15 "$panack" check --incremental --project "$work/application/panack.json"
absent "$work/stderr" 'compile cache: project inputs hit'
cp "$work/project-api-original" "$work/library/src/api.panack"
capture 0 15 "$panack" check --incremental --project "$work/application/panack.json"
pass

case_name=project-inputs-confinement-and-ledger-fallback
capture 0 15 "$panack" check --incremental --project "$work/application/panack.json"
contains "$work/stderr" 'compile cache: project inputs hit'
mv "$work/library/src/api.panack" "$work/project-api-outside"
ln -s "$work/project-api-outside" "$work/library/src/api.panack"
capture failure 15 "$panack" check --incremental --project "$work/application/panack.json"
absent "$work/stderr" 'compile cache: project inputs hit'
rm "$work/library/src/api.panack"
mv "$work/project-api-outside" "$work/library/src/api.panack"
printf 'broken\n' > "$work/input-cache/compilation-v1.cache.inputs"
capture 0 15 "$panack" check --incremental --project "$work/application/panack.json"
absent "$work/stderr" 'compile cache: project inputs hit'
contains "$work/stderr" 'compile cache: hit'
pass

case_name=project-inputs-dependency-root-cache-is-disabled
mkdir "$work/library/cache"
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR="$work/library/cache" "$panack" check --incremental --project "$work/application/panack.json"
contains "$work/stderr" 'compile cache: disabled'
absent "$work/stderr" 'compile cache: project inputs hit'
pass

case_name=project-inputs-stale-physical-root-is-rejected-before-reuse
capture 0 15 env PANACKELTY_VERSION="$version" PANACKELTY_STDLIB_PATH="$prefix/share/panackelty/stdlib" "$root/panack-vm" run build/tools/panack-packages.bc prepare --project "$work/application/panack.json"
cp "$work/stdout" "$work/resolved-project"
resolved_check() {
    capture "$1" 15 env PANACKELTY_VERSION="$version" PANACKELTY_STDLIB_PATH="$prefix/share/panackelty/stdlib" PANACKELTY_COMPILER_PATH="$compiler" PANACKELTY_VM_PATH="$root/panack-vm" "$root/panack-vm" run "$compiler" --local-compile-cache check --resolved-project "$work/resolved-project"
}
resolved_check 0
resolved_check 0
contains "$work/stderr" 'compile cache: project inputs hit'
mv "$work/library" "$work/library-original"
cp -R "$work/library-original" "$work/library"
resolved_check failure
contains "$work/stderr" 'resolved project package root changed after resolution'
absent "$work/stderr" 'compile cache: project inputs hit'
mv "$work/library" "$work/library-replacement"
mv "$work/library-original" "$work/library"
resolved_check 0
contains "$work/stderr" 'compile cache: project inputs hit'
pass

export PANACKELTY_COMPILE_CACHE_DIR=$work/snapshot-cache
mkdir -p "$work/snapshot-cache" "$work/snapshot-project"
snapshot_project=$work/snapshot-project
printf 'pub pure answer(): Nat { 1 }\n' > "$snapshot_project/value.panack"
printf 'pub pure extra(): Nat { 2 }\n' > "$snapshot_project/extra.panack"
printf 'import "value.panack" as value\nimport "extra.panack" as extra\nmain(): Void { print(value.answer()); print(extra.extra()) }\n' > "$snapshot_project/main.panack"
snapshot_compare() {
    capture 0 15 "$panack" compile --incremental "$snapshot_project/main.panack" -o "$work/snapshot.bc"
    contains "$work/stderr" "compile cache: typed module hits $1"
    capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile "$snapshot_project/main.panack" -o "$work/snapshot-fresh.bc"
    equal_files "$work/snapshot.bc" "$work/snapshot-fresh.bc"
}
case_name=typed-modules-entry-edit-reuses-dependencies
snapshot_compare 0
printf '\n// edit entry\n' >> "$snapshot_project/main.panack"
snapshot_compare 3
pass

case_name=typed-modules-dependency-change-restores-consumer-bodies
printf 'pub pure answer(): Nat { 9 }\n' > "$snapshot_project/value.panack"
snapshot_compare 2
capture 0 15 "$root/panack-vm" run "$work/snapshot.bc"
printf '9\n2\n' > "$work/snapshot-expected"
equal_files "$work/snapshot-expected" "$work/stdout"
pass

case_name=typed-modules-missing-compiled-records-restore-all-bodies
rm "$work/snapshot-cache"/module-*.cache.typed
printf '\n// missing compiled cache\n' >> "$snapshot_project/main.panack"
snapshot_compare 0
capture 0 15 "$root/panack-vm" run "$work/snapshot.bc"
equal_files "$work/snapshot-expected" "$work/stdout"
pass

case_name=typed-modules-corrupt-metadata-falls-back
for file in "$work/snapshot-cache"/module-*.cache.typed; do printf 'broken\n' > "$file"; done
printf '\n// corrupt snapshot cache\n' >> "$snapshot_project/main.panack"
snapshot_compare 0
pass

case_name=typed-modules-exact-negative-diagnostics
printf 'pub pure answer(): Nat { print(9); 9 }\n' > "$snapshot_project/value.panack"
capture failure 15 "$panack" check --incremental "$snapshot_project/main.panack"
sed '/^compile cache: /d' "$work/stderr" > "$work/snapshot-error"
capture failure 15 env PANACKELTY_COMPILE_CACHE_DIR= PANACKELTY_COMPILE_CACHE_TRACE= "$panack" check "$snapshot_project/main.panack"
equal_files "$work/snapshot-error" "$work/stderr"
printf 'pub pure answer(): Nat { 9 }\n' > "$snapshot_project/value.panack"
printf '\n// recover after error\n' >> "$snapshot_project/main.panack"
snapshot_compare 3
pass

case_name=typed-modules-global-declaration-change-restores-code
printf 'pub type Number = Nat where value => value >= 0\npub pure answer(): Number { 8 }\n' > "$snapshot_project/value.panack"
snapshot_compare 0
pass

case_name=typed-modules-preserve-implicit-validation-dependency
mkdir -p "$work/snapshot-domain"
cp -R "$root/tests/functional/cases/domain_constraints/." "$work/snapshot-domain/"
snapshot_project=$work/snapshot-domain
capture 0 15 "$panack" compile --incremental "$snapshot_project/main.panack" -o "$work/snapshot.bc"
printf '\n// domain edit\n' >> "$snapshot_project/external.panack"
capture 0 15 "$panack" compile --incremental "$snapshot_project/main.panack" -o "$work/snapshot.bc"
contains "$work/stderr" 'compile cache: typed module hits '
absent "$work/stderr" 'compile cache: typed module hits 0'
capture 0 15 env PANACKELTY_COMPILE_CACHE_DIR= "$panack" compile "$snapshot_project/main.panack" -o "$work/snapshot-fresh.bc"
equal_files "$work/snapshot.bc" "$work/snapshot-fresh.bc"
pass
