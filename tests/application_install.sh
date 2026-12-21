#!/bin/sh
. tests/unit/harness/common.sh
trap 'status=$?; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
panack=$root/bin/panack
version=$(cat VERSION)
HOME="$work/home with spaces"; export HOME
mkdir -p "$HOME" "$work/app/src" "$work/cwd"
manifest() {
    cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"example.application","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"description":"Useful tools","commands":{$1}}
JSON
}
archive() { COPYFILE_DISABLE=1 tar --format ustar -czf "$work/application.tar.gz" -C "$work/app" .; }
reject() {
    message=$1; shift
    if "$panack" "$@" > "$work/out" 2> "$work/error"; then fail "accepted: $message"; fi
    contains "$work/error" "$message"
}
cat > "$work/app/src/main.panack" <<'SOURCE'
import stdlib/host as host
import stdlib/environment as environment
import stdlib/console as console
import stdlib/filesystem as files
import stdlib/path as paths
main(): Void {
  if host.arguments().len() > 0 && host.arguments()[0] == "--exit" { host.exit(23) }
  for argument in host.arguments() { print(argument) }
  print(environment.get("APPLICATION_TEST").value_or("missing"))
  host.stderr("application stderr")
  match files.write(paths.from_text("created-output.txt").value_or(paths.current()), "output".encode_utf8()) {
    Ok(done) => {}, Error(problem) => host.exit(6)
  }
  asset = environment.get("PANACKELTY_APPLICATION_ROOT").value_or("") + "/asset.txt"
  match files.read(paths.from_text(asset).value_or(paths.current()), 128) {
    Ok(data) => print(data.decode_utf8()), Error(problem) => host.exit(8)
  }
  match files.read(paths.from_text("input.txt").value_or(paths.current()), 128) {
    Ok(data) => print(data.decode_utf8()), Error(problem) => host.exit(7)
  }
  match console.read(128) {
    Ok(chunk) => match chunk { Some(data) => print(data.decode_utf8()), None() => {} }, Error(problem) => host.exit(9)
  }
}
SOURCE
printf 'main(): Void { print("second command") }\n' > "$work/app/src/other.panack"
printf 'retained asset\n' > "$work/app/asset.txt"
printf 'caller directory\n' > "$work/cwd/input.txt"
manifest '"hello-tool":"main.panack","other-tool":"other.panack"'
archive
case_name=application-install-multiple-commands-and-isolated-execution
"$panack" install "$work/application.tar.gz" --offline > "$work/out" 2> "$work/error"
contains "$work/error" 'Installed: panack hello-tool'
test ! -s "$work/out" || fail 'installation polluted stdout'
APPLICATION_TEST=retained; export APPLICATION_TEST
(cd "$work/cwd" && umask 022; printf stdin | PANACKELTY_APPLICATION_ROOT=/incorrect "$panack" hello-tool --help 'argument with spaces' > "$work/out" 2> "$work/app-error")
contains "$work/out" '--help'
contains "$work/out" 'argument with spaces'
contains "$work/out" retained
contains "$work/out" stdin
contains "$work/out" 'retained asset'
contains "$work/out" 'caller directory'
contains "$work/app-error" 'application stderr'
mode() { if [ "$(uname -s)" = Darwin ]; then stat -f %Lp "$1"; else stat -c %a "$1"; fi; }
test "$(mode "$work/cwd/created-output.txt")" = 644 || fail 'caller umask 022 not preserved'
rm "$work/cwd/created-output.txt"
(cd "$work/cwd" && umask 027; printf stdin | "$panack" hello-tool > "$work/out" 2> "$work/app-error")
test "$(mode "$work/cwd/created-output.txt")" = 640 || fail 'caller umask 027 not preserved'
env -u HOME "$panack" --help > "$work/core-help" 2> "$work/core-help-error"
contains "$work/core-help" 'usage: panack'
status=0
"$panack" hello-tool --exit > "$work/out" 2> "$work/error" || status=$?
test "$status" = 23 || fail 'application exit status not preserved'
mv "$work/app" "$work/moved-author-source"
(cd "$work/cwd" && "$panack" other-tool > "$work/out")
contains "$work/out" 'second command'
"$panack" list > "$work/out"
contains "$work/out" 'hello-tool  Useful tools'
"$panack" info hello-tool > "$work/out"
contains "$work/out" example.application
"$panack" --help > "$work/out"
contains "$work/out" other-tool
registry=$HOME/.local/share/panackelty/applications-v1/registry
cp "$registry" "$work/registry-before"
"$panack" install "$work/application.tar.gz" > "$work/out" 2> "$work/error"
contains "$work/error" 'Already installed'
cmp "$registry" "$work/registry-before" || fail 'idempotent install changed registry'
pass
case_name=application-rejections-preserve-installed-command
mv "$work/moved-author-source" "$work/app"
manifest '"other-tool":"other.panack"'
sed 's/example.application/example.collision/' "$work/app/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/app/panack.json"
archive
reject 'command already installed' install "$work/application.tar.gz"
cmp "$registry" "$work/registry-before" || fail 'collision changed registry'
manifest '"run":"main.panack"'; archive
reject 'reserved application command' install "$work/application.tar.gz"
manifest '"bad-tool":"../escape.panack"'; archive
reject 'parent, or non-portable' install "$work/application.tar.gz"
manifest '"bad-tool":"other.panack"'
sed "s/$version/0.1.0-alpha.1/; s/example.application/example.other_runtime/" "$work/app/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/app/panack.json"; archive
reject 'another application runtime requires a protected managed installation' install "$work/application.tar.gz"
manifest '"bad-tool":"other.panack"'; archive
reject 'checksum mismatch' install "$work/application.tar.gz" --sha256 0000000000000000000000000000000000000000000000000000000000000000
reject 'offline HTTPS installation or source replacement requires --sha256 DIGEST; install the exact URL online first' install https://example.invalid/application.tar.gz --offline
cmp "$registry" "$work/registry-before" || fail 'rejected offline install changed registry'
"$panack" other-tool > "$work/out"
contains "$work/out" 'second command'
pass
case_name=application-bytecode-corruption-and-whole-application-removal
mkfifo "$work/tool-input"
exec 3<> "$work/tool-input"
(cd "$work/cwd" && exec "$panack" hello-tool < "$work/tool-input" > "$work/running-output" 2> "$work/running-error") &
running_pid=$!
attempt=0
while ! grep -Fq 'caller directory' "$work/running-output" && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
contains "$work/running-output" 'caller directory'
revision=$(awk '$1=="hello-tool" {print $2}' "$registry")
revision_path=$HOME/.local/share/panackelty/applications-v1/versions/$revision
printf altered >> "$revision_path/commands-bytecode/other-tool.bc"
reject 'installed application changed' other-tool
"$panack" --help > "$work/core-help" 2> "$work/core-help-error"
contains "$work/core-help" 'usage: panack'
contains "$work/core-help-error" 'listing is unavailable'
"$panack" uninstall hello-tool > "$work/out" 2> "$work/error"
test ! -s "$registry" || fail 'uninstall left another command visible'
test -f "$revision_path/commands-bytecode/hello-tool.bc" || fail 'uninstall deleted retained revision'
printf finish >&3
wait "$running_pid"
exec 3>&-
contains "$work/running-output" finish
reject 'unknown installed command' other-tool
pass

