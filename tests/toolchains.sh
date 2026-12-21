#!/bin/sh
. tests/unit/harness/common.sh
update_pid=
trap 'status=$?; if [ -n "$update_pid" ]; then kill "$update_pid" 2>/dev/null || :; wait "$update_pid" 2>/dev/null || :; fi; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
case $(uname -s)-$(uname -m) in Darwin-arm64) platform=macos-arm64 ;; Linux-x86_64) platform=linux-x86_64 ;; *) fail 'unsupported test platform' ;; esac
make -o panack-vm -o explain-tool -o build/tools/http-server.bc install DESTDIR="$work/stage" PREFIX=/panackelty > "$work/install.log"
mkdir "$work/assets" "$work/bin" "$work/home"
HOME=$work/home; export HOME
prefix=$HOME/.local/opt/panackelty-installer
version=$(cat VERSION)
PANACKELTY_BOOTSTRAP_ROOT="$root" "$root/bin/panack" tests/runner/toolchain_versions_unit.panack > "$work/policy-out" 2> "$work/error" || { cat "$work/policy-out" >&2; fail 'toolchain policy assertions failed'; }
second=0.1.0-alpha.17
case "$version" in "$second") second=0.1.0-alpha.18 ;; esac
archive() {
    printf '%s\n' "$1" > "$work/stage/panackelty/share/panackelty/VERSION"
    name=panackelty-$1-$platform.tar.gz
    COPYFILE_DISABLE=1 tar --format ustar -czf "$work/assets/$name" -C "$work/stage" panackelty
    if command -v sha256sum >/dev/null; then digest=$(sha256sum < "$work/assets/$name"); else digest=$(shasum -a 256 < "$work/assets/$name"); fi
    digest=${digest%% *}
    printf '%s  %s\n' "$digest" "$name" > "$work/assets/$name.sha256"
}
archive "$version"
env -u SUDO_USER sh scripts/install.sh --version "$version" --archive "$work/assets/$name" --sha256 "$digest" --no-configure-path > "$work/out" 2> "$work/error"
panack=$HOME/.local/bin/panack
first=$(cat "$prefix/active")
# Relabelled complete build fixtures exercise dispatch, not release interoperability.
archive "$second"
cat > "$work/bin/curl" <<'SH'
#!/bin/sh
set -eu
output=; proto=; redirect=; tls=
while [ "$#" -gt 0 ]; do
    case "$1" in
        --output) output=$2; shift ;;
        --proto) proto=$2; shift ;;
        --proto-redir) redirect=$2; shift ;;
        --tlsv1.2) tls=yes ;;
    esac
    url=$1; shift
done
[ "$proto:$redirect:$tls" = '=https:=https:yes' ] || exit 98
case "$url" in https://github.com/sproates/panackelty/releases/download/v*/panackelty-*) ;; *) exit 99 ;; esac
printf '%s\n' "$url" >> "$TOOLCHAIN_REQUESTS"
[ "${TOOLCHAIN_NETWORK:-yes}" = yes ] || exit 97
cp "$TOOLCHAIN_ASSETS/${url##*/}" "$output"
printf 200
SH
chmod +x "$work/bin/curl"
TOOLCHAIN_ASSETS=$work/assets; TOOLCHAIN_REQUESTS=$work/requests
export TOOLCHAIN_ASSETS TOOLCHAIN_REQUESTS
PATH=$work/bin:$PATH; export PATH
case_name=toolchain-help-and-exact-input
"$panack" toolchain --help > "$work/out"; contains "$work/out" 'without changing the default'
for invalid in latest v1.2.3 01.2.3 1.2.3-beta.1 '1.2.3
4.5.6'; do
    if "$panack" toolchain install "$invalid" > "$work/out" 2> "$work/error"; then fail 'invalid version accepted'; fi
