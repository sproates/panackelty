#!/bin/sh
. tests/unit/harness/common.sh
script=$root/scripts/install.sh
default_version=$(sed -n 's/^version=//p' "$script")
test -n "$default_version" || fail 'installer default version is missing'
mkdir -p "$work/bin" "$work/assets" "$work/package/panackelty/bin"
cat > "$work/bin/curl" <<'STUB'
#!/bin/sh
set -eu
output=
retry= delay= budget= status_format=
while [ "$#" -gt 0 ]; do
    case "$1" in
        --retry) retry=$2; shift ;;
        --retry-delay) delay=$2; shift ;;
        --retry-max-time) budget=$2; shift ;;
        --write-out) status_format=$2; shift ;;
        --retry-all-errors|--insecure|--fail|--fail-with-body) exit 98 ;;
    esac
    if [ "$1" = --output ]; then output=$2; shift; fi
    url=$1
    shift
done
[ "$retry:$delay:$budget:$status_format" = '3:1:60:%{http_code}' ] || exit 99
case "${INSTALL_FAILURE:-}" in
    network) exit 22 ;;
    interrupt) kill -TERM "$PPID"; exit 1 ;;
esac
cp "$INSTALL_ASSETS/${url##*/}" "$output"
printf '%s' "${INSTALL_HTTP_STATUS:-200}"
STUB
chmod +x "$work/bin/curl"
INSTALL_ASSETS=$work/assets
export INSTALL_ASSETS
PATH=$work/bin:$PATH
export PATH
# Exercise release targets on either source-build host family without requiring
# the host itself to satisfy release architecture or OS-version constraints.
case "$(uname -s)" in
    Linux) platform=linux-x86_64; fixture_system=Linux; fixture_machine=x86_64 ;;
    Darwin) platform=macos-arm64; fixture_system=Darwin; fixture_machine=arm64 ;;
    *) fail 'installer tests require Linux or macOS tools' ;;
esac
export fixture_system fixture_machine
cat > "$work/bin/uname" <<'STUB'
#!/bin/sh
case "$1" in -s) printf '%s\n' "$fixture_system" ;; -m) printf '%s\n' "$fixture_machine" ;; *) exit 1 ;; esac
STUB
real_sed=$(command -v sed)
export real_sed
cat > "$work/bin/sed" <<'STUB'
#!/bin/sh
if [ "${3:-}" = /etc/os-release ]; then
    case "$2" in 's/^ID=//p') printf 'ubuntu\n' ;; 's/^VERSION_ID=//p') printf '22.04\n' ;; *) exit 1 ;; esac
else
    exec "$real_sed" "$@"