case_name=application-publisher-lock-and-contained-dependencies
mkdir -p "$work/external/src"
cat > "$work/external/panack.json" <<JSON
{"schema":1,"package":"example.helper","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{"api":"api.panack"},"dependencies":{}}
JSON
printf 'pub pure answer(): Nat { 73 }\n' > "$work/external/src/api.panack"
manifest '"dependency-tool":"main.panack"'
sed 's/example.application/example.dependency_app/; s/"dependencies":{}/"dependencies":{"helper":{"path":"..\/external"}}/' "$work/app/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/app/panack.json"
printf 'import helper/api as helper\nmain(): Void { print(helper.answer()) }\n' > "$work/app/src/main.panack"
archive
reject 'publisher must include panack.lock.json' install "$work/application.tar.gz"
"$panack" deps lock --project "$work/app/panack.json" > "$work/out"
archive
reject 'outside the downloaded archive directory' install "$work/application.tar.gz"
mkdir "$work/app/vendor"
cp -R "$work/external" "$work/app/vendor/helper"
sed 's|../external|vendor/helper|' "$work/app/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/app/panack.json"
rm "$work/app/panack.lock.json"
"$panack" deps lock --project "$work/app/panack.json" > "$work/out"
archive
"$panack" install "$work/application.tar.gz" --offline > "$work/out" 2> "$work/error"
"$panack" dependency-tool > "$work/out"
contains "$work/out" 73
revision=$(awk '$1=="dependency-tool" {print $2}' "$registry")
cmp "$work/app/panack.lock.json" "$HOME/.local/share/panackelty/applications-v1/versions/$revision/source/panack.lock.json" || fail 'consumer rewrote publisher lock'
pass

case_name=application-compile-and-publication-failures
cp "$registry" "$work/registry-before"
manifest '"failed-tool":"main.panack"'
sed 's/example.application/example.failed_app/' "$work/app/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/app/panack.json"
rm "$work/app/panack.lock.json"
printf 'not valid source\n' > "$work/app/src/main.panack"
archive
reject 'error:' install "$work/application.tar.gz"
cmp "$registry" "$work/registry-before" || fail 'compile failure changed registry'
printf 'main(): Void { print("prepared") }\n' > "$work/app/src/main.panack"
archive
mkdir "$work/failing-bin"
cat > "$work/failing-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */registry) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
chmod +x "$work/failing-bin/mv"
if PATH="$work/failing-bin:$PATH" "$panack" install "$work/application.tar.gz" > "$work/out" 2> "$work/error"; then fail 'publication failure accepted'; fi
cmp "$registry" "$work/registry-before" || fail 'failed publication changed registry'
"$panack" dependency-tool > "$work/out"
contains "$work/out" 73
test ! -d "${registry%/*}/.lock" || fail 'failed publication left lock'
pass

case_name=application-overlapping-mutations-and-missing-final-newline
# Preserve a structurally valid registry without its optional final newline.
registry_text=$(cat "$registry")
printf '%s' "$registry_text" > "$registry"
"$panack" list > "$work/out"
contains "$work/out" dependency-tool
cat > "$work/failing-bin/mv" <<'SH'
#!/bin/sh
for argument do
    case "$argument" in
        */registry)
            : > "$APPLICATION_HOLD_READY"
            count=0
            while [ ! -e "$APPLICATION_HOLD_RELEASE" ] && [ "$count" -lt 100 ]; do count=$((count+1)); sleep 0.05; done
            [ -e "$APPLICATION_HOLD_RELEASE" ] || exit 1 ;;
    esac