done
test ! -e "$work/requests" || fail 'invalid syntax reached network'
if "$panack" toolchain rollback > "$work/out" 2> "$work/error"; then fail 'rollback without history accepted'; fi
contains "$work/error" 'no previous'
pass
case_name=toolchain-install-retains-without-selecting
"$panack" toolchain install "$second" > "$work/out" 2> "$work/error"
contains "$work/out" 'default unchanged'
test "$(cat "$prefix/active")" = "$first" || fail 'install selected runtime'
"$panack" --version > "$work/out"; contains "$work/out" "$version"
"$panack" toolchain list > "$work/out"; contains "$work/out" "$second"
contains "$work/out" 'official'
pass
case_name=toolchain-offline-hit-miss-and-local-provenance
cp "$work/requests" "$work/requests-before"
TOOLCHAIN_NETWORK=no; export TOOLCHAIN_NETWORK
"$panack" toolchain install "$second" --offline > "$work/out" 2> "$work/error"
if "$panack" toolchain install 9.8.7 --offline > "$work/out" 2> "$work/error"; then fail 'offline miss accepted'; fi
if "$panack" toolchain install "$version" --offline > "$work/out" 2> "$work/error"; then fail 'local archive treated as official'; fi
cmp "$work/requests" "$work/requests-before" || fail 'offline attempted network'
pass
case_name=toolchain-use-preserves-applications-and-history
mkdir -p "$work/app/src"
cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"example.toolchain","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"commands":{"kept-tool":"main.panack"}}
JSON
printf 'main(): Void { print("kept application") }\n' > "$work/app/src/main.panack"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/app.tar.gz" -C "$work/app" .
"$panack" install "$work/app.tar.gz" --offline > "$work/out" 2> "$work/error"
before=$(cat "$prefix/active")
cp "$prefix/generations/$before/registry" "$work/registry"
"$panack" toolchain use "$second" > "$work/out" 2> "$work/error"
selected=$(cat "$prefix/active")
cmp "$work/registry" "$prefix/generations/$selected/registry" || fail 'use changed applications'
cmp "$prefix/generations/$before/runtime" "$prefix/generations/$selected/previous" || fail 'use lost previous'
"$panack" --version > "$work/out"; contains "$work/out" "$second"
"$panack" kept-tool > "$work/out"; contains "$work/out" 'kept application'
"$panack" toolchain use "$second" > "$work/out" 2> "$work/error"
test "$(cat "$prefix/active")" = "$selected" || fail 'no-op lost history'
"$panack" toolchain use "$version" > "$work/out" 2> "$work/error"
"$panack" --version > "$work/out"; contains "$work/out" "$version"
cmp "$work/requests" "$work/requests-before" || fail 'use attempted network'
pass
case_name=toolchain-integrity-and-shared-lock-refusal
slot=$(cat "$prefix/generations/$selected/runtime")
cp "$prefix/$slot/bin/panack" "$work/launcher"
printf '\n# changed\n' >> "$prefix/$slot/bin/panack"
before=$(cat "$prefix/active")
if "$panack" toolchain use "$second" > "$work/out" 2> "$work/error"; then fail 'changed runtime selected'; fi
test "$(cat "$prefix/active")" = "$before" || fail 'failed verification changed default'
cp "$work/launcher" "$prefix/$slot/bin/panack"
for executable in dispatch.sh panack-terminal; do
    chmod -x "$prefix/$slot/libexec/panackelty/$executable"
    if "$panack" toolchain use "$second" > "$work/out" 2> "$work/error"; then fail "non-executable $executable selected"; fi
    test "$(cat "$prefix/active")" = "$before" || fail 'permission failure changed default'
    chmod +x "$prefix/$slot/libexec/panackelty/$executable"
