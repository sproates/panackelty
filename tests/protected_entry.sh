#!/bin/sh
# Deterministic protocol-3 entry tests using owned function-only fixture drivers.
set -eu
repository=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-entry.XXXXXXXX")
child=; other=
finish() {
    result=$?
    if [ -n "$child" ]; then kill -TERM "$child" 2>/dev/null || :; wait "$child" 2>/dev/null || :; fi
    if [ -n "$other" ]; then kill -TERM "$other" 2>/dev/null || :; wait "$other" 2>/dev/null || :; fi
    if [ "$result" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi
    rm -rf "$work"
}
trap finish 0
trap 'exit 1' HUP INT TERM
fail() { echo "protected entry: $*" >&2; exit 1; }
HOME=$work/home; export HOME
umask 077
root=$HOME/.local/opt/panackelty-installer
bundle=$root/bootstrap-v3
mkdir -p "$bundle" "$root/generations" "$root/releases" "$root/roots-v3" "$work/bin"
printf 'panackelty-installer-v3\n' > "$root/.installer"
cp scripts/protected-entry.sh "$bundle/dispatcher"
cp scripts/entry-library.sh "$bundle/entry-library.sh"
cp scripts/manager.sh "$bundle/manager.sh"
cp "${PROTECTED_ENTRY_RUNNER:-build/tools/application-runner}" "$bundle/supervisor"
chmod 700 "$bundle/dispatcher" "$bundle/supervisor"
sh -c 'exec 8>> "$1"; "$2" --lock-admission "$1" || exit; printf ready > "$3"; exec sleep 60' \
    admission "$root/admission-test" "$bundle/supervisor" "$work/admission-ready" &
child=$!
attempts=0
while [ ! -f "$work/admission-ready" ] && [ "$attempts" -lt 100 ]; do attempts=$((attempts+1)); sleep 0.01; done
[ -f "$work/admission-ready" ] || fail 'admission owner did not start'
if sh -c 'exec 8>> "$1"; "$2" --lock-admission "$1"' admission "$root/admission-test" "$bundle/supervisor" 2> "$work/error"; then fail 'concurrent admission accepted'; fi
kill -KILL "$child"; wait "$child" 2>/dev/null || :; child=
sh -c 'exec 8>> "$1"; "$2" --lock-admission "$1"' admission "$root/admission-test" "$bundle/supervisor"
ln -s "$root/admission-test" "$root/admission-alias"
if sh -c 'exec 8>> "$1"; "$2" --lock-admission "$1"' admission "$root/admission-alias" "$bundle/supervisor" 2> "$work/error"; then fail 'symlinked admission accepted'; fi
echo 'PASS admission exclusion and automatic release after killed owner'
mkdir "$work/prepared-lock" "$work/occupied-lock"
printf 'transaction\n' > "$work/prepared-lock/migration"
if "$bundle/supervisor" --publish-lock "$work/prepared-lock" "$work/occupied-lock" 2> "$work/error"; then fail 'lock publication replaced an existing owner'; fi
[ -f "$work/prepared-lock/migration" ] && [ ! -e "$work/occupied-lock/prepared-lock" ] || fail 'failed publication changed either lock'
rmdir "$work/occupied-lock"
"$bundle/supervisor" --publish-lock "$work/prepared-lock" "$work/occupied-lock"
[ ! -e "$work/prepared-lock" ] && [ -f "$work/occupied-lock/migration" ] || fail 'lock publication lost ownership marker'
echo 'PASS atomic lock publication refuses replacement and preserves marker'
printf '3\n' > "$bundle/entry-protocol"
hash() { if command -v sha256sum >/dev/null 2>&1; then sha256sum; else shasum -a 256; fi; }
for file in entry-library.sh manager.sh supervisor entry-protocol; do hash < "$bundle/$file" | awk '{print $1}' > "$bundle/$file.sha256"; done
slot1=releases/1.0.0-linux-x86_64-$(printf '%064d' 1)
slot2=releases/2.0.0-linux-x86_64-$(printf '%064d' 2)
slot3=releases/3.0.0-linux-x86_64-$(printf '%064d' 3)
for slot in "$slot1" "$slot2" "$slot3"; do
    mkdir -p "$root/$slot/libexec/panackelty" "$root/$slot/share/panackelty"
    printf '3\n' > "$root/$slot/share/panackelty/management-protocol"
    printf '1\n' > "$root/$slot/share/panackelty/runtime-entry"
    printf '1\n' > "$root/$slot/share/panackelty/invocation-lifetime"
    cat > "$root/$slot/libexec/panackelty/driver.sh" <<'DRIVER'
managed_driver() {
    generation=$1; runtime=$2; shift 2
    case "${1:-}" in
      echo) printf '%s\n' "$generation" "$runtime"; shift; printf '<%s>\n' "$@" ;;
      input) cat ;;
      exit) exit "$2" ;;
      hold) printf 'driver-ready\n'; while :; do sleep 1; done ;;
      background) sleep 60 & printf '%s\n' "$!" > "$ENTRY_BACKGROUND_PID"; printf 'background-ready\n' ;;
      *) return 3 ;;
    esac
}
managed_maintenance() {
    generation=$1; runtime=$2; shift 2
    root=${generation%/generations/*}
    [ -d "$root/.manager-lock-v3" ] && [ -d "$root/.launch-lock-v3" ] || return 19
    [ -z "$(find "$root/roots-v3" -mindepth 1 -print)" ] || return 20
    printf 'maintenance protected\n'
    if [ "${3:-}" = hold ]; then printf 'maintenance-ready\n'; while :; do sleep 1; done; fi
    if [ "${2:-}" = uninstall ]; then return 7; fi
}
DRIVER
    chmod 600 "$root/$slot/libexec/panackelty/driver.sh"
done
publish() {
    generation=$1; slot=$2
    mkdir "$root/.manager-lock-v3" "$root/.launch-lock-v3"
    mkdir "$root/generations/$generation"
    g=$root/generations/$generation
    printf '3\n' > "$g/protocol"; printf 'bootstrap-v3\n' > "$g/entry"
    printf '%s\n' "$slot" > "$g/runtime"; cp "$g/runtime" "$g/manager"
    printf '\n' > "$g/previous"; printf 'runtime\n' > "$g/bundled"; : > "$g/registry"
    cat "$g/protocol" "$g/entry" "$g/runtime" "$g/manager" "$g/previous" "$g/bundled" "$g/registry" | hash | awk '{print $1}' > "$g/digest"
    printf '%s\n' "$generation" > "$root/new-active"; mv "$root/new-active" "$root/active"
    rmdir "$root/.launch-lock-v3" "$root/.manager-lock-v3"
}
empty_roots() { [ -z "$(find "$root/roots-v3" -mindepth 1 -print)" ] || fail 'unexpected retained root'; }
wait_file() {
    attempts=0
    while [ ! -e "$1" ]; do
        attempts=$((attempts+1)); [ "$attempts" -lt 1000 ] || fail "timed out: $1"
        sleep 0.01
    done
}
publish gen.first "$slot1"
"$bundle/dispatcher" toolchain recover > "$work/out"
grep -F 'Recovered 0' "$work/out" >/dev/null
"$bundle/dispatcher" echo 'two words' '' ';not shell' > "$work/out"
grep -Fx "$root/generations/gen.first" "$work/out" >/dev/null
grep -Fx '<;not shell>' "$work/out" >/dev/null
empty_roots
printf 'one\ntwo\000\377\n' > "$work/input"
"$bundle/dispatcher" input < "$work/input" > "$work/out"; cmp "$work/input" "$work/out"
result=0; "$bundle/dispatcher" exit 7 || result=$?; [ "$result" -eq 7 ] || fail 'exit status changed'
empty_roots
sh "$root/$slot1/libexec/panackelty/driver.sh" echo > "$work/out"; [ ! -s "$work/out" ] || fail 'library executed standalone'
echo 'PASS protected entry arguments, input, status and function-only driver'
mv "$root/$slot1/share/panackelty/invocation-lifetime" "$work/lifetime-capability"
if "$bundle/dispatcher" echo > "$work/out" 2> "$work/error"; then fail 'runtime without lifetime discipline dispatched'; fi
[ ! -s "$work/out" ] || fail 'unsupported runtime driver executed'
mv "$work/lifetime-capability" "$root/$slot1/share/panackelty/invocation-lifetime"
empty_roots
echo 'PASS prefeature runtime cannot dispatch under recoverable entry'

# Pauses wrap native filesystem operations only; production has no test hooks.
ENTRY_REAL_MKDIR=$(command -v mkdir); ENTRY_REAL_RMDIR=$(command -v rmdir)
ENTRY_TEST_WORK=$work; ENTRY_TEST_ROOT=$root
export ENTRY_REAL_MKDIR ENTRY_REAL_RMDIR ENTRY_TEST_WORK ENTRY_TEST_ROOT
for utility in mkdir rmdir; do
    cat > "$work/bin/$utility" <<'SH'
#!/bin/sh
set -eu
name=${0##*/}
if [ "$name" = mkdir ]; then real=$ENTRY_REAL_MKDIR; else real=$ENTRY_REAL_RMDIR; fi
pause() {
    : > "$ENTRY_TEST_WORK/ready"
    attempts=0
    while [ ! -f "$ENTRY_TEST_WORK/release" ]; do
        attempts=$((attempts+1)); [ "$attempts" -lt 1000 ] || exit 99
        sleep 0.01
    done
}
if [ "${1:-}" = "$ENTRY_TEST_ROOT/.launch-lock-v3" ]; then
    if [ "$name:${ENTRY_TEST_PAUSE:-}" = mkdir:before ]; then pause; fi
    "$real" "$@"
    if [ "$name:${ENTRY_TEST_PAUSE:-}" = mkdir:locked ] || [ "$name:${ENTRY_TEST_PAUSE:-}" = rmdir:registered ]; then pause; fi
else "$real" "$@"; fi
SH
    chmod +x "$work/bin/$utility"
done
start_paused() {
    rm -f "$work/ready" "$work/release"
    PATH="$work/bin:$PATH" ENTRY_TEST_PAUSE=$1 "$bundle/dispatcher" echo > "$work/out" 2> "$work/error" &
    child=$!; wait_file "$work/ready"
}
resume() { : > "$work/release"; wait "$child"; child=; }
start_paused before
publish gen.second "$slot2"; publish gen.third "$slot3"
resume
grep -Fx "$root/$slot3" "$work/out" >/dev/null
empty_roots
echo 'PASS reader before gate observes committed selection after two changes'
start_paused locked
if "$bundle/dispatcher" cleanup > "$work/blocked" 2> "$work/blocked-error"; then fail 'maintenance bypassed held gate'; fi
[ ! -e "$root/.manager-lock-v3" ] || fail 'refused maintenance left its mutation lock'
resume
empty_roots
echo 'PASS maintenance cannot cross selection gate'
start_paused registered
publish gen.fourth "$slot1"; publish gen.fifth "$slot2"
if "$bundle/dispatcher" cleanup > "$work/blocked" 2> "$work/blocked-error"; then fail 'registered reader lost protection'; fi
grep -F 'execution roots' "$work/blocked-error" >/dev/null
resume
grep -Fx "$root/$slot3" "$work/out" >/dev/null
empty_roots
echo 'PASS registered reader retains original generation after two selections'
"$bundle/dispatcher" --runtime "$slot1" -- echo > "$work/out"
grep -Fx "$root/$slot1" "$work/out" >/dev/null
"$bundle/dispatcher" cleanup > "$work/out"; grep -Fx 'maintenance protected' "$work/out" >/dev/null
[ ! -e "$root/.launch-lock-v3" ] && [ ! -e "$root/.manager-lock-v3" ] || fail 'idle maintenance retained locks'
result=0; "$bundle/dispatcher" toolchain uninstall 8.0.0 > "$work/out" || result=$?
[ "$result" -eq 7 ] || fail 'maintenance result changed'
[ ! -e "$root/.launch-lock-v3" ] && [ ! -e "$root/.manager-lock-v3" ] || fail 'ordinary refusal retained locks'
mkdir "$root/roots-v3/uncertain"
if "$bundle/dispatcher" cleanup > "$work/out" 2> "$work/error"; then fail 'uncertain root ignored'; fi
rmdir "$root/roots-v3/uncertain"
echo 'PASS exact selection, idle maintenance and uncertain-root refusal'

start_paused registered
first_child=$child
mkdir "$work/second"
PATH="$work/bin:$PATH" ENTRY_TEST_WORK="$work/second" ENTRY_TEST_PAUSE=locked "$bundle/dispatcher" echo > "$work/second/out" 2> "$work/second/error" & other=$!
wait_file "$work/second/ready"
kill -TERM "$first_child"
: > "$work/release"
result=0; wait "$first_child" || result=$?; child=
[ "$result" -eq 143 ] || fail 'paused entry ignored signal'
[ -d "$root/.launch-lock-v3" ] || fail 'interrupted old owner removed replacement gate'
: > "$work/second/release"; wait "$other"; other=
# The interrupted first reader never handed off; its conservative root remains.
for abandoned in "$root/roots-v3/"*; do rm "$abandoned/supervisor"; rmdir "$abandoned"; done
echo 'PASS interrupted gate release preserves a subsequent reader gate'

for record in active protocol digest; do
    case "$record" in active) path=$root/active ;; *) path=$root/generations/gen.fifth/$record ;; esac
    cp "$path" "$work/original"
    case "$record" in active) printf 'gen.first\ngen.second\n' > "$path" ;; protocol) printf '99\n' > "$path" ;; digest) printf '%064d\n' 0 > "$path" ;; esac
    if "$bundle/dispatcher" echo > "$work/out" 2> "$work/error"; then fail "invalid $record accepted"; fi
    [ ! -s "$work/out" ] || fail 'invalid state executed driver'
    [ ! -e "$root/.launch-lock-v3" ] && [ ! -e "$root/.manager-lock-v3" ] || fail 'invalid state leaked acquired lock'
    empty_roots
    mv "$work/original" "$path"
