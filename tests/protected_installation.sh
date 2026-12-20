#!/bin/sh
. tests/unit/harness/common.sh
recovery_parent=; recovery_child=
trap 'status=$?; for process in "$recovery_parent" "$recovery_child"; do if [ -n "$process" ]; then kill -TERM "$process" 2>/dev/null || :; fi; done; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" "$work/recovery-error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
case $(uname -s)-$(uname -m) in Darwin-arm64) platform=macos-arm64 ;; Linux-x86_64) platform=linux-x86_64 ;; *) fail 'unsupported test platform';; esac
make -o panack-vm -o explain-tool -o build/tools/http-server.bc install DESTDIR="$work/stage" PREFIX=/panackelty > "$work/install.log"
HOME=$work/home; export HOME
mkdir "$HOME" "$work/assets" "$work/fault-bin"
prefix=$HOME/.local/opt/panackelty-installer
panack=$HOME/.local/bin/panack
archive() {
    printf '%s\n' "$1" > "$work/stage/panackelty/share/panackelty/VERSION"
    COPYFILE_DISABLE=1 tar --format ustar -czf "$work/assets/$1.tar.gz" -C "$work/stage" panackelty
    if command -v sha256sum >/dev/null; then digest=$(sha256sum < "$work/assets/$1.tar.gz"); else digest=$(shasum -a 256 < "$work/assets/$1.tar.gz"); fi
    printf '%s\n' "${digest%% *}" > "$work/assets/$1.digest"
}
install_version() {
    env -u SUDO_USER sh scripts/install.sh --version "$1" --archive "$work/assets/$1.tar.gz" --sha256 "$(cat "$work/assets/$1.digest")" --no-configure-path > "$work/out" 2> "$work/error"
}
slot_for() { printf '%s-%s-%s\n' "$1" "$platform" "$(cat "$work/assets/$1.digest")"; }
for version in 8.0.0 8.1.0 8.2.0 8.3.0; do archive "$version"; done
install_version 8.0.0
first=$(slot_for 8.0.0)
install_version 8.1.0
second=$(slot_for 8.1.0)
install_version 8.2.0
third=$(slot_for 8.2.0)
case_name=protected-public-paths-and-source-independence
"$panack" --version > "$work/out"; contains "$work/out" 8.2.0
"$prefix/current/bin/panack" --version > "$work/out"; contains "$work/out" 8.2.0
"$prefix/releases/$first/bin/panack" --version > "$work/out"; contains "$work/out" 8.0.0
"$prefix/current/bin/panack-http-server" --help > "$work/out"; contains "$work/out" 'Usage: panack-http-server'
"$prefix/releases/$first/bin/panack-http-server" --help > "$work/out"; contains "$work/out" 'Usage: panack-http-server'
"$panack" http-server --version > "$work/out"; contains "$work/out" "panackelty-http-server 1"
"$panack" info http-server > "$work/out"; contains "$work/out" "Owner: Panackelty distribution"
"$panack" init "$work/managed-tool" > "$work/out"
(cd "$work/managed-tool"; "$panack" run) > "$work/out"; contains "$work/out" "Hello from Panackelty!"
"$root/bin/panack" --version > "$work/out"; contains "$work/out" "$(cat VERSION)"
printf 'main(): Void { print("source checkout") }\n' > "$work/direct.panack"
"$root/bin/panack" "$work/direct.panack" > "$work/out"; contains "$work/out" 'source checkout'
"$root/bin/panack" deps --help > "$work/out"
"$root/bin/panack" list > "$work/out"
test -z "$(find "$prefix/roots-v3" -mindepth 1 -maxdepth 1 -print)" || fail 'public entry leaked a root'
pass
case_name=installed-invocation-recovery-core-and-application
# Later retirement cases deliberately retain all three fixture versions.
for slot in "$first" "$second" "$third"; do printf 'yes\n' > "$prefix/runtime-records/$slot/explicit"; done
mkdir -p "$work/recovery-app/src"
cat > "$work/recovery-app/src/main.panack" <<'PANACK'
import stdlib/console as console
main(): Void {
  print("recovery-ready")
  match console.read(32) { Ok(data) => {}, Error(problem) => {} }
}
PANACK
cat > "$work/recovery-app/panack.json" <<'JSON'
{"schema":1,"package":"example.recovery","version":"1.0.0","language":"modules-v1","toolchain":"8.2.0","source":"src","entry":"main.panack","exports":{},"dependencies":{},"commands":{"recovery-tool":"main.panack"}}
JSON
"$panack" install --path "$work/recovery-app" --offline > "$work/out" 2> "$work/error"
mkfifo "$work/recovery-input"; exec 3<> "$work/recovery-input"
for invocation in "$work/recovery-app/src/main.panack" recovery-tool project; do
    before=$(cat "$prefix/active")
    if [ "$invocation" = project ]; then
        (cd "$work/recovery-app"; exec "$panack" run) < "$work/recovery-input" > "$work/recovery-out" 2> "$work/recovery-error" & recovery_parent=$!
    else
        "$panack" "$invocation" < "$work/recovery-input" > "$work/recovery-out" 2> "$work/recovery-error" & recovery_parent=$!
    fi
    attempts=0
    while ! grep -Fq recovery-ready "$work/recovery-out"; do
        attempts=$((attempts+1)); test "$attempts" -lt 1000 || fail 'invocation did not start'; sleep 0.01
    done
    recovery_child=$(ps -axo pid=,ppid= | awk -v parent="$recovery_parent" '$2==parent {print $1}')
    test -n "$recovery_child" || fail 'invocation child missing'
    kill -KILL "$recovery_parent"; wait "$recovery_parent" 2>/dev/null || :; recovery_parent=
    if "$panack" toolchain recover > "$work/out" 2> "$work/error"; then fail 'live installed child recovered'; fi
    contains "$work/error" 'prevent recovery'
    kill -TERM "$recovery_child"; recovery_child=
    attempts=0
    until "$panack" toolchain recover > "$work/out" 2> "$work/error"; do
        attempts=$((attempts+1)); test "$attempts" -lt 200 || fail 'dead installed child not recovered'; sleep 0.02
    done
    test "$(cat "$prefix/active")" = "$before" || fail 'recovery changed generation'
    test -z "$(find "$prefix/roots-v3" -mindepth 1 -maxdepth 1 -print)" || fail 'recovery left execution roots'
    "$panack" cleanup > "$work/out" 2> "$work/error"
