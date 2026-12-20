#!/bin/sh
. tests/unit/harness/common.sh
running=
trap 'status=$?; if [ -n "$running" ]; then kill "$running" 2>/dev/null || :; fi; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
panack=${PANACK_RECOVERY_COMMAND:-$root/bin/panack}
HOME="$work/home with spaces"; export HOME
mkdir -p "$HOME" "$work/app/src"
store=$HOME/.local/share/panackelty/applications-v1
registry=$store/registry
version=$(cat VERSION)
package=example.recovery
commands='"repair-tool":"main.panack","old-tool":"main.panack"'
prepare() {
    cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"$package","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"commands":{$commands}}
JSON
    printf 'main(): Void { print("%s") }\n' "$1" > "$work/app/src/main.panack"
}
reject() {
    message=$1; shift
    cp "$registry" "$work/registry-before"
    if "$panack" "$@" > "$work/out" 2> "$work/error"; then fail "accepted: $message"; fi
    contains "$work/error" "$message"
    cmp "$registry" "$work/registry-before" || fail 'failure changed registry'
}
current() { awk '$1=="repair-tool" {print $2}' "$registry"; }
run() { "$panack" "$@" > "$work/out" 2> "$work/error"; }
case_name=application-repair-intact-and-legacy-no-op
prepare first
run install --path "$work/app" --offline
first=$(current)
cp "$registry" "$work/before"
run repair repair-tool --offline
cmp "$registry" "$work/before" || fail 'healthy repair activated a revision'
rm -rf "$store/recovery/$first"
run repair repair-tool
cmp "$registry" "$work/before" || fail 'legacy repair activated a revision'
test -f "$store/recovery/$first/runtime/panack-vm" || fail 'legacy recovery copy absent'
reject 'no retained previous revision' rollback repair-tool
pass
case_name=application-rollback-complete-commands-and-repeated-history
commands='"repair-tool":"main.panack","new-tool":"main.panack"'; prepare second
run update repair-tool --offline
second=$(current)
run rollback repair-tool
rolled=$(current)
test "$rolled" != "$first" || fail 'rollback reused mutable history'
run old-tool; contains "$work/out" first
reject 'unknown installed command' new-tool
run rollback repair-tool
run new-tool; contains "$work/out" second
run rollback repair-tool
run old-tool; contains "$work/out" first
pass
case_name=application-offline-exact-repair-without-publisher
mv "$work/app" "$work/publisher-unavailable"
for damaged in source/src/main.panack metadata runtime/panack-vm commands-bytecode/repair-tool.bc; do
    before=$(current)
    history=$(cat "$store/versions/$before/previous")
    printf damage > "$store/versions/$before/$damaged"
    run repair --offline repair-tool
    after=$(current)
    test "$before" != "$after" || fail 'damaged revision was reused'
    test "$(cat "$store/versions/$before/$damaged")" = damage || fail 'damaged original overwritten'
    test -f "$store/quarantine/$before" || fail 'damage not quarantined'
    test "$(cat "$store/versions/$after/previous")" = "$history" || fail 'repair lost rollback history'
    run old-tool; contains "$work/out" first
 done
