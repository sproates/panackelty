#!/bin/sh
. tests/unit/harness/common.sh
running=
trap 'status=$?; if [ -n "$running" ]; then kill "$running" 2>/dev/null || :; fi; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
panack=$root/bin/panack
HOME="$work/home with spaces"; export HOME
mkdir -p "$HOME" "$work/app/src" "$work/elsewhere"
store=$HOME/.local/share/panackelty/applications-v1
registry=$store/registry
version=$(cat VERSION)
package=example.lifecycle
commands='"life-tool":"main.panack","old-tool":"main.panack"'
prepare() {
    cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"$package","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"commands":{$commands}}
JSON
    printf 'main(): Void { print("%s") }\n' "$1" > "$work/app/src/main.panack"
    COPYFILE_DISABLE=1 tar --format ustar -czf "$work/application.tar.gz" -C "$work/app" .
}
reject() {
    message=$1; shift
    if "$panack" "$@" > "$work/out" 2> "$work/error"; then fail "accepted: $message"; fi
    contains "$work/error" "$message"
}
current() { awk '$1=="life-tool" {print $2}' "$registry"; }
case_name=application-update-recorded-source-and-atomic-command-set
prepare first
(cd "$work" && "$panack" install application.tar.gz --offline > "$work/out" 2> "$work/error")
first=$(current)
commands='"life-tool":"main.panack","new-tool":"main.panack"'
prepare second
(cd "$work/elsewhere" && "$panack" update life-tool --offline > "$work/out" 2> "$work/error")
second=$(current)
test "$first" != "$second" || fail 'update did not replace revision'
"$panack" new-tool > "$work/out"; contains "$work/out" second
reject 'unknown installed command' old-tool
"$panack" info life-tool > "$work/out"; contains "$work/out" "$(cd "$work" && pwd -P)/application.tar.gz"
test "$(cat "$store/versions/$second/previous")" = "$first $(cat "$store/receipts/$first")" || fail 'previous pin missing'
pass
case_name=application-update-failures-preserve-prior-records
cp "$work/application.tar.gz" "$work/lifecycle.tar.gz"
package=example.other; commands='"occupied-tool":"main.panack"'; prepare occupied
"$panack" install "$work/application.tar.gz" > "$work/out" 2> "$work/error"
package=example.lifecycle; commands='"life-tool":"main.panack","occupied-tool":"main.panack"'; prepare collision
cp "$registry" "$work/collision-before"
reject 'command already installed' update life-tool
cmp "$registry" "$work/collision-before" || fail 'collision changed registry'
"$panack" occupied-tool > "$work/out"; contains "$work/out" occupied
"$panack" uninstall occupied-tool > "$work/out" 2> "$work/error"
commands='"life-tool":"main.panack","new-tool":"main.panack"'
cp "$work/lifecycle.tar.gz" "$work/application.tar.gz"
cp "$registry" "$work/before"
package=example.wrong; prepare wrong
reject 'retain the installed package identity' update life-tool
cmp "$registry" "$work/before" || fail 'identity mismatch changed registry'
package=example.lifecycle; prepare third
reject 'checksum mismatch' update life-tool --sha256 0000000000000000000000000000000000000000000000000000000000000000
printf 'main(): Void { unknown() }\n' > "$work/app/src/main.panack"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/application.tar.gz" -C "$work/app" .
if "$panack" update life-tool > "$work/out" 2> "$work/error"; then fail 'bad compilation updated application'; fi
cmp "$registry" "$work/before" || fail 'failed update changed registry'
prepare third
mkdir "$work/failing-bin"
cat > "$work/failing-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */registry) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
chmod +x "$work/failing-bin/mv"
if PATH="$work/failing-bin:$PATH" "$panack" update life-tool > "$work/out" 2> "$work/error"; then fail 'failed publication accepted'; fi
cmp "$registry" "$work/before" || fail 'failed publication changed registry'
"$panack" life-tool > "$work/out"; contains "$work/out" second
pass
case_name=application-cleanup-retains-active-and-one-previous
"$panack" update life-tool --source "$work/application.tar.gz" --offline > "$work/out" 2> "$work/error"
third=$(current)
"$panack" cleanup > "$work/out" 2> "$work/error"
test ! -e "$store/versions/$first" || fail 'older revision retained'
test -d "$store/versions/$second" && test -d "$store/versions/$third" || fail 'active/previous revision deleted'
test "$(find "$store/versions" -mindepth 1 -maxdepth 1 | wc -l | tr -d ' ')" = 2 || fail 'orphan publication not reclaimed'
"$panack" life-tool > "$work/out"; contains "$work/out" third
pass
case_name=application-cleanup-integrity-and-interrupted-deletion
prepare fourth
"$panack" update life-tool > "$work/out" 2> "$work/error"
cp "$store/versions/$second/commands-bytecode/life-tool.bc" "$work/saved.bc"
printf changed >> "$store/versions/$second/commands-bytecode/life-tool.bc"
reject 'installed application changed' cleanup
test -d "$store/versions/$second" || fail 'altered revision deleted'
cp "$work/saved.bc" "$store/versions/$second/commands-bytecode/life-tool.bc"
cat > "$work/failing-bin/rm" <<'SH'
#!/bin/sh
for argument do
    case "$argument" in */retired/app.*)
        /bin/rm "$argument/source/src/main.panack"
        exit 1 ;;
    esac
