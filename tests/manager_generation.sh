#!/bin/sh
. tests/unit/harness/common.sh
core_pid=
mutation_pid=; installer_pid=
trap 'status=$?; for pid in "$core_pid" "$mutation_pid" "$installer_pid"; do if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; fi; done; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
version=$(cat VERSION)
case $(uname -s)-$(uname -m) in Darwin-arm64) platform=macos-arm64 ;; Linux-x86_64) platform=linux-x86_64 ;; *) fail 'unsupported test platform' ;; esac
make -o panack-vm -o explain-tool -o build/tools/http-server.bc install DESTDIR="$work/stage" PREFIX=/panackelty > "$work/install.log"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/runtime.tar.gz" -C "$work/stage" panackelty
if command -v sha256sum >/dev/null; then digest=$(sha256sum "$work/runtime.tar.gz"); else digest=$(shasum -a 256 "$work/runtime.tar.gz"); fi
digest=${digest%% *}
HOME="$work/home with spaces"; export HOME
mkdir -p "$HOME"
prefix=$HOME/.local/opt/panackelty-installer
store=$HOME/.local/share/panackelty/applications-v1
install_runtime() { env -u SUDO_USER sh scripts/install.sh --version "$version" --archive "$work/runtime.tar.gz" --sha256 "$digest" --no-configure-path "$@" > "$work/out" 2> "$work/error"; }
case_name=manager-first-install-and-generation-dispatch
install_runtime
panack=$HOME/.local/bin/panack
test "$(readlink "$panack")" = "$prefix/bootstrap-v3/dispatcher" || fail 'not using stable dispatcher'
test "$(cat "$prefix/.installer")" = panackelty-installer-v3 || fail 'old installer still authorised'
test "$(cat "$store/.owner")" = panackelty-applications-v3 || fail 'old app manager still authorised'
"$panack" --version > "$work/out"; contains "$work/out" "$version"
first=$(cat "$prefix/active")
install_runtime
test "$(cat "$prefix/active")" = "$first" || fail 'repeat selected a new generation'
test -z "$(find "$prefix/roots-v3" -mindepth 1 -maxdepth 1 -print)" || fail 'core invocation retained lease'
pass
case_name=manager-conflicting-identity-does-not-poison-retry
cp "$work/runtime.tar.gz" "$work/original.tar.gz"
original_digest=$digest
printf '\n# different archive for the same release\n' >> "$work/stage/panackelty/libexec/panackelty/dispatch.sh"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/runtime.tar.gz" -C "$work/stage" panackelty
if command -v sha256sum >/dev/null; then digest=$(sha256sum "$work/runtime.tar.gz"); else digest=$(shasum -a 256 "$work/runtime.tar.gz"); fi
digest=${digest%% *}
if install_runtime; then fail 'conflicting release accepted'; fi
contains "$work/error" 'conflicting archive bytes'
test ! -e "$prefix/releases/$version-$platform-$digest" || fail 'conflict published destination'
test "$(cat "$prefix/active")" = "$first" || fail 'conflict changed selection'
mv "$work/original.tar.gz" "$work/runtime.tar.gz"
digest=$original_digest
install_runtime
test "$(cat "$prefix/active")" = "$first" || fail 'retry changed selection'
pass
case_name=manager-application-publication-shares-generation
mkdir -p "$work/app/src"
cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"example.managed","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"commands":{"managed-tool":"main.panack"}}
JSON
printf 'main(): Void { print("managed application") }\n' > "$work/app/src/main.panack"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/app.tar.gz" -C "$work/app" .
"$panack" install "$work/app.tar.gz" --offline > "$work/out" 2> "$work/error"
second=$(cat "$prefix/active")
test "$second" != "$first" || fail 'app install did not publish generation'
cmp "$prefix/generations/$first/runtime" "$prefix/generations/$second/runtime" || fail 'app install changed default'
test ! -s "$store/registry" || fail 'legacy registry mutated'
"$panack" managed-tool > "$work/out"; contains "$work/out" 'managed application'
mkdir "$prefix/.manager-lock-v3"
if "$panack" uninstall managed-tool > "$work/out" 2> "$work/error"; then fail 'shared lock bypassed'; fi
contains "$work/error" 'installation is locked'
rmdir "$prefix/.manager-lock-v3"
# A stale projection cannot change authoritative dispatch.
rm "$prefix/current"; ln -s releases/not-selected "$prefix/current"
"$panack" --version > "$work/out"; contains "$work/out" "$version"
"$panack" managed-tool > "$work/out"; contains "$work/out" 'managed application'
install_runtime
test "$(cat "$prefix/active")" = "$second" || fail 'projection reconciliation changed generation'
pass
case_name=manager-old-installer-refusal-and-conservative-removal
# Run the actual pre-generation installer, not a model of its refusal.
cp tests/fixtures/installer_v1.sh "$work/old-install.sh"
if env -u SUDO_USER sh "$work/old-install.sh" --uninstall --no-configure-path > "$work/out" 2> "$work/error"; then fail 'old installer removed new layout'; fi
test -f "$prefix/active" || fail 'old installer changed manager'
if env -u SUDO_USER sh scripts/install.sh --uninstall --no-configure-path > "$work/out" 2> "$work/error"; then fail 'unreferenced-aware whole removal accepted'; fi
contains "$work/error" 'reference-aware removal'
"$panack" managed-tool > "$work/out"; contains "$work/out" 'managed application'
pass
case_name=manager-failed-generation-publication-preserves-active
mkdir "$work/failing-bin"
cat > "$work/failing-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */active) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
chmod +x "$work/failing-bin/mv"
if PATH="$work/failing-bin:$PATH" "$panack" uninstall managed-tool > "$work/out" 2> "$work/error"; then fail 'failed generation publication accepted'; fi
test "$(cat "$prefix/active")" = "$second" || fail 'failure changed selector'
"$panack" managed-tool > "$work/out"; contains "$work/out" 'managed application'
pass
case_name=manager-legacy-application-migration
# Separate HOME exercises real v1 app layout with its original runtime pins.
HOME="$work/legacy home"; export HOME
mkdir -p "$HOME"
"$root/bin/panack" install "$work/app.tar.gz" --offline > "$work/out" 2> "$work/error"
legacy_store=$HOME/.local/share/panackelty/applications-v1
cp "$legacy_store/registry" "$work/legacy-registry"
if install_runtime; then fail 'legacy migration lacked stopped-tools acknowledgement'; fi
contains "$work/error" 'migrate-managed-state'
mkdir "$legacy_store/leases/use.uncertain"
if install_runtime --migrate-managed-state; then fail 'uncertain invocation migrated'; fi
contains "$work/error" 'active or uncertain'
rmdir "$legacy_store/leases/use.uncertain"
install_runtime --migrate-managed-state
legacy_prefix=$HOME/.local/opt/panackelty-installer
selected=$(cat "$legacy_prefix/active")
cmp "$work/legacy-registry" "$legacy_prefix/generations/$selected/registry" || fail 'migration changed application pins'
"$HOME/.local/bin/panack" managed-tool > "$work/out"; contains "$work/out" 'managed application'
pass
case_name=manager-record-write-failure-never-publishes
panack=$HOME/.local/bin/panack
prefix=$legacy_prefix
before=$(cat "$prefix/active")
cat > "$work/failing-bin/mktemp" <<'SH'
#!/bin/sh
result=$(/usr/bin/mktemp "$@") || exit $?
case "$result" in */generations/gen.*) mkdir "$result/runtime" ;; esac
printf '%s\n' "$result"
SH
chmod +x "$work/failing-bin/mktemp"
if PATH="$work/failing-bin:$PATH" "$panack" uninstall managed-tool > "$work/out" 2> "$work/error"; then fail 'record write failure accepted'; fi
test "$(cat "$prefix/active")" = "$before" || fail 'record write failure committed'
rm "$work/failing-bin/mktemp"
"$panack" managed-tool > "$work/out"; contains "$work/out" 'managed application'
pass
case_name=manager-upgrade-keeps-running-core-and-versioned-manager
cat > "$work/block.panack" <<'PANACK'
import stdlib/console as console
import stdlib/environment as environment
main(): Void {
  print("ready")
  match console.read(32) { Ok(data) => {}, Error(problem) => {} }
  print(environment.get("PANACKELTY_VERSION").value_or("missing version"))
}
PANACK
mkfifo "$work/core-input"
exec 3<> "$work/core-input"
"$panack" run "$work/block.panack" < "$work/core-input" > "$work/core-out" 2> "$work/core-error" &
core_pid=$!
attempt=0
while ! grep -Fq ready "$work/core-out" && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
contains "$work/core-out" ready
old_version=$version
# Controlled release metadata fixture, not published-release interoperability.
version=0.1.0-alpha.17
# Keep the synthetic second release distinct when the source version advances.
case "$version" in "$old_version") version=0.1.0-alpha.18 ;; esac
printf '%s\n' "$version" > "$work/stage/panackelty/share/panackelty/VERSION"
printf '\n# Compatible manager implementation fixture.\n' >> "$work/stage/panackelty/libexec/panackelty/manager.sh"
sed '/driver_context=ordinary/a\
printf "selected versioned dispatcher\\n" > "$HOME/dispatch-proof"\
' "$work/stage/panackelty/libexec/panackelty/driver.sh" > "$work/dispatch-new"
cp "$work/dispatch-new" "$work/stage/panackelty/libexec/panackelty/driver.sh"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/runtime.tar.gz" -C "$work/stage" panackelty
if command -v sha256sum >/dev/null; then digest=$(sha256sum "$work/runtime.tar.gz"); else digest=$(shasum -a 256 "$work/runtime.tar.gz"); fi
digest=${digest%% *}
install_runtime
"$panack" --version > "$work/out"; contains "$work/out" "$version"
contains "$HOME/dispatch-proof" 'selected versioned dispatcher'
"$panack" managed-tool > "$work/out"; contains "$work/out" 'managed application'
printf finish >&3
wait "$core_pid"
core_pid=
exec 3>&-
contains "$work/core-out" "$old_version"
previous=$(cat "$prefix/generations/$(cat "$prefix/active")/previous")
test -n "$previous" || fail 'previous selection not retained'
pass
case_name=manager-macos-bootstrap-reads-same-generation
if [ "$(uname -s)" = Darwin ]; then
    sh scripts/macos/bootstrap.sh --version > "$work/out"
    contains "$work/out" "$version"
