#!/bin/sh
# Real launcher, package preparation and candidate compiler; no network required.
. tests/unit/harness/common.sh
compiler=${PANACK_TEST_COMPILER:-$root/bootstrap/compiler-v10.bc}
mkdir -p "$work/tool/bin" "$work/tool/bootstrap" "$work/tool/build/tools" "$work/tool/src" "$work/tree/app/src" "$work/tree/lib/src"
cp bin/panack "$work/tool/bin/panack"
cp "$compiler" "$work/tool/bootstrap/compiler-v10.bc"
cp VERSION "$work/tool/VERSION"
ln -s "$root/panack-vm" "$work/tool/native-vm"
cat > "$work/tool/panack-vm" <<'VM'
#!/bin/sh
directory=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ "$1" = disasm ] && [ "${2-}" = - ]; then printf 'inspection\n' >> "$directory/../inspections"; fi
exec "$directory/native-vm" "$@"
VM
chmod +x "$work/tool/panack-vm"
ln -s "$root/src/stdlib" "$work/tool/src/stdlib"
ln -s "$root/build/tools/panack-packages.bc" "$work/tool/build/tools/panack-packages.bc"
ln -s "$root/build/tools/application-runner" "$work/tool/build/tools/application-runner"
panack=$work/tool/bin/panack
version=$(cat VERSION)
cat > "$work/tree/lib/panack.json" <<JSON
{"schema":1,"package":"map.library","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{"api":"api.panack"},"dependencies":{}}
JSON
cat > "$work/tree/lib/src/api.panack" <<'PANACK'
pub pure pick(items: [Nat], index: Nat): Nat { items[index] }
PANACK
cat > "$work/tree/app/panack.json" <<JSON
{"schema":1,"package":"map.app","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","entry":"main.panack","exports":{},"dependencies":{"lib":{"path":"../lib"}}}
JSON
cat > "$work/tree/app/src/main.panack" <<'PANACK'
import lib/api::{pick}
main(): Void { print(pick([1], 0)) }
PANACK
unset PANACKELTY_BOOTSTRAP_ROOT
invoke() { "$panack" "$@" > "$work/out" 2> "$work/error" || { cat "$work/error" >&2; return 1; }; }
reject() { if "$panack" "$@" > "$work/out" 2> "$work/error"; then fail "unexpected success: $*"; fi; test ! -s "$work/out" || fail 'partial output'; test -s "$work/error" || fail 'missing diagnostic'; }
manifest=$work/tree/app/panack.json
invoke deps lock --project "$manifest"
case_name=project-source-map-byte-identity
invoke compile --project "$manifest" -o "$work/plain.bc"
invoke compile --project "$manifest" -o "$work/tree/app.bc" --source-map "$work/tree/app.pmap"
cmp "$work/plain.bc" "$work/tree/app.bc" || fail 'mapping changed bytecode'
pass
# Read actual function order from the native disassembler, not emitted-name guesses.
"$root/panack-vm" disasm "$work/tree/app.bc" > "$work/listing"
pick=$(awk -F '|' 'BEGIN { i=-1 } /^FUNCTION\|/ {i++; if ($2 ~ /pick"$/) print i}' "$work/listing")
main=$(awk -F '|' 'BEGIN { i=-1 } /^FUNCTION\|/ {i++; if ($2 == "\"main\"") print i}' "$work/listing")
test -n "$pick" && test -n "$main" || fail 'missing emitted functions'
lookup() { invoke locate --project "$manifest" "$work/tree/app.bc" --source-map "$work/tree/app.pmap" "$@"; }
case_name=project-source-map-whole-stack
: > "$work/inspections"
lookup --frame "$pick" 2 --frame "$main" 3
test "$(wc -l < "$work/inspections" | tr -d " ")" = 1 || fail "batch repeated inspection"
contains "$work/out" 'frame: 0'
contains "$work/out" 'frame: 1'
contains "$work/out" 'expression: items[index]'
contains "$work/out" 'project/../../lib/src/api.panack:pick'
contains "$work/out" 'project/main.panack:main'
cp "$work/out" "$work/expected"
lookup --function pick --instruction 2
contains "$work/out" 'expression: items[index]'
lookup --source-file project/main.panack --source-at 2 22
contains "$work/out" 'Source: pick([1], 0)'
pass
case_name=project-source-map-all-or-nothing
reject locate --project "$manifest" "$work/tree/app.bc" --source-map "$work/tree/app.pmap" --frame "$pick" 2 --frame 4294967295 0
contains "$work/error" 'function index is out of range'
reject locate --project "$manifest" "$work/tree/app.bc" --source-map "$work/tree/app.pmap" --frame "$pick" 2 --frame "$main" 4294967295
contains "$work/error" 'instruction index is out of range'
pass
case_name=project-source-map-maximum-batch
set --
index=0
while [ "$index" -lt 32 ]; do set -- "$@" --frame "$pick" 2; index=$((index + 1)); done
: > "$work/inspections"
lookup "$@"
contains "$work/out" 'frame: 31'
test "$(wc -l < "$work/inspections" | tr -d ' ')" = 1 || fail '32 frames repeated inspection'
reject locate --project "$manifest" "$work/tree/app.bc" --source-map "$work/tree/app.pmap" "$@" --frame "$pick" 2
contains "$work/error" 'source-map usage'
pass
case_name=project-source-map-resolved-graph-identity
cp "$work/tree/lib/panack.json" "$work/library-manifest"
sed 's/"api":"api.panack"/"api":"api.panack","spare":"api.panack"/' "$work/library-manifest" > "$work/tree/lib/panack.json"
invoke deps update --project "$manifest"
invoke compile --project "$manifest" -o "$work/graph-change.bc"
cmp "$work/plain.bc" "$work/graph-change.bc" || fail 'unused export changed executable'
reject locate --project "$manifest" "$work/tree/app.bc" --source-map "$work/tree/app.pmap" --frame "$pick" 2
contains "$work/error" 'cannot validate the source map'
cp "$work/library-manifest" "$work/tree/lib/panack.json"
invoke deps update --project "$manifest"
pass
case_name=project-source-map-relocation
mv "$work/tree" "$work/relocated"
mkdir "$work/tree"
# Restore the same relative layout at a different absolute path.
manifest=$work/relocated/app/panack.json
invoke locate --project "$manifest" "$work/relocated/app.bc" --source-map "$work/relocated/app.pmap" --frame "$pick" 2 --frame "$main" 3
cmp "$work/expected" "$work/out" || fail 'relocation changed locations'
pass
case_name=project-source-map-stale-and-corrupt
printf '\n// Changed source snapshot\n' >> "$work/relocated/lib/src/api.panack"
reject locate --project "$manifest" "$work/relocated/app.bc" --source-map "$work/relocated/app.pmap" --frame "$pick" 2
contains "$work/error" 'cannot validate the source map'
# Restore exact original bytes rather than relying on the editor's newline behaviour.
printf 'pub pure pick(items: [Nat], index: Nat): Nat { items[index] }\n' > "$work/relocated/lib/src/api.panack"
cp "$work/relocated/app.pmap" "$work/map.saved"
printf 'wrong map' > "$work/relocated/app.pmap"
reject locate --project "$manifest" "$work/relocated/app.bc" --source-map "$work/relocated/app.pmap" --frame "$pick" 2
contains "$work/error" 'cannot validate the source map'
cp "$work/map.saved" "$work/relocated/app.pmap"
printf 'wrong artifact' > "$work/relocated/app.bc"
reject locate --project "$manifest" "$work/relocated/app.bc" --source-map "$work/relocated/app.pmap" --frame "$pick" 2
contains "$work/error" 'cannot validate the compiled artifact'
pass
case_name=project-source-map-missing-lock
rm "$work/relocated/app/panack.lock.json"
reject locate --project "$manifest" "$work/relocated/app.bc" --source-map "$work/relocated/app.pmap" --frame "$pick" 2
test ! -f "$work/relocated/app/panack.lock.json" || fail 'lookup created lock'
contains "$work/error" 'PKG_LOCK_MISSING'
pass