done
mkdir "$prefix/.manager-lock-v3"
if "$panack" toolchain use "$second" > "$work/out" 2> "$work/error"; then fail 'lock bypassed'; fi
rmdir "$prefix/.manager-lock-v3"
pass
case_name=toolchain-official-promotion-and-conflict
projection=$(readlink "$prefix/current")
rm "$prefix/current"; printf 'unrelated file\n' > "$prefix/current"
if "$panack" toolchain use "$second" > "$work/out" 2> "$work/error"; then fail 'unrelated projection overwritten'; fi
contains "$prefix/current" 'unrelated file'
test "$(cat "$prefix/active")" = "$before" || fail 'projection refusal changed default'
rm "$prefix/current"; ln -s "$projection" "$prefix/current"
legacy=$prefix/releases/0.0.0-$platform-0000000000000000000000000000000000000000000000000000000000000000
mkdir "$legacy"
"$panack" toolchain list > "$work/out" 2> "$work/error"
contains "$work/out" 'unrecorded (not selectable)'
rmdir "$legacy"
TOOLCHAIN_NETWORK=yes; export TOOLCHAIN_NETWORK
"$panack" toolchain install "$version" > "$work/out" 2> "$work/error"
"$panack" toolchain install "$version" --offline > "$work/out" 2> "$work/error"
printf '\n# conflicting release bytes\n' >> "$work/stage/panackelty/bin/panack"
archive "$second"
if "$panack" toolchain install "$second" > "$work/out" 2> "$work/error"; then fail 'conflicting upstream bytes accepted'; fi
contains "$work/error" 'conflicting archive bytes'
"$panack" toolchain use "$second" > "$work/out" 2> "$work/error"
pass
case_name=toolchain-unsupported-protocol-never-selects
before=$(cat "$prefix/active")
printf '99\n' > "$work/stage/panackelty/share/panackelty/toolchain-protocol"
archive 9.8.7
if "$panack" toolchain install 9.8.7 > "$work/out" 2> "$work/error"; then fail 'unsupported protocol installed'; fi
contains "$work/error" 'does not support'
test "$(cat "$prefix/active")" = "$before" || fail 'unsupported release changed default'
pass
case_name=toolchain-exact-update-and-retention
printf '1\n' > "$work/stage/panackelty/share/panackelty/toolchain-protocol"
third=9.0.0
archive "$third"
"$panack" toolchain update "$third" > "$work/out" 2> "$work/error"
updated=$(cat "$prefix/active")
runtime=$(cat "$prefix/generations/$updated/runtime")
test ! -e "$prefix/runtime-records/${runtime#releases/}/explicit" || fail 'update added explicit retention'
"$panack" --version > "$work/out"; contains "$work/out" "$third"
TOOLCHAIN_NETWORK=no; export TOOLCHAIN_NETWORK
cp "$work/requests" "$work/no-network"
"$panack" toolchain update "$third" --offline > "$work/out" 2> "$work/error"
test "$(cat "$prefix/active")" = "$updated" || fail 'equal update replaced history'
if "$panack" toolchain update "$version" > "$work/out" 2> "$work/error"; then fail 'update downgraded'; fi
contains "$work/error" 'cannot downgrade'
cmp "$work/requests" "$work/no-network" || fail 'downgrade attempted network'
pass
case_name=toolchain-rollback-preserves-new-applications-and-toggles
cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"example.after_update","version":"1.0.0","language":"modules-v1","toolchain":"$third","source":"src","exports":{},"dependencies":{},"commands":{"new-tool":"main.panack"}}
JSON
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/new-app.tar.gz" -C "$work/app" .
"$panack" install "$work/new-app.tar.gz" --offline > "$work/out" 2> "$work/error"
updated=$(cat "$prefix/active")
cp "$prefix/generations/$updated/registry" "$work/after-update-registry"
"$panack" toolchain rollback > "$work/out" 2> "$work/error"
rolled=$(cat "$prefix/active")
cmp "$work/after-update-registry" "$prefix/generations/$rolled/registry" || fail 'rollback restored stale registry'
"$panack" --version > "$work/out"; contains "$work/out" "$second"
"$panack" new-tool > "$work/out"; contains "$work/out" 'kept application'
"$panack" toolchain rollback > "$work/out" 2> "$work/error"
"$panack" --version > "$work/out"; contains "$work/out" "$third"
cmp "$work/requests" "$work/no-network" || fail 'rollback attempted network'
pass
case_name=toolchain-selection-failure-and-projection-recovery
mkdir "$work/fault-bin"
cat > "$work/fault-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */active) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
chmod +x "$work/fault-bin/mv"
before=$(cat "$prefix/active")
if (PATH="$work/fault-bin:$PATH"; export PATH; "$panack" toolchain rollback > "$work/out" 2> "$work/error"); then fail 'selector fault accepted'; fi
test "$(cat "$prefix/active")" = "$before" || fail 'failed selector changed default'
cat > "$work/fault-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */current) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
if (PATH="$work/fault-bin:$PATH"; export PATH; "$panack" toolchain rollback > "$work/out" 2> "$work/error"); then fail 'projection fault accepted'; fi
contains "$work/error" "selection committed to $second"
contains "$work/error" "panack toolchain use $second"
contains "$work/error" 'Do not repeat rollback'
committed=$(cat "$prefix/active")
test "$committed" != "$before" || fail 'projection fault did not reach commit'
"$panack" --version > "$work/out"; contains "$work/out" "$second"
"$panack" toolchain use "$second" > "$work/out" 2> "$work/error"
test "$(cat "$prefix/active")" = "$committed" || fail 'projection repair lost history'
test "$(readlink "$prefix/current")" = "$(cat "$prefix/generations/$committed/runtime")" || fail 'projection not repaired'
pass
case_name=toolchain-update-rechecks-order-after-concurrent-selection
fourth=9.1.0
archive "$fourth"
TOOLCHAIN_NETWORK=yes; export TOOLCHAIN_NETWORK
"$panack" toolchain install "$fourth" > "$work/out" 2> "$work/error"
mkdir "$work/pause-bin"
cat > "$work/pause-bin/mkdir" <<'SH'
#!/bin/sh
for argument do
    case "$argument" in */.manager-lock-v3)
        : > "$UPDATE_READY"
        n=0
        while [ ! -e "$UPDATE_RELEASE" ] && [ "$n" -lt 300 ]; do n=$((n+1)); sleep 0.05; done
        [ -e "$UPDATE_RELEASE" ] || exit 1 ;;
    esac