before=$(current)
chmod 600 "$store/versions/$before/runtime/panack-vm"
run repair repair-tool
run old-tool; contains "$work/out" first
before=$(current)
rm -rf "$store/versions/$before"
run repair repair-tool
run old-tool; contains "$work/out" first
pass
case_name=application-recovery-copy-corruption-and-absence
before=$(current)
printf changed > "$store/recovery/$before/metadata"
run repair repair-tool
run old-tool; contains "$work/out" first
before=$(current)
cp "$store/recovery/$before/metadata" "$work/metadata"
printf changed > "$store/recovery/$before/metadata"
printf changed > "$store/versions/$before/metadata"
reject 'no verified recovery copy' repair repair-tool --offline
cp "$work/metadata" "$store/recovery/$before/metadata"
run repair repair-tool
before=$(current)
mv "$store/recovery/$before" "$work/held-backup"
ln -s "$work/held-backup" "$store/recovery/$before"
printf changed > "$store/versions/$before/metadata"
reject 'no verified recovery copy' repair repair-tool
rm "$store/recovery/$before"
reject 'no verified recovery copy' repair repair-tool
mv "$work/held-backup" "$store/recovery/$before"
run repair repair-tool
pass
case_name=application-rollback-collision-is-atomic
# Current content is first; its previous content is second (new-tool).
mv "$work/publisher-unavailable" "$work/app"
package=example.occupied; commands='"new-tool":"main.panack"'; prepare occupied
run install --path "$work/app" --offline
reject 'command already installed' rollback repair-tool
run old-tool; contains "$work/out" first
run uninstall new-tool
run rollback repair-tool
run new-tool; contains "$work/out" second
pass
case_name=application-rollback-can-recover-damaged-current-and-previous
before=$(current)
previous=$(awk '{print $1}' "$store/versions/$before/previous")
printf changed > "$store/versions/$before/metadata"
printf changed > "$store/versions/$previous/metadata"
run rollback repair-tool
run old-tool; contains "$work/out" first
run cleanup
contains "$work/error" 'Retained quarantined'
test -f "$store/versions/$previous/metadata" || fail 'quarantined previous deleted'
pass
case_name=application-recovery-publication-failure-retains-old-registration
mkdir "$work/failing-bin"
cat > "$work/failing-bin/mv" <<'FAILMV'
#!/bin/sh
for argument do case "$argument" in */registry) exit 1 ;; esac; done
exec /bin/mv "$@"
FAILMV
chmod +x "$work/failing-bin/mv"
cp "$registry" "$work/before"
if PATH="$work/failing-bin:$PATH" "$panack" rollback repair-tool > "$work/out" 2> "$work/error"; then fail 'failed activation accepted'; fi
cmp "$registry" "$work/before" || fail 'failed activation changed registry'
run old-tool; contains "$work/out" first
run cleanup
pass
case_name=application-recovery-retirement-resumes-and-preserves-external-files
# Make a healthy, unreferenced pair, then interrupt removal of its recovery copy.
package=example.extra; commands='"extra-tool":"main.panack"'; prepare extra
run install --path "$work/app" --offline
extra=$(awk '$1=="extra-tool" {print $2}' "$registry")
run uninstall extra-tool
cat > "$work/failing-bin/rm" <<'FAILRM'
#!/bin/sh
for argument do case "$argument" in */retired/recovery.app.*)
    /bin/rm "$argument/source/src/main.panack"
    exit 1 ;;
esac; done
exec /bin/rm "$@"
FAILRM
chmod +x "$work/failing-bin/rm"
if PATH="$work/failing-bin:$PATH" "$panack" cleanup > "$work/out" 2> "$work/error"; then fail 'partial deletion accepted'; fi
test -d "$store/retired/recovery.$extra" || fail 'recovery retirement not retained'
printf external > "$store/retired/recovery.$extra/external"
reject 'changed or new entries' cleanup
test -f "$store/retired/recovery.$extra/external" || fail 'external file removed'
rm "$store/retired/recovery.$extra/external"
run cleanup
test ! -e "$store/retired/recovery.$extra" && test ! -e "$store/recovery/$extra" && test ! -e "$store/receipts/$extra" || fail 'retirement incomplete'
pass
case_name=application-repair-preserves-assets-of-running-invocation
package=example.recovery; commands='"repair-tool":"main.panack"'; prepare ignored
cat > "$work/app/src/main.panack" <<'PANACK'
import stdlib/console as console
import stdlib/environment as environment
import stdlib/filesystem as files
import stdlib/path as paths
main(): Void {
  print("ready")
  match console.read(32) { Ok(data) => {}, Error(problem) => {} }
  root = environment.get("PANACKELTY_APPLICATION_ROOT").value_or("")
  match files.read(paths.from_text(root + "/asset.txt").value_or(paths.current()), 64) {
    Ok(data) => print(data.decode_utf8()), Error(problem) => print("lost asset")
  }
}
PANACK
printf 'retained while running\n' > "$work/app/asset.txt"
sed 's/"dependencies":{}/"dependencies":{},"files":["asset.txt"]/' "$work/app/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/app/panack.json"
run update repair-tool --offline
before=$(current)
mkfifo "$work/input"
exec 3<> "$work/input"
"$panack" repair-tool < "$work/input" > "$work/running-output" 2> "$work/running-error" &
running=$!
attempt=0
while ! grep -Fq ready "$work/running-output" && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
contains "$work/running-output" ready
printf changed > "$store/versions/$before/metadata"
run repair repair-tool
reject 'active or uncertain application leases' cleanup
printf finish >&3
wait "$running"; running=
exec 3>&-
contains "$work/running-output" 'retained while running'
run cleanup
pass