done
exec /bin/rm "$@"
SH
chmod +x "$work/failing-bin/rm"
if PATH="$work/failing-bin:$PATH" "$panack" cleanup > "$work/out" 2> "$work/error"; then fail 'partial removal accepted'; fi
test -d "$store/retired/$second" || fail 'retirement state lost'
test ! -f "$store/retired/$second/source/src/main.panack" || fail 'removal did not reach partial state'
printf external > "$store/retired/$second/user-added.txt"
reject 'changed or new entries' cleanup
test -f "$store/retired/$second/user-added.txt" || fail 'external entry removed'
rm "$store/retired/$second/user-added.txt"
cp "$store/retired/$second/metadata" "$work/metadata-before"
printf changed >> "$store/retired/$second/metadata"
reject 'changed or new entries' cleanup
cp "$work/metadata-before" "$store/retired/$second/metadata"
"$panack" cleanup > "$work/out" 2> "$work/error"
test ! -e "$store/retired/$second" || fail 'partial deletion not recovered'
"$panack" life-tool > "$work/out"; contains "$work/out" fourth
pass
case_name=application-cleanup-refuses-use-and-keeps-running-assets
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
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/application.tar.gz" -C "$work/app" .
"$panack" update life-tool > "$work/out" 2> "$work/error"
mkfifo "$work/input"
exec 3<> "$work/input"
"$panack" life-tool < "$work/input" > "$work/running-output" 2> "$work/running-error" &
running=$!
attempt=0
while ! grep -Fq ready "$work/running-output" && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
contains "$work/running-output" ready
case_name=application-supervisor-interrupt-and-termination
kill -INT "$running"
status=0; wait "$running" || status=$?; running=
test "$status" = 130 || fail 'SIGINT status not preserved'
test -z "$(find "$store/leases" -mindepth 1 -maxdepth 1 -print)" || fail 'observed exit retained lease'
"$panack" life-tool < "$work/input" > "$work/running-output" 2> "$work/running-error" &
running=$!
attempt=0
while ! grep -Fq ready "$work/running-output" && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
contains "$work/running-output" ready
kill -TERM "$running"
status=0; wait "$running" || status=$?; running=
test "$status" = 143 || fail 'SIGTERM status not preserved'
test -z "$(find "$store/leases" -mindepth 1 -maxdepth 1 -print)" || fail 'terminated child retained lease'
pass
case_name=application-supervisor-death-retains-uncertain-lease
"$panack" life-tool < "$work/input" > "$work/running-output" 2> "$work/running-error" &
running=$!
attempt=0
while ! grep -Fq ready "$work/running-output" && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
contains "$work/running-output" ready
vm_pid=$(ps -axo pid=,ppid= | awk -v parent="$running" '$2==parent {print $1}')
test -n "$vm_pid" || fail 'supervised VM not found'
kill -KILL "$running"
status=0; wait "$running" 2>/dev/null || status=$?; running=
test "$status" = 137 || fail 'supervisor kill status missing'
reject 'active or uncertain application leases' cleanup
kill -TERM "$vm_pid"
attempt=0
while kill -0 "$vm_pid" 2>/dev/null && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
if kill -0 "$vm_pid" 2>/dev/null; then fail 'orphan test VM did not terminate'; fi
reject 'active or uncertain application leases' cleanup
# Test fixture recovery only, after this known child has stopped. Product code
# deliberately does not infer absence from a PID or clear uncertain leases.
for use in "$store/leases"/use.*; do rm "$use/supervisor"; rmdir "$use"; done
pass
case_name=application-cleanup-refuses-use-and-keeps-running-assets
"$panack" life-tool < "$work/input" > "$work/running-output" 2> "$work/running-error" &
running=$!
attempt=0
while ! grep -Fq ready "$work/running-output" && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
contains "$work/running-output" ready
"$panack" uninstall life-tool > "$work/out" 2> "$work/error"
reject 'active or uncertain application leases' cleanup
printf finish >&3
wait "$running"; running=
exec 3>&-
contains "$work/running-output" 'retained while running'
"$panack" cleanup > "$work/out" 2> "$work/error"
test -z "$(find "$store/versions" -mindepth 1 -maxdepth 1 -print)" || fail 'uninstalled revisions retained'
pass
case_name=application-cleanup-uncertain-and-unrecognised-state
mkdir "$store/leases/use.uncertain"
reject 'active or uncertain application leases' cleanup
rmdir "$store/leases/use.uncertain"
mkdir "$store/versions/unrelated"
printf keep > "$store/versions/unrelated/user-file"
"$panack" cleanup > "$work/out" 2> "$work/error"
contains "$work/error" 'Retained unrecognised'
test -f "$store/versions/unrelated/user-file" || fail 'unknown content removed'
# Active maintenance excludes readers before their revision lookup.
mkdir "$store/.use-lock"
reject 'maintenance or launch registration' list
rmdir "$store/.use-lock"
pass