done
exec /bin/mkdir "$@"
SH
chmod +x "$work/pause-bin/mkdir"
UPDATE_READY=$work/update-ready; UPDATE_RELEASE=$work/update-release
export UPDATE_READY UPDATE_RELEASE
PATH="$work/pause-bin:$PATH" "$panack" toolchain update "$third" --offline > "$work/update-out" 2> "$work/update-error" &
update_pid=$!
attempt=0
while [ ! -e "$UPDATE_READY" ] && [ "$attempt" -lt 100 ]; do attempt=$((attempt+1)); sleep 0.05; done
test -e "$UPDATE_READY" || fail 'update did not reach mutation lock'
"$panack" toolchain use "$fourth" > "$work/out" 2> "$work/error"
before=$(cat "$prefix/active")
: > "$UPDATE_RELEASE"
if wait "$update_pid"; then fail 'update downgraded concurrent selection'; fi
update_pid=
contains "$work/update-error" 'cannot downgrade'
test "$(cat "$prefix/active")" = "$before" || fail 'concurrent selection lost'
pass

case_name=application-required-runtime-offline-miss-and-online-acquisition
required=9.2.0-alpha.1
cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"example.required_runtime","version":"1.0.0","language":"modules-v1","toolchain":"$required","source":"src","exports":{},"dependencies":{},"commands":{"required-tool":"main.panack"}}
JSON
printf 'import stdlib/acquisition_probe::{label}\nmain(): Void { print(label()) }\n' > "$work/app/src/main.panack"
printf 'pub pure label(): Str { "required runtime stdlib" }\n' > "$work/stage/panackelty/share/panackelty/stdlib/acquisition_probe.panack"
archive "$required"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/required-app.tar.gz" -C "$work/app" .
before=$(cat "$prefix/active")
cp "$work/requests" "$work/no-network"
if "$panack" install "$work/required-app.tar.gz" --offline > "$work/out" 2> "$work/error"; then fail 'missing offline runtime accepted'; fi
contains "$work/error" 'offline installation cannot download'
cmp "$work/requests" "$work/no-network" || fail 'offline application attempted network'
test "$(cat "$prefix/active")" = "$before" || fail 'offline failure changed generation'
"$panack" install "$work/required-app.tar.gz" > "$work/out" 2> "$work/error"
after=$(cat "$prefix/active")
cmp "$prefix/generations/$before/runtime" "$prefix/generations/$after/runtime" || fail 'application changed default'
cmp "$prefix/generations/$before/previous" "$prefix/generations/$after/previous" || fail 'application changed selection history'
"$panack" required-tool > "$work/out"; contains "$work/out" 'required runtime stdlib'
"$panack" info required-tool > "$work/out"; contains "$work/out" "$required"
for receipt in "$prefix/runtime-records/$required-$platform-"*; do
    test ! -e "$receipt/explicit" || fail 'automatic runtime gained explicit retention'