done
pass
case_name=old-bootstrap-keeps-new-applications-conservative
for item in supervisor entry-library.sh; do
    cp "$prefix/bootstrap-v3/$item" "$work/saved-$item"
    cp "$prefix/bootstrap-v3/$item.sha256" "$work/saved-$item.sha256"
done
${CC:-cc} -O2 -std=c11 -Wall -Wextra -Werror tests/fixtures/invocation_recovery/prefeature_runner.c -o "$work/prefeature-supervisor"
cp "$work/prefeature-supervisor" "$prefix/bootstrap-v3/supervisor"
cp tests/fixtures/invocation_recovery/prefeature_entry.sh "$prefix/bootstrap-v3/entry-library.sh"
for item in supervisor entry-library.sh; do
    if command -v sha256sum >/dev/null; then identity=$(sha256sum < "$prefix/bootstrap-v3/$item"); else identity=$(shasum -a 256 < "$prefix/bootstrap-v3/$item"); fi
    printf '%s\n' "${identity%% *}" > "$prefix/bootstrap-v3/$item.sha256"
done
"$panack" recovery-tool < "$work/recovery-input" > "$work/recovery-out" 2> "$work/recovery-error" & recovery_parent=$!
attempts=0
while ! grep -Fq recovery-ready "$work/recovery-out"; do
    attempts=$((attempts+1)); test "$attempts" -lt 1000 || fail 'old-bootstrap application did not start'; sleep 0.01