fi
pass
case_name=manager-reader-refreshes-after-lease-registration
mkdir "$work/reader-bin"
cat > "$work/reader-bin/find" <<'SH'
#!/bin/sh
for argument do
    case "$argument" in */panackelty-installer/bootstrap-v3)
        : > "$MANAGER_READY"
        n=0
        while [ ! -e "$MANAGER_RELEASE" ] && [ "$n" -lt 100 ]; do n=$((n+1)); sleep 0.05; done
        [ -e "$MANAGER_RELEASE" ] || exit 1 ;;
    esac
done
exec /usr/bin/find "$@"
SH
chmod +x "$work/reader-bin/find"
MANAGER_READY=$work/reader-ready; MANAGER_RELEASE=$work/reader-release
export MANAGER_READY MANAGER_RELEASE
PATH="$work/reader-bin:$PATH" "$panack" managed-tool > "$work/reader-out" 2> "$work/reader-error" &
reader_pid=$!
attempt=0
while [ ! -e "$MANAGER_READY" ] && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
test -e "$MANAGER_READY" || fail 'reader did not reach lease gate'
"$panack" uninstall managed-tool > "$work/out" 2> "$work/error"
"$panack" cleanup > "$work/out" 2> "$work/error"
: > "$MANAGER_RELEASE"
if wait "$reader_pid"; then fail 'stale reader ran removed command'; fi
contains "$work/reader-error" 'unknown installed command'
pass
case_name=manager-bootstrap-copy-failure-retries
HOME="$work/bootstrap-failure-home"; export HOME
mkdir -p "$HOME" "$work/copy-bin"
cat > "$work/copy-bin/cp" <<'SH'
#!/bin/sh
for argument do
    case "$argument" in */bootstrap-v3/manager.sh) /bin/cp "$@"; exit 1 ;; esac