done
echo 'PASS malformed selection, protocol and digest refuse before execution'

ENTRY_REAL_FIND=$(command -v find); export ENTRY_REAL_FIND
cat > "$work/bin/find" <<'SH'
#!/bin/sh
if [ "${1:-}" = "$ENTRY_TEST_ROOT/roots-v3" ] && [ "${2:-}" = -mindepth ]; then exit 73; fi
exec "$ENTRY_REAL_FIND" "$@"
SH
chmod +x "$work/bin/find"
if PATH="$work/bin:$PATH" "$bundle/dispatcher" cleanup > "$work/out" 2> "$work/error"; then fail 'root enumeration error treated as empty'; fi
grep -F 'cannot enumerate' "$work/error" >/dev/null
[ ! -e "$root/.launch-lock-v3" ] && [ ! -e "$root/.manager-lock-v3" ] || fail 'enumeration refusal leaked locks'
rm "$work/bin/find"
echo 'PASS execution-root enumeration failure refuses maintenance'

mkdir "$work/legacy-lease" "$work/failed-lease"
: > "$work/legacy-lease/supervisor"; : > "$work/failed-lease/supervisor"
result=0; "$bundle/supervisor" "$work/legacy-lease" /bin/sh -c 'exit 7' || result=$?
[ "$result" -eq 7 ] && [ ! -e "$work/legacy-lease" ] || fail 'legacy supervisor changed'
result=0; "$bundle/supervisor" --protected "$work/failed-lease" /missing-command 2> "$work/error" || result=$?
[ "$result" -eq 127 ] && [ -d "$work/failed-lease" ] || fail 'failed handoff lost protection'
echo 'PASS legacy supervisor compatibility and failed protected handoff'