done
exec /bin/mv "$@"
SH
APPLICATION_HOLD_READY=$work/ready; APPLICATION_HOLD_RELEASE=$work/release
export APPLICATION_HOLD_READY APPLICATION_HOLD_RELEASE
PATH="$work/failing-bin:$PATH" "$panack" install "$work/application.tar.gz" > "$work/held-out" 2> "$work/held-error" &
mutation_pid=$!
attempt=0
while [ ! -e "$work/ready" ] && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
if [ ! -e "$work/ready" ]; then cat "$work/held-error" >&2; fail 'mutation did not reach publication'; fi
reject 'installation is locked' uninstall dependency-tool
reject 'installation is locked' install "$work/application.tar.gz"
"$panack" dependency-tool > "$work/out"
contains "$work/out" 73
: > "$work/release"
wait "$mutation_pid"
"$panack" failed-tool > "$work/out"
contains "$work/out" prepared
pass

case_name=application-candidate-registry-size-boundary
cp "$registry" "$work/ordinary-registry"
revision=$(awk '$1=="dependency-tool" {print $2}' "$registry")
digest=$(awk '$1=="dependency-tool" {print $3}' "$registry")
awk -v revision="$revision" -v digest="$digest" '
    { print; size+=length($0)+1 }
    END { for(i=0;;i++) { line="filler-" i " " revision " " digest; if(size+length(line)+1>1048576)break; print line; size+=length(line)+1 } }
' "$registry" > "$work/full-registry"
cp "$work/full-registry" "$registry"
manifest '"limit-one":"main.panack","limit-two":"other.panack"'
sed 's/example.application/example.limit_app/' "$work/app/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/app/panack.json"
archive
reject 'registry exceeds its size limit' install "$work/application.tar.gz"
cmp "$registry" "$work/full-registry" || fail 'oversized candidate replaced registry'
"$panack" dependency-tool > "$work/out"
contains "$work/out" 73
cp "$work/ordinary-registry" "$registry"
pass

case_name=application-altered-runtime-and-assets
revision=$(awk '$1=="dependency-tool" {print $2}' "$registry")
revision_path=$HOME/.local/share/panackelty/applications-v1/versions/$revision
cp "$revision_path/source/asset.txt" "$work/asset-backup"
printf altered >> "$revision_path/source/asset.txt"
reject 'installed application changed' dependency-tool
cp "$work/asset-backup" "$revision_path/source/asset.txt"
cp "$revision_path/runtime/panack-vm" "$work/vm-backup"
printf altered >> "$revision_path/runtime/panack-vm"
reject 'installed application changed' dependency-tool
cp "$work/vm-backup" "$revision_path/runtime/panack-vm"
"$panack" dependency-tool > "$work/out"
contains "$work/out" 73
pass