done
pass
case_name=application-required-runtime-offline-hit-and-pinned-invocation
"$panack" uninstall required-tool > "$work/out" 2> "$work/error"
TOOLCHAIN_NETWORK=no; export TOOLCHAIN_NETWORK
cp "$work/requests" "$work/no-network"
"$panack" install "$work/required-app.tar.gz" --offline > "$work/out" 2> "$work/error"
"$panack" toolchain use "$second" > "$work/out" 2> "$work/error"
"$panack" required-tool > "$work/out"; contains "$work/out" 'required runtime stdlib'
cmp "$work/requests" "$work/no-network" || fail 'cached preparation or invocation attempted network'
pass

case_name=application-update-acquires-runtime-and-retains-previous-pin
required_update=9.2.0
archive "$required_update"
sed "s/$required/$required_update/" "$work/app/panack.json" > "$work/new-manifest"
mv "$work/new-manifest" "$work/app/panack.json"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/update-app.tar.gz" -C "$work/app" .
before=$(cat "$prefix/active")
cp "$work/requests" "$work/no-network"
if "$panack" update required-tool --source "$work/update-app.tar.gz" --offline > "$work/out" 2> "$work/error"; then fail 'offline update fetched runtime'; fi
cmp "$work/requests" "$work/no-network" || fail 'offline update attempted network'
test "$(cat "$prefix/active")" = "$before" || fail 'failed application update changed generation'
TOOLCHAIN_NETWORK=yes; export TOOLCHAIN_NETWORK
"$panack" update required-tool --source "$work/update-app.tar.gz" > "$work/out" 2> "$work/error"
after=$(cat "$prefix/active")
cmp "$prefix/generations/$before/runtime" "$prefix/generations/$after/runtime" || fail 'application update changed default'
"$panack" info required-tool > "$work/out"; contains "$work/out" "$required_update"
"$panack" required-tool > "$work/out"; contains "$work/out" 'required runtime stdlib'
if "$panack" toolchain uninstall "$required" > "$work/out" 2> "$work/error"; then fail 'previous application runtime reclaimed'; fi
pass

