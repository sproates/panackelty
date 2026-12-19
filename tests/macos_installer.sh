#!/bin/sh
# Builds/expands a genuine unsigned pkg; privileged scripts run only in a
# rewritten disposable filesystem with a stubbed root-owner query, never live.
. tests/unit/harness/common.sh
if [ "$(uname -s)-$(uname -m)" != Darwin-arm64 ]; then
    printf '%s\n' 'SKIP macOS package execution: requires macOS arm64'
    exit 0
fi
runtime=$work/runtime
mkdir -p "$runtime/bin" "$runtime/share/panackelty"
printf '0.1.0-alpha.16\n' > "$runtime/share/panackelty/VERSION"
printf '#!/bin/sh\nif [ "${1:-}" = --path ]; then printf "%%s\\n" "$PATH"; else printf "panack 0.1.0-alpha.16 (bytecode 10)\\n"; fi\n' > "$runtime/bin/panack"
printf '#!/bin/sh\nexit 0\n' > "$runtime/bin/panack-http-server"
chmod +x "$runtime/bin/"*
case_name=macos-package-release-requires-signing
if sh scripts/macos/build-package.sh --runtime "$runtime" --output "$work/release.pkg" > "$work/out" 2> "$work/error"; then fail 'unsigned release accepted'; fi
contains "$work/error" 'release packages require'
test ! -e "$work/release.pkg" || fail 'published failed package'
pass
case_name=macos-package-real-productbuild-and-inventory
(umask 077; sh scripts/macos/build-package.sh --runtime "$runtime" --output "$work/test.pkg" --unsigned-test-package) > "$work/out" 2> "$work/error"
contains "$work/error" 'UNSIGNED TEST PACKAGE'
pkgutil --expand-full "$work/test.pkg" "$work/expanded"
contains "$work/expanded/Distribution" 'hostArchitectures="arm64"'
component=$work/expanded/component.pkg
payload=$(find "$component/Payload/Library/Panackelty/payloads" -mindepth 1 -maxdepth 1 -type d)
test -f "$payload/runtime.tar.gz" || fail 'runtime omitted'
test -f "$payload/install.sh" && test -x "$payload/bootstrap" || fail 'bootstrap omitted'
test "$(cat "$payload/protocol")" = 2 || fail 'protocol omitted'
for readable in runtime.tar.gz install.sh version archive.sha256 protocol; do
    test "$(stat -f %Lp "$payload/$readable")" = 644 || fail "package not readable by ordinary users: $readable"
done
tar -tzf "$payload/runtime.tar.gz" > "$work/members"
contains "$work/members" 'panackelty/bin/panack-http-server'
pass
# Render a test-only sandbox of the real scripts. No product script supports
# overriding its privileged system paths through environment variables.
sandbox=$work/system
mkdir -p "$sandbox/Library" "$sandbox/usr/local/bin" "$sandbox/etc/paths.d" "$work/stubs"
cat > "$work/stubs/stat" <<'STUB'
#!/bin/sh
if [ "$1 $2" = '-f %u' ]; then printf '0\n'; else exec /usr/bin/stat "$@"; fi
STUB
chmod +x "$work/stubs/stat"
rewrite() {
    sed -e "s|/Library/Panackelty|$sandbox/Library/Panackelty|g" \
        -e "s|/usr/local|$sandbox/usr/local|g" -e "s|/etc/paths.d|$sandbox/etc/paths.d|g" \
        -e "s|in /Library |in $sandbox/Library |g" \
        -e "s|PATH=/usr/bin:/bin:/usr/sbin:/sbin|PATH=$work/stubs:/usr/bin:/bin:/usr/sbin:/sbin|g" "$1" > "$2"
}
rewrite "$component/Scripts/preinstall" "$work/preinstall"
rewrite "$component/Scripts/postinstall" "$work/postinstall"
case_name=macos-package-preflight-conflict-and-activation
printf 'foreign\n' > "$sandbox/usr/local/bin/panack"
if sh "$work/preinstall" x x / > "$work/out" 2> "$work/error"; then fail 'foreign command replaced'; fi
contains "$work/error" 'unrelated'
contains "$sandbox/usr/local/bin/panack" foreign
rm "$sandbox/usr/local/bin/panack"
sh "$work/preinstall" x x /
cp -R "$component/Payload/Library/Panackelty/payloads/." "$sandbox/Library/Panackelty/payloads/"
sh "$work/postinstall" x x /
test -L "$sandbox/usr/local/bin/panack" || fail 'command not activated'
test "$(cat "$sandbox/etc/paths.d/panackelty")" = "$sandbox/usr/local/bin" || fail 'PATH not registered'
first=$(readlink "$sandbox/Library/Panackelty/current")
sh "$work/preinstall" x x /
sh "$work/postinstall" x x /
test "$(readlink "$sandbox/Library/Panackelty/current")" = "$first" || fail 'repeat changed identity'
printf '3\n' > "$sandbox/Library/Panackelty/current/protocol"
if sh "$work/preinstall" x x / > "$work/out" 2> "$work/error"; then fail 'incompatible downgrade accepted'; fi
contains "$work/error" 'bootstrap compatibility'
printf '2\n' > "$sandbox/Library/Panackelty/current/protocol"
pass
case_name=macos-package-first-user-and-existing-user
system_payload=$sandbox/Library/Panackelty/$first
rewrite "$payload/bootstrap" "$system_payload/bootstrap"
rewrite "$payload/install.sh" "$system_payload/install.sh"
for user in one two; do
    HOME="$work/user-$user" sh "$system_payload/bootstrap" --version > "$work/$user.out" 2> "$work/$user.err"
    contains "$work/$user.out" 'panack 0.1.0-alpha.16'
    test ! -L "$work/user-$user/.local/bin/panack" || fail 'extra user command link'