"$bundle/dispatcher" hold > "$work/out" 2> "$work/error" & child=$!
attempts=0
while ! grep -q driver-ready "$work/out"; do
    attempts=$((attempts+1)); [ "$attempts" -lt 1000 ] || fail 'driver did not start'; sleep 0.01
done
kill -TERM "$child"
result=0; wait "$child" || result=$?; child=
[ "$result" -eq 143 ] || fail 'signal status changed'
[ -n "$(find "$root/roots-v3" -mindepth 1 -maxdepth 1 -print)" ] || fail 'signal uncertainty discarded'
if "$bundle/dispatcher" cleanup > "$work/out" 2> "$work/error"; then fail 'signal uncertainty did not block maintenance'; fi
echo 'PASS interrupted protected child retains conservative root'
for abandoned in "$root/roots-v3/"*; do rm "$abandoned/supervisor"; rmdir "$abandoned"; done
"$bundle/dispatcher" hold > "$work/out" 2> "$work/error" & child=$!
attempts=0
while ! grep -q driver-ready "$work/out"; do attempts=$((attempts+1)); [ "$attempts" -lt 1000 ] || fail 'driver did not start'; sleep 0.01; done
driver_pid=$(ps -axo pid=,ppid= | awk -v parent="$child" '$2==parent {print $1}')
[ -n "$driver_pid" ] || fail 'supervised driver not found'
kill -KILL "$child"; wait "$child" 2>/dev/null || :; child=
if "$bundle/dispatcher" toolchain recover > "$work/out" 2> "$work/error"; then fail 'recovered live orphan driver'; fi
grep -F 'prevent recovery' "$work/error" >/dev/null
kill -TERM "$driver_pid"
# The fixture driver can leave its one-second sleep child; recovery must wait
# for its inherited reference too, rather than treating the dead driver as proof.
attempts=0
until "$bundle/dispatcher" toolchain recover > "$work/out" 2> "$work/error"; do
    attempts=$((attempts+1)); [ "$attempts" -lt 200 ] || fail 'dead invocation was not recoverable'; sleep 0.02