done
exec /bin/cp "$@"
SH
chmod +x "$work/copy-bin/cp"
if (PATH="$work/copy-bin:$PATH"; export PATH; install_runtime); then fail 'bootstrap copy failure accepted'; fi
prefix=$HOME/.local/opt/panackelty-installer
test ! -e "$prefix/active" && test ! -e "$prefix/bootstrap-v3" || fail 'incomplete bootstrap published'
install_runtime --migrate-managed-state
"$HOME/.local/bin/panack" --version > "$work/out"; contains "$work/out" "$version"
pass
case_name=manager-postcommit-completion-recovery
HOME="$work/postcommit-home"; export HOME
mkdir -p "$HOME" "$work/commit-bin"
cat > "$work/commit-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */.installer) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
chmod +x "$work/commit-bin/mv"
if (PATH="$work/commit-bin:$PATH"; export PATH; install_runtime); then fail 'completion failure accepted'; fi
prefix=$HOME/.local/opt/panackelty-installer
store=$HOME/.local/share/panackelty/applications-v1
test -f "$prefix/active" || fail 'fault did not reach commit'
contains "$work/error" '--recover-managed-state'
test -d "$prefix/.lock" && test -d "$store/.lock" || fail 'legacy barriers missing'
: # Recovery owns exact matching lock reconciliation.
selected=$(cat "$prefix/active")
install_runtime --recover-managed-state
test "$(cat "$prefix/active")" = "$selected" || fail 'recovery changed committed selection'
test -f "$prefix/.lock/migrated" && test -f "$store/.lock/migrated" || fail 'recovery lost legacy barriers'
"$HOME/.local/bin/panack" --version > "$work/out"; contains "$work/out" "$version"
pass
case_name=manager-paused-legacy-installer-cannot-delete-migration
HOME="$work/paused-legacy-home"; export HOME
mkdir -p "$HOME" "$work/old-bin"
env -u SUDO_USER sh tests/fixtures/installer_v1.sh --version "$version" --archive "$work/runtime.tar.gz" --sha256 "$digest" --no-configure-path > "$work/out" 2> "$work/error"
cat > "$work/old-bin/mkdir" <<'SH'
#!/bin/sh
for argument do
    case "$argument" in */panackelty-installer/.lock)
        : > "$MANAGER_READY"
        n=0
        while [ ! -e "$MANAGER_RELEASE" ] && [ "$n" -lt 300 ]; do n=$((n+1)); sleep 0.05; done
        [ -e "$MANAGER_RELEASE" ] || exit 1 ;;
    esac
