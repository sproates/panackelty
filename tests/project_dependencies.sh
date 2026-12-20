#!/bin/sh
# Exercise public dependency commands against disposable publisher projects.
. tests/unit/harness/common.sh
holder=
trap 'status=$?; if [ -n "$holder" ]; then kill "$holder" 2>/dev/null || :; wait "$holder" 2>/dev/null || :; fi; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" "$work/my-tool/panack.json" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
panack=${PANACK_CREATION_COMMAND:-$root/bin/panack}
version=$(cat VERSION)
mkdir -p "$work/caller" "$work/library/src" "$work/archive/src"
library() {
    cat > "$1/panack.json" <<JSON
{"schema":1,"package":"$2","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{"api":"api.panack"},"dependencies":{}}
JSON
    printf 'pub pure answer(): Nat { %s }\n' "$3" > "$1/src/api.panack"
}
invoke() { "$panack" "$@" > "$work/out" 2> "$work/error"; }
reject() { if invoke "$@"; then fail "unexpected success: $*"; fi; test -s "$work/error" || fail 'missing diagnostic'; }
library "$work/library" example.local 41
library "$work/archive" example.archive 42
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/library.tar.gz" -C "$work/archive" .
invoke init "$work/my-tool"
project=$work/my-tool
manifest=$project/panack.json
lock=$project/panack.lock.json
state=$project/.panack_modules/.state/lock.json
case_name=dependency-add-path-and-alias-refusal
(cd "$work/caller"; invoke deps add local --path "$work/library" --project "$manifest")
contains "$manifest" '"path":"../library"'
cat > "$project/src/main.panack" <<'PANACK'
import local/api as local
main(): Void { print(local.answer()) }
PANACK
(cd "$project"; invoke run --frozen)
contains "$work/out" 41
cp "$manifest" "$work/path-manifest"; cp "$lock" "$work/path-lock"
reject deps add local --path "$work/archive" --project "$manifest"
cmp "$manifest" "$work/path-manifest" || fail 'duplicate changed manifest'
cmp "$lock" "$work/path-lock" || fail 'duplicate changed lock'
pass
case_name=dependency-add-archive-and-automatic-offline-preparation
(cd "$work/caller"; invoke deps add archive --archive ../library.tar.gz --project "$manifest" --offline)
contains "$manifest" '"archive":"../library.tar.gz"'
cat > "$project/src/main.panack" <<'PANACK'
import local/api as local
import archive/api as archive
main(): Void { print(local.answer() + archive.answer()) }
PANACK
(cd "$project"; invoke run --frozen)
contains "$work/out" 83
cp "$manifest" "$work/archive-manifest"; cp "$lock" "$work/archive-lock"; cp "$state" "$work/archive-state"
# Preserve the exact existing lock bytes, including noncanonical whitespace.
printf '\n' >> "$lock"
cp "$lock" "$work/formatted-lock"
rm -rf "$project/.panack_modules/example.archive"
reject run --project "$manifest" --frozen
test ! -d "$project/.panack_modules/example.archive" || fail 'frozen restored files'
invoke run --project "$manifest" --locked --offline
contains "$work/out" 83
cmp "$lock" "$work/formatted-lock" || fail 'automatic restore rewrote lock bytes'
rm -rf "$project/.panack_modules"
invoke run --project "$manifest" --offline
contains "$work/out" 83
cmp "$lock" "$work/formatted-lock" || fail 'cold preparation changed lock'
pass
case_name=automatic-preparation-refuses-altered-cache-and-state
printf 'changed\n' > "$project/.panack_modules/example.archive/src/api.panack"
reject run --project "$manifest"
contains "$project/.panack_modules/example.archive/src/api.panack" changed
cmp "$lock" "$work/formatted-lock" || fail 'damaged cache changed pins'
invoke deps restore --project "$manifest"
rm "$state"
reject run --project "$manifest"
contains "$work/error" 'PKG_CACHE_STATE_MISSING'
invoke deps restore --project "$manifest"
printf 'stale\n' > "$state"
reject run --project "$manifest"
contains "$state" stale
invoke deps restore --project "$manifest"
pass
case_name=automatic-first-lock-and-verification-only-modes
rm "$lock"; rm -rf "$project/.panack_modules"
reject run --project "$project/other.json"
test ! -e "$lock" || fail 'invalid project selection created lock'
test ! -e "$project/.panack_modules" || fail 'invalid selection acquired dependencies'
reject check --project "$manifest"
test ! -e "$lock" || fail 'check created lock'
reject compile --project "$manifest" -o "$work/refused.bc"
test ! -e "$lock" || fail 'compile created lock'
reject run --project "$manifest" --locked
reject run --project "$manifest" --frozen
test ! -e "$lock" || fail 'strict modes created lock'
invoke run --project "$manifest" --offline
contains "$work/out" 83
test -f "$lock" || fail 'default run did not create lock'
pass
case_name=dependency-add-bundled-http-and-portable-publication
invoke init "$work/http-tool"
invoke deps add http --project "$work/http-tool/panack.json" --offline
test -f "$work/http-tool/vendor/http/src/server.panack" || fail 'HTTP library not vendored'
(cd "$work/http-tool"; invoke pack --output "$work/http.tar.gz")
tar -tzf "$work/http.tar.gz" > "$work/listing"
contains "$work/listing" vendor/http/panack.json
absent "$work/listing" .panack-project.lock
pass
# Reconstruct reachable on-disk interruption boundaries from two actual commands.
# No fault-injection behaviour is added to the product.
record=$project/.panack-project-transaction
journal() {
    mkdir "$record"
    cp "$work/path-manifest" "$record/old-manifest"
    cp "$work/archive-manifest" "$record/new-manifest"
    cp "$work/path-lock" "$record/old-lock"
    cp "$work/archive-lock" "$record/new-lock"
    : > "$record/old-state"
    cp "$work/archive-state" "$record/new-state"
    printf 101 > "$record/presence"
    : > "$record/bundle"
}
case_name=interrupted-project-rollback-and-forward-recovery
journal
cp "$work/archive-manifest" "$manifest"; cp "$work/path-lock" "$lock"; rm -f "$state"
reject run --project "$manifest"
reject check --project "$manifest"
contains "$work/error" 'PKG_RECOVERY'
reject deps restore --project "$project/other.json" --offline
test -d "$record" || fail 'invalid project selection performed recovery'
invoke deps restore --project "$manifest" --offline
cmp "$manifest" "$work/path-manifest" || fail 'mixed publication not rolled back'
cmp "$lock" "$work/path-lock" || fail 'old pins not restored'
test ! -e "$record" || fail 'rollback left journal'
journal
cp "$work/archive-manifest" "$manifest"; cp "$work/archive-lock" "$lock"; rm -f "$state"
invoke deps restore --project "$manifest" --offline
cmp "$manifest" "$work/archive-manifest" || fail 'complete pair not retained'
cmp "$state" "$work/archive-state" || fail 'state not repaired last'
test ! -e "$record" || fail 'forward recovery left journal'
pass
case_name=recovery-refuses-edited-newly-published-dependency
journal
cp "$work/archive-manifest" "$manifest"; cp "$work/path-lock" "$lock"; rm -f "$state"
printf 'external edit\n' > "$project/.panack_modules/example.archive/src/api.panack"
reject deps restore --project "$manifest" --offline
cmp "$manifest" "$work/archive-manifest" || fail 'rollback overwrote manifest despite changed addition'
cmp "$lock" "$work/path-lock" || fail 'rollback overwrote lock despite changed addition'
test -d "$record" || fail 'changed addition lost recovery record'
cp "$work/archive/src/api.panack" "$project/.panack_modules/example.archive/src/api.panack"
invoke deps restore --project "$manifest" --offline
pass
case_name=recovery-preserves-original-absent-lock
journal
: > "$record/old-lock"; printf 001 > "$record/presence"
cp "$work/archive-manifest" "$manifest"; rm -f "$lock" "$state"
reject deps restore --project "$manifest" --offline
cmp "$manifest" "$work/path-manifest" || fail 'original manifest not recovered'
test ! -e "$lock" || fail 'original absent lock replaced'
test ! -e "$record" || fail 'absent-lock rollback left journal'
cp "$work/archive-manifest" "$manifest"; cp "$work/archive-lock" "$lock"; cp "$work/archive-state" "$state"
pass
case_name=recovery-refuses-external-edits-and-handles-final-cleanup
journal
printf '\n' >> "$manifest"
cp "$manifest" "$work/edited"
reject deps restore --project "$manifest" --offline
contains "$work/error" 'outside the interrupted operation'
cmp "$manifest" "$work/edited" || fail 'external edit overwritten'
test -d "$record" || fail 'conflicting journal discarded'
rm -rf "$record"
cp "$work/archive-manifest" "$manifest"
mkdir "$record"
invoke deps restore --project "$manifest" --offline
test ! -e "$record" || fail 'completed cleanup not recovered'
pass
case_name=project-lock-is-exclusive-and-released-on-process-exit
"$root/build/tools/application-runner" --project-exec "$project" /bin/sleep 30 &
holder=$!
# Wait until the existing lock is held, not merely until its persistent file exists.
attempt=0
while "$root/build/tools/application-runner" --project-exec "$project" /usr/bin/true 2> "$work/busy"; do
    attempt=$((attempt + 1)); test "$attempt" -lt 100 || fail 'holder did not acquire lock'
    sleep 0.01
done
reject deps restore --project "$manifest" --offline
contains "$work/error" 'busy'
kill "$holder"; wait "$holder" 2>/dev/null || :; holder=
invoke deps restore --project "$manifest" --offline
rm "$project/.panack-project.lock"
printf 'untouched\n' > "$work/lock-target"
ln -s "$work/lock-target" "$project/.panack-project.lock"
reject deps restore --project "$manifest" --offline
contains "$work/lock-target" untouched
pass