case_name=application-managed-repair-rollback-and-runtime-retention
app_store=$HOME/.local/share/panackelty/applications-v1
before=$(cat "$prefix/active")
app_revision=$(awk '$1=="required-tool" {print $2}' "$prefix/generations/$before/registry")
printf changed > "$app_store/versions/$app_revision/metadata"
cp "$work/requests" "$work/no-network"
"$panack" repair required-tool --offline > "$work/out" 2> "$work/error"
after=$(cat "$prefix/active")
test "$before" != "$after" || fail 'repair did not publish generation'
cmp "$prefix/generations/$before/runtime" "$prefix/generations/$after/runtime" || fail 'repair changed default runtime'
"$panack" rollback required-tool > "$work/out" 2> "$work/error"
"$panack" info required-tool > "$work/out"; contains "$work/out" "$required"
"$panack" rollback required-tool > "$work/out" 2> "$work/error"
"$panack" info required-tool > "$work/out"; contains "$work/out" "$required_update"
active=$(cat "$prefix/active")
app_revision=$(awk '$1=="required-tool" {print $2}' "$prefix/generations/$active/registry")
app_previous=$(awk '{print $1}' "$app_store/versions/$app_revision/previous")
printf changed > "$app_store/versions/$app_previous/metadata"
if "$panack" toolchain uninstall "$required" > "$work/out" 2> "$work/error"; then fail 'recovery-backed previous runtime reclaimed'; fi
contains "$work/error" 'current or previous application runtime'
"$panack" rollback required-tool > "$work/out" 2> "$work/error"
"$panack" rollback required-tool > "$work/out" 2> "$work/error"
cmp "$work/requests" "$work/no-network" || fail 'repair or rollback attempted network'
pass

# All discovery fixtures use the public wire shape and fixed official URLs.
release() {
    release_version=$1
    release_alpha=false; case "$release_version" in *-alpha.*) release_alpha=true ;; esac
    release_name=panackelty-$release_version-$platform.tar.gz
    release_url=https://github.com/sproates/panackelty/releases/download/v$release_version
    printf '{"draft":false,"prerelease":%s,"tag_name":"v%s","assets":[' "$release_alpha" "$release_version"
    printf '{"name":"%s","state":"uploaded","browser_download_url":"%s/%s"},' "$release_name" "$release_url" "$release_name"
    printf '{"name":"%s.sha256","state":"uploaded","browser_download_url":"%s/%s.sha256"}]}' "$release_name" "$release_url" "$release_name"
}
mv "$work/bin/curl" "$work/bin/archive-curl"
cat > "$work/bin/curl" <<'SH'
#!/bin/sh
set -eu
for argument do url=$argument; done
case "$url" in https://api.github.com/repos/sproates/panackelty/releases\?per_page=25\&page=*) ;; *) exec "$TOOLCHAIN_CURL" "$@" ;; esac
output=; bounded=false
while [ "$#" -gt 0 ]; do
    case "$1" in --output) output=$2; shift ;; --max-filesize) [ "$2" = 1048576 ]; bounded=true; shift ;; esac
    shift