fi
STUB
cat > "$work/bin/sw_vers" <<'STUB'
#!/bin/sh
printf '%s\n' "${fixture_macos:-15.0}"
STUB
chmod +x "$work/bin/uname" "$work/bin/sed" "$work/bin/sw_vers"
fixture() {
    fixture_version=$1
    printf '#!/bin/sh\nprintf "panack %s (bytecode 9)\\n"\n' "$fixture_version" > "$work/package/panackelty/bin/panack"
    # Model the real launcher's shell-only version path and native help path.
    printf '\n[ "${1:-}" != --help ] || exec "$(dirname "$0")/panack-native"\n' >> "$work/package/panackelty/bin/panack"
    printf '#!/bin/sh\nexit 0\n' > "$work/package/panackelty/bin/panack-native"
    chmod +x "$work/package/panackelty/bin/panack" "$work/package/panackelty/bin/panack-native"
    asset=panackelty-$fixture_version-$platform.tar.gz
    tar -czf "$work/assets/$asset" -C "$work/package" panackelty
    checksum
}
checksum() {
    (cd "$work/assets"; if command -v sha256sum >/dev/null; then sha256sum "$asset"; else shasum -a 256 "$asset"; fi) > "$work/assets/$asset.sha256"
}
run_install() { env -u SUDO_USER HOME="$work/home ' dollar\$ back\\slash space" sh "$script" --no-configure-path "$@" > "$work/out" 2> "$work/error"; }
install_ok() {
    if ! run_install "$@"; then
        cat "$work/error" >&2
        fail "installer failed: $*"
    fi
}
reject() {
    message=$1; shift
    if run_install "$@"; then fail "accepted: $message"; fi
    contains "$work/error" "$message"
}
home="$work/home ' dollar\$ back\\slash space"
prefix=$home/.local/opt/panackelty-installer
link=$home/.local/bin/panack
case_name=installer-argument-and-foreign-file-protection
reject 'invalid version' --version '../escape'
reject 'unknown argument' --wat
mkdir -p "${link%/*}"
printf 'my command\n' > "$link"
reject 'refusing unrelated command'
contains "$link" 'my command'
rm "$link"
mkdir -p "$prefix"
reject 'refusing unmarked location'
rmdir "$prefix"
pass
case_name=installer-clean-repeat-upgrade-and-rollback
fixture 0.1.0-alpha.14
cp "$work/assets/$asset" "$work/pristine.tar.gz"
cp "$work/assets/$asset.sha256" "$work/pristine.sha256"
install_ok --version 0.1.0-alpha.14
contains "$work/out" 'Shell configuration unchanged.'
first=$(readlink "$prefix/current")
test "$("$link" --version)" = 'panack 0.1.0-alpha.14 (bytecode 9)' || fail 'installed command'
install_ok --version 0.1.0-alpha.14
test "$(readlink "$prefix/current")" = "$first" || fail repeat-link
fixture 0.1.0-alpha.16
if [ "$fixture_system" = Darwin ]; then
    fixture_macos=14.0; export fixture_macos
    install_ok --version 0.1.0-alpha.14
    reject 'requires macOS 15 or newer' --version 0.1.0-alpha.16
    test "$(readlink "$prefix/current")" = "$first" || fail 'changed installed release on unsupported macOS'
    unset fixture_macos