done
HOME="$work/user-one" PATH=/caller/path /bin/sh "$system_payload/bootstrap" --path > "$work/caller-path"
contains "$work/caller-path" '/caller/path'
legacy_home=$work/user-legacy
HOME="$legacy_home" sh "$system_payload/bootstrap" --version > "$work/legacy.out" 2> "$work/legacy.err"
legacy_prefix=$legacy_home/.local/opt/panackelty-installer
rm "$legacy_prefix/command-directory"
mkdir -p "$legacy_home/.local/bin"
ln -s "$legacy_prefix/current/bin/panack" "$legacy_home/.local/bin/panack"
HOME="$legacy_home" sh "$system_payload/install.sh" --no-configure-path --version 0.1.0-alpha.16 --archive "$system_payload/runtime.tar.gz" --sha256 "$(cat "$system_payload/archive.sha256")" > "$work/legacy-upgrade"
test "$(cat "$legacy_prefix/command-directory")" = "$legacy_home/.local/bin" || fail 'legacy terminal ownership lost'
HOME="$legacy_home" sh "$system_payload/install.sh" --uninstall > "$work/legacy-uninstall"
test ! -L "$legacy_home/.local/bin/panack" || fail 'legacy owned command left dangling'
test -L "$sandbox/usr/local/bin/panack" || fail 'legacy removal touched system command'
# Once prepared, invocation must not read the system archive or installer.
mv "$system_payload/runtime.tar.gz" "$work/retained-runtime.tar.gz"
HOME="$work/user-one" sh "$system_payload/bootstrap" --version > "$work/out"
contains "$work/out" 'panack 0.1.0-alpha.16'
if HOME="$work/user-three" sh "$system_payload/bootstrap" --version > "$work/out" 2> "$work/error"; then fail 'missing copy input accepted'; fi
test ! -L "$work/user-three/.local/opt/panackelty-installer/current" || fail 'partial first-use activation'
contains "$work/error" 'user preparation failed'
pass

case_name=macos-package-system-removal-preserves-user-data
rewrite "$payload/uninstall" "$work/system-uninstall"
cat > "$work/stubs/id" <<'STUB'
#!/bin/sh
if [ "${1:-}" = -u ]; then printf '0\n'; else exec /usr/bin/id "$@"; fi
STUB
chmod +x "$work/stubs/id"
printf '# administrator change\n' >> "$sandbox/etc/paths.d/panackelty"
sh "$work/system-uninstall" --system-only > "$work/system-removal"
test ! -L "$sandbox/usr/local/bin/panack" || fail 'system command left active'
test ! -L "$sandbox/Library/Panackelty/current" || fail 'system selection left active'
contains "$sandbox/etc/paths.d/panackelty" '# administrator change'
test -x "$work/user-one/.local/opt/panackelty-installer/current/bin/panack" || fail 'system removal deleted user runtime'
test -d "$system_payload" || fail 'system removal reclaimed retained payload'
rm "$work/stubs/id"
pass

if [ -n "${PANACK_PACKAGE_TEST_RUNTIME:-}" ]; then
    case_name=macos-package-real-runtime-smoke
    sh scripts/macos/build-package.sh --runtime "$PANACK_PACKAGE_TEST_RUNTIME" --output "$work/native.pkg" --unsigned-test-package > "$work/native-build.log" 2>&1
    pkgutil --expand-full "$work/native.pkg" "$work/native-expanded"
    native_payload=$(find "$work/native-expanded/component.pkg/Payload/Library/Panackelty/payloads" -mindepth 1 -maxdepth 1 -type d)
    HOME="$work/native-user" sh "$native_payload/install.sh" --version "$(cat "$native_payload/version")" --archive "$native_payload/runtime.tar.gz" --sha256 "$(cat "$native_payload/archive.sha256")" --no-configure-path > "$work/native-install.log"
    native_command=$work/native-user/.local/bin/panack
    printf 'main(): Void { print("installer smoke") }\n' > "$work/hello.panack"
    HOME="$work/native-user" "$native_command" run "$work/hello.panack" > "$work/native-result"
    contains "$work/native-result" 'installer smoke'
    "$work/native-user/.local/opt/panackelty-installer/current/bin/panack-http-server" --help > "$work/http-help"
    contains "$work/http-help" '--root'
    pass
fi