done
"$bounded"
printf '%s\n' "$url" >> "$TOOLCHAIN_REQUESTS"
[ "${TOOLCHAIN_NETWORK:-yes}" = yes ] || exit 97
page=${url##*=}
cp "$TOOLCHAIN_PAGES/$page.json" "$output"
printf '%s' "${TOOLCHAIN_STATUS:-200}"
SH
chmod +x "$work/bin/curl"
TOOLCHAIN_CURL=$work/bin/archive-curl; TOOLCHAIN_PAGES=$work/pages
export TOOLCHAIN_CURL TOOLCHAIN_PAGES
mkdir "$work/pages"
TOOLCHAIN_NETWORK=yes; export TOOLCHAIN_NETWORK
{
    printf '['; release 9.3.0-alpha.9; printf ','; release 9.3.0-alpha.10
    printf ','; release "$fourth"; printf ',{"draft":true},'
    printf '{"draft":false,"tag_name":"v99.0.0-beta.1"}]\n'
} > "$work/pages/1.json"
case_name=toolchain-discovery-channel-order-and-no-mutation
before=$(cat "$prefix/active")
"$panack" toolchain list --available > "$work/out" 2> "$work/error"
test "$(sed -n '2s/[[:space:]].*//p' "$work/out")" = 9.3.0-alpha.10 || fail 'alpha order is not semantic'
contains "$work/out" 'protocol checked on acquisition'
absent "$work/out" beta
"$panack" toolchain list --available --channel stable > "$work/out" 2> "$work/error"
contains "$work/out" "$fourth"; absent "$work/out" alpha
test "$(cat "$prefix/active")" = "$before" || fail 'listing changed generation'
pass
case_name=toolchain-discovery-newest-unavailable-no-fallback
printf '[{"draft":false,"prerelease":false,"tag_name":"v99.0.0","assets":[]},' > "$work/pages/1.json"
release "$fourth" >> "$work/pages/1.json"; printf ']\n' >> "$work/pages/1.json"
if "$panack" toolchain update > "$work/out" 2> "$work/error"; then fail 'missing newest fell back'; fi
contains "$work/error" 'newest release 99.0.0: missing platform archive'
test "$(cat "$prefix/active")" = "$before" || fail 'unsupported newest changed selection'
pass
case_name=toolchain-channel-update-and-stable-default
printf '[' > "$work/pages/1.json"; release "$fourth" >> "$work/pages/1.json"; printf ']\n' >> "$work/pages/1.json"
"$panack" toolchain update --channel stable > "$work/out" 2> "$work/error"
"$panack" --version > "$work/out"; contains "$work/out" "$fourth"
before=$(cat "$prefix/active")
"$panack" toolchain update > "$work/out" 2> "$work/error"
test "$(cat "$prefix/active")" = "$before" || fail 'equal discovered update lost history'
"$panack" required-tool > "$work/out"; contains "$work/out" 'required runtime stdlib'
pass
case_name=toolchain-discovery-rejects-offline-and-invalid-options-before-network
cp "$work/requests" "$work/no-network"
if "$panack" toolchain update '' > "$work/out" 2> "$work/error"; then fail 'empty version started discovery'; fi
for arguments in 'update --offline' 'update 9.1.0 --channel stable' 'list --channel stable' 'list --available --offline' 'list --available --channel beta'; do
    # Intentional splitting of fixed test argument vectors.
    if "$panack" toolchain $arguments > "$work/out" 2> "$work/error"; then fail "invalid arguments accepted: $arguments"; fi
done
cmp "$work/requests" "$work/no-network" || fail 'invalid discovery arguments reached network'
pass
case_name=toolchain-discovery-pagination-and-late-failure
printf '[' > "$work/pages/1.json"
i=0
while [ "$i" -lt 25 ]; do
    [ "$i" = 0 ] || printf ',' >> "$work/pages/1.json"
    # Real release objects contain long notes and author/asset metadata. Keep a
    # typical 18 KiB body per entry so this is not a tiny pagination surrogate.
    printf '{"draft":true,"body":"' >> "$work/pages/1.json"
    awk 'BEGIN { for (j=0;j<18432;j++) printf "x" }' >> "$work/pages/1.json"
    printf '"}' >> "$work/pages/1.json"
    i=$((i+1))
done
printf ']\n' >> "$work/pages/1.json"
printf '[' > "$work/pages/2.json"; release "$required" >> "$work/pages/2.json"; printf ']\n' >> "$work/pages/2.json"
"$panack" toolchain list --available --channel alpha > "$work/out" 2> "$work/error"
contains "$work/out" "$required"; contains "$work/requests" 'page=2'
printf '{invalid' > "$work/pages/2.json"
if "$panack" toolchain list --available > "$work/out" 2> "$work/error"; then fail 'invalid second page accepted'; fi
test ! -s "$work/out" || fail 'partial catalogue printed'
TOOLCHAIN_STATUS=429; export TOOLCHAIN_STATUS
if "$panack" toolchain update > "$work/out" 2> "$work/error"; then fail 'rate limit accepted'; fi
contains "$work/error" 'HTTP 429'
test "$(cat "$prefix/active")" = "$before" || fail 'discovery failure changed generation'
pass

case_name=application-acquisition-rechecks-current-default-reserved-names
unset TOOLCHAIN_STATUS
TOOLCHAIN_NETWORK=yes; export TOOLCHAIN_NETWORK
required_race=9.6.0
archive "$required_race"
# This independently retained fixture adds a reserved command. Its wrapper
# forwards every other operation to the real VM and is included in its receipt.
cp "$work/stage/panackelty/libexec/panackelty/panack-vm" "$work/stage/panackelty/libexec/panackelty/panack-vm.real"
cat > "$work/stage/panackelty/libexec/panackelty/panack-vm" <<'SH'
#!/bin/sh
set -eu
real=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/panack-vm.real
if [ "${3:-}" = app-reserved ]; then
    "$real" "$@"
    printf 'reserved-race\n'
else exec "$real" "$@"; fi
SH
chmod +x "$work/stage/panackelty/libexec/panackelty/panack-vm"
reserved_default=9.7.0
archive "$reserved_default"
"$panack" toolchain install "$reserved_default" > "$work/out" 2> "$work/error"
mv "$work/stage/panackelty/libexec/panackelty/panack-vm.real" "$work/stage/panackelty/libexec/panackelty/panack-vm"
cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"example.reserved_race","version":"1.0.0","language":"modules-v1","toolchain":"$required_race","source":"src","exports":{},"dependencies":{},"commands":{"reserved-race":"main.panack"}}
JSON
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/race-app.tar.gz" -C "$work/app" .
mkdir "$work/acquire-pause"
cat > "$work/acquire-pause/mkdir" <<'SH'
#!/bin/sh
set -eu
for argument do
    case "$argument" in */.manager-lock-v3)
        count=0; [ ! -e "$ACQUIRE_COUNT" ] || count=$(cat "$ACQUIRE_COUNT")
        count=$((count+1)); printf '%s\n' "$count" > "$ACQUIRE_COUNT"
        if [ "$count" = 3 ]; then
            : > "$ACQUIRE_READY"
            n=0
            while [ ! -e "$ACQUIRE_RELEASE" ] && [ "$n" -lt 600 ]; do n=$((n+1)); sleep 0.05; done
            [ -e "$ACQUIRE_RELEASE" ] || exit 1
        fi ;;
    esac