fi
fixture "$default_version"
install_ok
test "$("$link" --version)" = "panack $default_version (bytecode 9)" || fail upgraded-command
test -d "$prefix/$first" || fail 'old release not retained'
install_ok --version 0.1.0-alpha.14
test "$(readlink "$prefix/current")" = "$first" || fail rollback-link
pass
case_name=installer-failures-preserve-existing-command
fixture 0.1.0-alpha.16
INSTALL_FAILURE=network; export INSTALL_FAILURE
# Check transport failure status without depending on curl's platform-specific wording.
if run_install --version 0.1.0-alpha.16; then fail network; fi
unset INSTALL_FAILURE
INSTALL_HTTP_STATUS=500; export INSTALL_HTTP_STATUS
reject 'Download failed: HTTP 500' --version 0.1.0-alpha.16
test "$(readlink "$prefix/current")" = "$first" || fail 'activated failed HTTP response'
unset INSTALL_HTTP_STATUS
printf 'corrupt' >> "$work/assets/$asset"
reject 'checksum mismatch' --version 0.1.0-alpha.16
test "$(readlink "$prefix/current")" = "$first" || fail 'activated failed download'
printf '%s\n' 'malformed checksum' > "$work/assets/$asset.sha256"
reject 'invalid checksum file' --version 0.1.0-alpha.16
fixture 0.1.0-alpha.16
ln -s /tmp "$work/package/panackelty/escape"
fixture 0.1.0-alpha.16
reject 'unsafe archive member types' --version 0.1.0-alpha.16
rm "$work/package/panackelty/escape"
# An archive with another root must fail even with a correct checksum.
tar -czf "$work/assets/$asset" -C "$work/package/panackelty" bin
checksum
reject 'unsafe archive paths' --version 0.1.0-alpha.16
fixture 0.1.0-alpha.16
printf '#!/bin/sh\nprintf "wrong version\\n"\n' > "$work/package/panackelty/bin/panack"
tar -czf "$work/assets/$asset" -C "$work/package" panackelty
checksum
reject 'version mismatch' --version 0.1.0-alpha.16
fixture 0.1.0-alpha.16
printf '#!/bin/sh\nexit 1\n' > "$work/package/panackelty/bin/panack-native"
tar -czf "$work/assets/$asset" -C "$work/package" panackelty
checksum
reject 'downloaded toolchain cannot run native compiler' --version 0.1.0-alpha.16
test "$(readlink "$prefix/current")" = "$first" || fail 'activated unusable native toolchain'
asset=panackelty-0.1.0-alpha.14-$platform.tar.gz
cp "$work/pristine.tar.gz" "$work/assets/$asset"
cp "$work/pristine.sha256" "$work/assets/$asset.sha256"
chmod -x "$prefix/$first/bin/panack-native"
reject 'installed release cannot run native compiler' --version 0.1.0-alpha.14
chmod +x "$prefix/$first/bin/panack-native"
chmod -x "$prefix/$first/bin/panack"
reject 'installed release cannot run' --version 0.1.0-alpha.14
chmod +x "$prefix/$first/bin/panack"
printf 'user change\n' >> "$prefix/$first/bin/panack"
reject 'installed release differs' --version 0.1.0-alpha.14
contains "$prefix/$first/bin/panack" 'user change'
pass
case_name=installer-lock-interruption-and-removal
mkdir "$prefix/.lock"
reject 'installation locked'
rmdir "$prefix/.lock"
INSTALL_FAILURE=interrupt; export INSTALL_FAILURE
if run_install; then fail interrupt; fi
unset INSTALL_FAILURE
test ! -d "$prefix/.lock" || fail 'signal left lock'
for candidate in "$prefix"/.stage.*; do test ! -e "$candidate" || fail 'stage leaked'; done
# Refuse a foreign command even during removal, preserving both trees.
rm "$link"
printf 'foreign\n' > "$link"
reject 'refusing unrelated command' --uninstall
test -d "$prefix/$first" || fail 'removed toolchain after conflict'
rm "$link"
ln -s "$prefix/current/bin/panack" "$link"
install_ok --uninstall
test ! -e "$prefix" && test ! -L "$link" || fail 'removal incomplete'
install_ok --uninstall
ln -s "$prefix/current/bin/panack" "$link"
install_ok --uninstall
test ! -L "$link" || fail 'dangling owned link remains'
pass
case_name=installer-managed-path-and-local-archive
fixture "$default_version"
SHELL=/bin/bash; export SHELL
printf '# user configuration\n' > "$home/.bashrc"
chmod 640 "$home/.bashrc"
cp -p "$home/.bashrc" "$work/original-bashrc"
install_ok --configure-path
contains "$work/out" 'PATH configuration is installed'
contains "$home/.bashrc" '# user configuration'
contains "$home/.bash_profile" '# >>> panackelty PATH >>>'
cp "$home/.bashrc" "$work/first-bashrc"
install_ok --configure-path
cmp "$home/.bashrc" "$work/first-bashrc" || fail 'repeat duplicated configuration'
# The generated block must treat quotes, dollars and backslashes as path data.
test "$(HOME="$home" PATH=/usr/bin:/bin /bin/bash -ic 'command -v panack' 2>/dev/null)" = "$link" || fail 'quoted interactive lookup'
test "$(HOME="$home" PATH=/usr/bin:/bin /bin/bash -lc 'command -v panack' 2>/dev/null)" = "$link" || fail 'quoted login lookup'
if [ -x /bin/zsh ]; then
    SHELL=/bin/zsh; ZDOTDIR="$home/first zsh config"; export SHELL ZDOTDIR
    install_ok --configure-path
    first_zdot=$ZDOTDIR
    ZDOTDIR="$home/second zsh config"; export ZDOTDIR
    install_ok --configure-path
    rm "$ZDOTDIR/.zshrc"
    install_ok --configure-path
    contains "$ZDOTDIR/.zshrc" '# >>> panackelty PATH >>>'
fi
install_ok --uninstall
if [ -x /bin/zsh ]; then
    test ! -e "$first_zdot/.zshrc" && test ! -e "$ZDOTDIR/.zshrc" || fail 'shell migration records lost'
    unset ZDOTDIR