done
exec /bin/mkdir "$@"
SH
chmod +x "$work/old-bin/mkdir"
MANAGER_READY=$work/old-ready; MANAGER_RELEASE=$work/old-release
export MANAGER_READY MANAGER_RELEASE
PATH="$work/old-bin:$PATH" env -u SUDO_USER sh tests/fixtures/installer_v1.sh --uninstall --no-configure-path > "$work/old-out" 2> "$work/old-error" &
old_pid=$!
attempt=0
while [ ! -e "$MANAGER_READY" ] && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
test -e "$MANAGER_READY" || fail 'old installer did not pause after preflight'
install_runtime --migrate-managed-state
: > "$MANAGER_RELEASE"
if wait "$old_pid"; then fail 'paused old installer removed migrated state'; fi
contains "$work/old-error" 'installation locked'
"$HOME/.local/bin/panack" --version > "$work/out"; contains "$work/out" "$version"
pass

case_name=manager-precommit-recovery-preserves-unknown-records
HOME="$work/precommit-home"; export HOME
mkdir -p "$HOME"
cat > "$work/commit-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */active) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
if (PATH="$work/commit-bin:$PATH"; export PATH; install_runtime); then fail 'precommit fault accepted'; fi
prefix=$HOME/.local/opt/panackelty-installer
test ! -e "$prefix/active" && test -f "$prefix/migration-v3/new" || fail 'fault did not leave prepared migration'
printf 'unknown\n' > "$prefix/migration-v3/addition"
cp -R "$prefix/migration-v3" "$work/journal-before"
if install_runtime --recover-managed-state; then fail 'unknown journal entry accepted'; fi
diff -r "$work/journal-before" "$prefix/migration-v3" || fail 'refusal modified journal'
test -f "$prefix/.launch-lock-v3/migration" || fail 'refusal removed lock ownership'
rm "$prefix/migration-v3/addition"
printf 'unknown\n' > "$prefix/.launch-lock-v3/addition"
if install_runtime --recover-managed-state; then fail 'unknown lock entry accepted'; fi
test -f "$prefix/.launch-lock-v3/migration" && test -f "$prefix/.launch-lock-v3/addition" || fail 'refusal modified lock records'
rm "$prefix/.launch-lock-v3/addition"
install_runtime --recover-managed-state
"$HOME/.local/bin/panack" --version > "$work/out"; contains "$work/out" "$version"
pass

case_name=manager-recovery-resumes-after-atomic-lock-retirement
HOME="$work/recovery-interruption-home"; export HOME
mkdir -p "$HOME"
cat > "$work/commit-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */.installer) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
if (PATH="$work/commit-bin:$PATH"; export PATH; install_runtime); then fail 'completion fault accepted'; fi
prefix=$HOME/.local/opt/panackelty-installer
selected=$(cat "$prefix/active")
cat > "$work/commit-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */migration-v3/locks/launch) /bin/mv "$@"; exit 1 ;; esac; done
exec /bin/mv "$@"
SH
if (PATH="$work/commit-bin:$PATH"; export PATH; install_runtime --recover-managed-state); then fail 'recovery interruption accepted'; fi
test -f "$prefix/migration-v3/locks/launch/migration" || fail 'retired lock lost ownership'
install_runtime --recover-managed-state
test "$(cat "$prefix/active")" = "$selected" || fail 'recovery republished selection'
"$HOME/.local/bin/panack" --version > "$work/out"; contains "$work/out" "$version"
pass