done
for record in "$prefix/roots-v3"/*/supervisor; do
    if grep -Fq panack-invocation-v1 "$record"; then fail 'old bootstrap falsely acquired recoverable records'; fi
done
printf finish >&3
wait "$recovery_parent"; recovery_parent=
if "$panack" toolchain recover > "$work/out" 2> "$work/error"; then fail 'old bootstrap claimed recovery support'; fi
contains "$work/error" 'recovery-capable protected bootstrap'
for item in supervisor entry-library.sh; do
    cp "$work/saved-$item" "$prefix/bootstrap-v3/$item"
    cp "$work/saved-$item.sha256" "$prefix/bootstrap-v3/$item.sha256"
done
test -z "$(find "$prefix/roots-v3" -mindepth 1 -maxdepth 1 -print)" || fail 'old-bootstrap invocation left a live root'
exec 3>&-
"$panack" uninstall recovery-tool > "$work/out" 2> "$work/error"
pass
case_name=protected-retention-and-explicit-intent
for version in 8.1.0 8.2.0; do
    if "$panack" toolchain uninstall "$version" > "$work/out" 2> "$work/error"; then fail 'retained selection removed'; fi
    test -f "$prefix/runtime-records/$(slot_for "$version")/explicit" || fail 'refusal cleared explicit intent'
done
mkdir "$prefix/roots-v3/use.uncertain"
if "$panack" cleanup > "$work/out" 2> "$work/error"; then fail 'uncertain root bypassed'; fi
rmdir "$prefix/roots-v3/use.uncertain"
"$panack" cleanup > "$work/out" 2> "$work/error"
test -d "$prefix/releases/$first" || fail 'cleanup consumed explicit intent'
"$panack" toolchain uninstall 8.0.0 > "$work/out" 2> "$work/error"
test ! -e "$prefix/releases/$first" && test ! -e "$prefix/runtime-records/$first" || fail 'retirement left live bytes or receipt'
test -f "$prefix/retirement-records/$first/receipt/explicit" || fail 'retirement lost original intent'
pass
case_name=protected-tombstone-reinstallation
install_version 8.0.0
test -d "$prefix/releases/$first" && test -f "$prefix/runtime-records/$first/tree" || fail 'reinstallation did not restore verified identity'
test ! -e "$prefix/retirement-records/$first" || fail 'reinstallation left active tombstone'
test -n "$(find "$prefix/retirement-history" -name slot -print)" || fail 'reinstallation lost receipt history'
install_version 8.1.0
pass
case_name=protected-retirement-resumes-after-move-and-refuses-additions
cat > "$work/fault-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */retired-runtimes/*) /bin/mv "$@"; exit 1 ;; esac; done
exec /bin/mv "$@"
SH
chmod +x "$work/fault-bin/mv"
if PATH="$work/fault-bin:$PATH" "$panack" toolchain uninstall 8.2.0 > "$work/out" 2> "$work/error"; then fail 'injected move failure accepted'; fi
test -d "$prefix/retired-runtimes/$third" || fail 'fault did not reach retirement'
printf 'unexpected\n' > "$prefix/retired-runtimes/$third/addition"
if "$panack" cleanup > "$work/out" 2> "$work/error"; then fail 'changed retirement deleted'; fi
test -f "$prefix/retired-runtimes/$third/addition" || fail 'changed retirement was modified'
rm "$prefix/retired-runtimes/$third/addition"
"$panack" toolchain uninstall 8.2.0 > "$work/out" 2> "$work/error"
test ! -e "$prefix/retired-runtimes/$third" || fail 'unchanged retirement did not resume'
pass
case_name=protected-retirement-resumes-before-move
install_version 8.3.0
cat > "$work/fault-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */retired-runtimes/*) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
if PATH="$work/fault-bin:$PATH" "$panack" toolchain uninstall 8.0.0 > "$work/out" 2> "$work/error"; then fail 'pre-move failure accepted'; fi
test -d "$prefix/releases/$first" && test -f "$prefix/retirement-records/$first/inventory" || fail 'fault did not leave prepared retirement'
"$panack" toolchain uninstall 8.0.0 > "$work/out" 2> "$work/error"
test ! -e "$prefix/releases/$first" || fail 'prepared retirement did not resume'
pass

case_name=protected-application-inventory-failure-stops-before-retirement
mkdir -p "$work/app/src"
cat > "$work/app/panack.json" <<'JSON'
{"schema":1,"package":"example.retire","version":"1.0.0","language":"modules-v1","toolchain":"8.3.0","source":"src","exports":{},"dependencies":{},"commands":{"inventory-tool":"main.panack"}}
JSON
printf 'main(): Void { print("inventory fixture") }\n' > "$work/app/src/main.panack"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/app.tar.gz" -C "$work/app" .
"$panack" install "$work/app.tar.gz" --offline > "$work/out" 2> "$work/error"
"$panack" uninstall inventory-tool > "$work/out" 2> "$work/error"
application_store=$HOME/.local/share/panackelty/applications-v1
revision=$(find "$application_store/versions" -mindepth 1 -maxdepth 1 -type d)
selected_runtime=$(cat "$prefix/generations/$(cat "$prefix/active")/runtime")
vm_path=$prefix/$selected_runtime/libexec/panackelty/panack-vm
mv "$vm_path" "$work/original-vm"
cat > "$vm_path" <<'SH'
#!/bin/sh
if [ "${3:-}" = app-entry-digests ]; then exit 73; fi
exec "$INVENTORY_REAL_VM" "$@"
SH
chmod 755 "$vm_path"
if INVENTORY_REAL_VM="$work/original-vm" "$panack" cleanup > "$work/out" 2> "$work/error"; then fail 'inventory failure accepted'; fi
test -d "$revision" || fail 'inventory failure retired application'
rm "$vm_path"; mv "$work/original-vm" "$vm_path"
"$panack" cleanup > "$work/out" 2> "$work/error"
test ! -d "$revision" || fail 'verified application cleanup failed'
pass