fi
SHELL=/bin/bash; export SHELL
cmp "$home/.bashrc" "$work/original-bashrc" || fail 'uninstall changed original profile'
test ! -e "$home/.bash_profile" || fail 'new profile not removed'
# No implicit consent in a piped/noninteractive installation.
if env -u SUDO_USER HOME="$home" SHELL=/bin/bash sh "$script" --version 0.1.0-alpha.16 > "$work/out" 2> "$work/error"; then fail 'implicit PATH consent'; fi
contains "$work/error" 'choose --configure-path or --no-configure-path'
test ! -L "$prefix/current" || fail 'activated without consent'
ln -s "$work/original-bashrc" "$home/.bash_profile"
reject 'refusing unsafe shell configuration' --configure-path
cmp "$home/.bashrc" "$work/original-bashrc" || fail 'failed configuration not rolled back'
rm "$home/.bash_profile"
INSTALL_FAILURE=network; export INSTALL_FAILURE
digest=$(awk '{print $1}' "$work/assets/$asset.sha256")
install_ok --archive "$work/assets/$asset" --sha256 "$digest" --configure-path
unset INSTALL_FAILURE
printf '# later user edit\n' >> "$home/.bashrc"
install_ok --uninstall
contains "$home/.bashrc" '# later user edit'
contains "$work/error" 'Preserved changed shell configuration'
rm "$home/.bashrc"
pass
case_name=installer-profile-interruption-and-lookup-rollback
printf '# original\n' > "$home/.bashrc"
cp "$home/.bashrc" "$work/original-bashrc"
cat > "$work/bin/cp" <<'STUB'
#!/bin/sh
/bin/cp "$@" || exit $?
if [ "${INSTALL_PROFILE_KILL:-}" = yes ]; then
    for argument do
        case "$argument" in */.bashrc) kill -KILL "$PPID"; break ;; esac
    done
fi
STUB
chmod +x "$work/bin/cp"
INSTALL_PROFILE_KILL=yes; export INSTALL_PROFILE_KILL
if run_install --configure-path; then fail 'interruption accepted'; fi
unset INSTALL_PROFILE_KILL
test ! -L "$prefix/current" || fail 'profile interruption activated runtime'
test -d "$prefix/profiles" || fail 'profile recovery records lost'
# Simulate the documented recovery after confirming the dead installer.
rmdir "$prefix/.lock"
for candidate in "$prefix"/.stage.*; do [ ! -d "$candidate" ] || rm -rf "$candidate"; done
install_ok --configure-path
install_ok --uninstall
cmp "$home/.bashrc" "$work/original-bashrc" || fail 'interruption lost original profile'
printf 'return 0\n' > "$home/.bashrc"
reject 'fresh-shell command lookup failed' --configure-path
test ! -L "$prefix/current" && test ! -L "$link" || fail 'failed lookup activated command'
test "$(cat "$home/.bashrc")" = 'return 0' || fail 'failed lookup changed profile'
install_ok --uninstall
rm "$home/.bashrc" "$work/bin/cp"
pass
if [ -x /bin/zsh ]; then
    case_name=installer-zsh-custom-startup-directory
    SHELL=/bin/zsh; ZDOTDIR="$home/custom config"; export SHELL ZDOTDIR
    install_ok --configure-path
    contains "$ZDOTDIR/.zshrc" '# >>> panackelty PATH >>>'
    contains "$ZDOTDIR/.zprofile" '# >>> panackelty PATH >>>'
    test ! -e "$home/.zshrc" || fail 'ignored ZDOTDIR'
    install_ok --uninstall
    test ! -e "$ZDOTDIR/.zshrc" || fail 'custom config left behind'
    unset ZDOTDIR
    pass
fi
case_name=installer-unsupported-target
cat > "$work/bin/uname" <<'STUB'
#!/bin/sh
printf 'unsupported\n'
STUB
chmod +x "$work/bin/uname"
reject 'supported targets:'
pass