case_name=manager-completion-retains-journal-until-unlocked
HOME="$work/final-journal-home"; export HOME
mkdir -p "$HOME"
cat > "$work/commit-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */migration-history/*) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
if (PATH="$work/commit-bin:$PATH"; export PATH; install_runtime); then fail 'final journal fault accepted'; fi
prefix=$HOME/.local/opt/panackelty-installer
test -f "$prefix/migration-v3/new" || fail 'completion lost journal'
test ! -e "$prefix/.launch-lock-v3" && test ! -e "$prefix/.manager-lock-v3" || fail 'fault did not reach final unlock'
install_runtime --recover-managed-state
"$HOME/.local/bin/panack" --version > "$work/out"; contains "$work/out" "$version"
pass

mkdir "$work/mutation-bin" "$work/completion-bin"
cat > "$work/mutation-bin/mkdir" <<'SH'
#!/bin/sh
set -eu
for argument do case "$argument" in */.manager-lock-v3)
    : > "$MUTATION_TEST/before-lock"
    n=0; while [ ! -e "$MUTATION_TEST/acquire" ] && [ "$n" -lt 300 ]; do n=$((n+1)); sleep 0.05; done
    [ -e "$MUTATION_TEST/acquire" ] || exit 1
    /bin/mkdir "$@"
    if [ "$MUTATION_MODE" = after ]; then
        : > "$MUTATION_TEST/locked"
        n=0; while [ ! -e "$MUTATION_TEST/continue" ] && [ "$n" -lt 300 ]; do n=$((n+1)); sleep 0.05; done
        [ -e "$MUTATION_TEST/continue" ] || exit 1
    fi
    exit 0 ;;
esac; done
exec /bin/mkdir "$@"
SH
cat > "$work/completion-bin/mv" <<'SH'
#!/bin/sh
set -eu
for argument do case "$argument" in */migration-history/*)
    if [ "$MUTATION_MODE" = after ]; then /bin/mv "$@"; fi
    : > "$MUTATION_TEST/completion"
    n=0; while [ ! -e "$MUTATION_TEST/finish-installer" ] && [ "$n" -lt 300 ]; do n=$((n+1)); sleep 0.05; done
    [ -e "$MUTATION_TEST/finish-installer" ] || exit 1
    if [ "$MUTATION_MODE" = before ]; then /bin/mv "$@"; fi
    exit 0 ;;
esac; done
exec /bin/mv "$@"
SH
chmod +x "$work/mutation-bin/mkdir" "$work/completion-bin/mv"
wait_marker() {
    attempt=0
    while [ ! -e "$1" ] && [ "$attempt" -lt 300 ]; do attempt=$((attempt+1)); sleep 0.05; done
    test -e "$1" || fail "did not reach $1"
}
for MUTATION_MODE in before after; do
    case_name=manager-already-admitted-mutation-$MUTATION_MODE-completion
    MUTATION_TEST=$work/mutation-$MUTATION_MODE; mkdir "$MUTATION_TEST"
    export MUTATION_TEST MUTATION_MODE
    PATH="$work/mutation-bin:$PATH" "$HOME/.local/bin/panack" toolchain use "$version" > "$work/mutation-out" 2> "$work/mutation-error" &
    mutation_pid=$!
    wait_marker "$MUTATION_TEST/before-lock"
    (PATH="$work/completion-bin:$PATH"; export PATH; install_runtime) &
    installer_pid=$!
    wait_marker "$MUTATION_TEST/completion"
    : > "$MUTATION_TEST/acquire"
    if [ "$MUTATION_MODE" = before ]; then
        if wait "$mutation_pid"; then fail 'mutation bypassed pending journal'; fi
        mutation_pid=
        contains "$work/mutation-error" 'pending migration'
    else wait_marker "$MUTATION_TEST/locked"; fi
    : > "$MUTATION_TEST/finish-installer"
    wait "$installer_pid"; installer_pid=
    if [ "$MUTATION_MODE" = after ]; then
        test -d "$prefix/.manager-lock-v3" || fail 'installer removed replacement mutation lock'
        : > "$MUTATION_TEST/continue"
        wait "$mutation_pid"; mutation_pid=
    fi
    pass
done