done
exec /bin/mkdir "$@"
SH
chmod +x "$work/acquire-pause/mkdir"
ACQUIRE_COUNT=$work/acquire-count; ACQUIRE_READY=$work/acquire-ready; ACQUIRE_RELEASE=$work/acquire-release
export ACQUIRE_COUNT ACQUIRE_READY ACQUIRE_RELEASE
PATH="$work/acquire-pause:$PATH" "$panack" install "$work/race-app.tar.gz" > "$work/race-out" 2> "$work/race-error" &
update_pid=$!
attempt=0
while [ ! -e "$ACQUIRE_READY" ] && [ "$attempt" -lt 600 ]; do attempt=$((attempt+1)); sleep 0.05; done
if [ ! -e "$ACQUIRE_READY" ]; then cat "$work/race-error" >&2; fail 'application did not reach post-acquisition lock'; fi
"$panack" toolchain use "$reserved_default" > "$work/out" 2> "$work/error"
before=$(cat "$prefix/active")
: > "$ACQUIRE_RELEASE"
if wait "$update_pid"; then fail 'application shadowed concurrently selected reserved command'; fi
update_pid=
contains "$work/race-error" 'application command conflicts with selected runtime: reserved-race'
test "$(cat "$prefix/active")" = "$before" || fail 'application overwrote concurrent default'
absent "$prefix/generations/$before/registry" reserved-race
pass
