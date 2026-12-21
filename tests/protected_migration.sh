#!/bin/sh
# Complete runtime fixtures with an explicitly unprotected protocol-2 launcher.
# These test migration mechanics, not published-release interoperability.
. tests/unit/harness/common.sh
trap 'status=$?; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
make -o panack-vm -o explain-tool -o build/tools/http-server.bc install DESTDIR="$work/stage" PREFIX=/panackelty > "$work/install.log"
HOME=$work/home; export HOME
mkdir "$HOME" "$work/fault-bin"
prefix=$HOME/.local/opt/panackelty-installer
cp "$work/stage/panackelty/bin/panack" "$work/new-launcher"
archive() {
    COPYFILE_DISABLE=1 tar --format ustar -czf "$work/$1.tar.gz" -C "$work/stage" panackelty
    if command -v sha256sum >/dev/null; then digest=$(sha256sum < "$work/$1.tar.gz"); else digest=$(shasum -a 256 < "$work/$1.tar.gz"); fi
    printf '%s\n' "${digest%% *}" > "$work/$1.digest"
}
install_version() {
    version=$1; shift
    env -u SUDO_USER sh scripts/install.sh --version "$version" --archive "$work/$version.tar.gz" --sha256 "$(cat "$work/$version.digest")" --no-configure-path "$@" > "$work/out" 2> "$work/error"
}
printf '7.0.0\n' > "$work/stage/panackelty/share/panackelty/VERSION"
printf '2\n' > "$work/stage/panackelty/share/panackelty/management-protocol"
rm "$work/stage/panackelty/share/panackelty/runtime-entry"
cat > "$work/stage/panackelty/bin/panack" <<'SH'
#!/bin/sh
set -eu
runtime=$(CDPATH= cd "$(dirname "$0")/.." && pwd -P)
driver_context=legacy; driver_generation=; driver_library=$runtime/libexec/panackelty
. "$driver_library/application-driver.sh"
. "$driver_library/command-driver.sh"
command_driver "$runtime/bin/panack" "$@"
SH
archive 7.0.0
install_version 7.0.0
old_generation=$(cat "$prefix/active")
old_runtime=$(cat "$prefix/generations/$old_generation/runtime")
cp "$work/new-launcher" "$work/stage/panackelty/bin/panack"
printf '7.1.0\n' > "$work/stage/panackelty/share/panackelty/VERSION"
printf '3\n' > "$work/stage/panackelty/share/panackelty/management-protocol"
printf '1\n' > "$work/stage/panackelty/share/panackelty/runtime-entry"
archive 7.1.0
case_name=protected-v2-migration-requires-explicit-quiescence
if install_version 7.1.0; then fail 'protocol-2 migration lacked acknowledgement'; fi
test "$(cat "$prefix/active")" = "$old_generation" || fail 'refusal changed active'
pass
case_name=protected-precommit-bundle-keeps-legacy-dispatch
cat > "$work/fault-bin/mkdir" <<'SH'
#!/bin/sh
for argument do case "$argument" in */.stage.*/migration-v3) exit 73 ;; esac; done
exec /bin/mkdir "$@"
SH
chmod +x "$work/fault-bin/mkdir"
if (PATH="$work/fault-bin:$PATH"; export PATH; install_version 7.1.0 --migrate-managed-state); then fail 'precommit failure accepted'; fi
test -f "$prefix/bootstrap-v3/dispatcher" && test "$(cat "$prefix/active")" = "$old_generation" || fail 'fault did not preserve legacy commit'
"$prefix/bootstrap-v3/dispatcher" --version > "$work/out"; contains "$work/out" 7.0.0
if [ "$(uname -s)" = Darwin ]; then sh scripts/macos/bootstrap.sh --version > "$work/out"; contains "$work/out" 7.0.0; fi
pass
case_name=protected-migrated-legacy-runtime-remains-listed-and-retained
install_version 7.1.0 --migrate-managed-state
"$HOME/.local/bin/panack" --version > "$work/out"; contains "$work/out" 7.1.0
"$HOME/.local/bin/panack" toolchain list > "$work/out"; contains "$work/out" 'legacy (unprotected, not reclaimable)'
if "$HOME/.local/bin/panack" toolchain uninstall 7.0.0 > "$work/out" 2> "$work/error"; then fail 'legacy runtime removed'; fi
contains "$work/error" 'legacy'
test -d "$prefix/$old_runtime" || fail 'legacy bytes removed'
"$prefix/$old_runtime/bin/panack" --version > "$work/out"; contains "$work/out" 7.0.0
pass