done
empty_roots
grep -F 'Recovered 1' "$work/out" >/dev/null
"$bundle/dispatcher" toolchain recover > "$work/out"; grep -F 'Recovered 0' "$work/out" >/dev/null
echo 'PASS killed supervisor retains live orphan and permits verified recovery after exit'

ENTRY_BACKGROUND_PID=$work/background-pid; export ENTRY_BACKGROUND_PID
"$bundle/dispatcher" background > "$work/out" 2> "$work/error"
background_pid=$(cat "$ENTRY_BACKGROUND_PID")
[ -n "$(find "$root/roots-v3" -mindepth 1 -maxdepth 1 -print)" ] || fail 'successful parent discarded a live descendant root'
if "$bundle/dispatcher" toolchain recover > "$work/out" 2> "$work/error"; then fail 'recovered live background descendant'; fi
kill -TERM "$background_pid"
attempts=0
until "$bundle/dispatcher" toolchain recover > "$work/out" 2> "$work/error"; do
    attempts=$((attempts+1)); [ "$attempts" -lt 200 ] || fail 'background root not recoverable'; sleep 0.02
done
empty_roots
echo 'PASS normal exit preserves descendant lifetime until its final descriptor closes'

mkdir "$root/roots-v3/use.dead" "$root/roots-v3/use.unknown"
printf 'panack-invocation-v1\n999999\n' > "$root/roots-v3/use.dead/supervisor"
printf '999999\n' > "$root/roots-v3/use.unknown/supervisor"
if "$bundle/dispatcher" toolchain recover > "$work/out" 2> "$work/error"; then fail 'legacy record inferred dead from PID'; fi
[ -f "$root/roots-v3/use.dead/supervisor" ] || fail 'partial preflight moved another record'
rm "$root/roots-v3/use.unknown/supervisor"; rmdir "$root/roots-v3/use.unknown"
printf external > "$root/roots-v3/use.dead/external"
if "$bundle/dispatcher" toolchain recover > "$work/out" 2> "$work/error"; then fail 'unknown record contents removed'; fi
rm "$root/roots-v3/use.dead/external"
mv "$root/roots-v3/use.dead/supervisor" "$work/lease-record"
ln -s "$work/lease-record" "$root/roots-v3/use.dead/supervisor"
if "$bundle/dispatcher" toolchain recover > "$work/out" 2> "$work/error"; then fail 'symlinked record accepted'; fi
rm "$root/roots-v3/use.dead/supervisor"; mv "$work/lease-record" "$root/roots-v3/use.dead/supervisor"
"$bundle/dispatcher" toolchain recover > "$work/out"
[ -f "$root/recovered-invocations/use.dead/supervisor" ] || fail 'complete recovery evidence not retained'
empty_roots
echo 'PASS legacy, added-file and symlink refusals preserve the complete preflight'

mkdir "$root/.manager-lock-v3"
if "$bundle/dispatcher" toolchain recover > "$work/out" 2> "$work/error"; then fail 'unknown mutation lock cleared'; fi
[ -d "$root/.manager-lock-v3" ] || fail 'mutation lock removed'
rmdir "$root/.manager-lock-v3"
mkdir "$root/.launch-lock-v3"
if "$bundle/dispatcher" toolchain recover > "$work/out" 2> "$work/error"; then fail 'unknown launch lock cleared'; fi
rmdir "$root/.launch-lock-v3"
echo 'PASS recovery refuses unknown gates and mutations'

"$bundle/dispatcher" toolchain uninstall hold > "$work/out" 2> "$work/error" & child=$!
attempts=0
while ! grep -q maintenance-ready "$work/out"; do
    attempts=$((attempts+1)); [ "$attempts" -lt 1000 ] || fail 'maintenance did not start'; sleep 0.01
done
kill -TERM "$child"
result=0; wait "$child" || result=$?; child=
[ "$result" -eq 143 ] || fail 'maintenance signal status changed'
[ -d "$root/.launch-lock-v3" ] && [ -d "$root/.manager-lock-v3" ] || fail 'interrupted maintenance released protection'
if "$bundle/dispatcher" echo > "$work/out" 2> "$work/error"; then fail 'interrupted maintenance allowed launch'; fi
echo 'PASS interrupted maintenance retains both locks'
echo 'Protected entry coordinator checks passed.'
