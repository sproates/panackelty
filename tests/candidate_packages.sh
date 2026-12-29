#!/bin/sh
# Test exact candidate bytes in disposable installations; never publish/select stable.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
[ "$#" = 1 ] && [ -f "$1" ]
archive=$(CDPATH= cd -- "$(dirname -- "$1")" && pwd -P)/$(basename -- "$1")
version=0.1.0-alpha.20
work=$(mktemp -d "${TMPDIR:-/tmp}/candidate-install.XXXXXXXX")
phase=archive
pid=
cleanup() {
  status=$?
  if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; fi
  if [ "$status" != 0 ]; then echo "FAILED phase=$phase status=$status" >&2; for log in "$work"/*.log; do if [ -f "$log" ]; then printf "Log: %s\n" "${log##*/}" >&2; cat "$log" >&2; fi; done; fi
  rm -rf "$work"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
unset SUDO_USER ZDOTDIR PANACKELTY_BOOTSTRAP_ROOT
# Hosted shared egress can exhaust anonymous GitHub API access. Authenticate only
# repository API reads; never forward the token to downloads or redirected hosts.
if [ -n "${GH_TOKEN:-}" ]; then
  PANACK_CANDIDATE_CURL=$(command -v curl); export PANACK_CANDIDATE_CURL
  mkdir "$work/transport"
  cat > "$work/transport/curl" <<'CURL'
#!/bin/sh
set -eu
for argument do
  case "$argument" in
    https://api.github.com/repos/sproates/panackelty/*)
      exec "$PANACK_CANDIDATE_CURL" "$@" --max-redirs 0 --header "Authorization: Bearer $GH_TOKEN" ;;
  esac
done
exec "$PANACK_CANDIDATE_CURL" "$@"
CURL
  chmod +x "$work/transport/curl"
  PATH="$work/transport:$PATH"; export PATH
fi

sum=$(shasum -a 256 "$archive"); sum=${sum%% *}
(cd "$(dirname "$archive")"; shasum -a 256 -c "$(basename "$archive").sha256")
mkdir "$work/extracted"
tar -xzf "$archive" -C "$work/extracted"
mv "$work/extracted/panackelty" "$work/relocated runtime"
runtime=$work/relocated\ runtime
"$runtime/bin/panack" --version | grep -Fx "panack $version (bytecode 10)"
cmp "$root/bootstrap/compiler-v10.bc" "$runtime/share/panackelty/compiler-v10.bc"
HOME="$work/fresh home"; export HOME; mkdir "$HOME"
if [ -x /bin/zsh ]; then SHELL=/bin/zsh; else SHELL=/bin/bash; fi; export SHELL
install_candidate() {
  sh "$root/scripts/install.sh" --version "$version" --archive "$archive" --sha256 "$sum" --bin-dir "$HOME/.local/bin" --configure-path > "$work/install.log" 2>&1
}
install_candidate
panack=$HOME/.local/bin/panack
env -i HOME="$HOME" SHELL="$SHELL" PATH=/usr/bin:/bin:/usr/sbin:/sbin "$SHELL" -lic 'command -v panack' > "$work/discovery.log" 2> "$work/shell.log"
test "$(cat "$work/discovery.log")" = "$panack"
printf 'main(): Void { print("candidate installed") }\n' > "$work/hello.panack"
"$panack" run "$work/hello.panack" > "$work/source.log"
"$panack" compile "$work/hello.panack" -o "$work/hello.bc"
"$panack" run "$work/hello.bc" > "$work/saved.log"
printf 'candidate installed\n' > "$work/expected"
cmp "$work/expected" "$work/source.log"; cmp "$work/source.log" "$work/saved.log"
cp "$root/tests/experiments/source_mapping/fixtures/nested.panack" "$work/failure.panack"
status=0
"$panack" run --source-errors "$work/failure.panack" > "$work/failure-out.log" 2> "$work/failure.log" || status=$?
test "$status" = 1
grep -F 'runtime source context:' "$work/failure.log"
grep -F 'error: VM trap: index is out of bounds' "$work/failure.log"
grep -F 'location: project/' "$work/failure.log"
"$panack" compile "$work/failure.panack" -o "$work/failure.bc" --source-map "$work/failure.pmap"
status=0
"$panack" run --source-errors "$work/failure.bc" --source "$work/failure.panack" --source-map "$work/failure.pmap" > "$work/saved-failure-out.log" 2> "$work/saved-failure.log" || status=$?
test "$status" = 1
cmp "$work/failure.log" "$work/saved-failure.log"
echo 'PASS relocated archive, fresh shell discovery, source/saved execution and installed source diagnostics'
HOME="$work/upgrade home"; export HOME; mkdir "$HOME"
sh "$root/scripts/install.sh" --version 0.1.0-alpha.19 --bin-dir "$HOME/.local/bin" --no-configure-path > "$work/alpha19.log" 2>&1
panack=$HOME/.local/bin/panack
"$panack" --version | grep -Fx 'panack 0.1.0-alpha.19 (bytecode 10)'
phase=published-alpha18-acquisition
"$panack" toolchain install 0.1.0-alpha.18 > "$work/alpha18.log" 2>&1
phase=published-http-install
"$panack" update http-server --version 0.1.0 > "$work/http-install.log" 2>&1
phase=retained-http-registry
manager=$HOME/.local/opt/panackelty-installer
registry() { printf '%s/generations/%s/registry\n' "$manager" "$(cat "$manager/active")"; }
awk '$1=="http-server" {print}' "$(registry)" > "$work/http-before"
test -s "$work/http-before"
phase=candidate-upgrade
install_candidate
"$panack" --version | grep -Fx "panack $version (bytecode 10)"
check_http() {
  awk '$1=="http-server" {print}' "$(registry)" > "$work/http-after"
  cmp "$work/http-before" "$work/http-after"
  "$panack" info http-server > "$work/http-info.log"
  grep -Fx '0.1.0' "$work/http-info.log"
  grep -F '0.1.0-alpha.18' "$work/http-info.log"
  "$panack" http-server --version | grep -Fx 'panackelty-http-server 1'
}
check_http
mkdir "$work/site"; printf 'retained independent HTTP\n' > "$work/site/index.html"
port=$("$root/build/vm/http_client" port)
"$panack" http-server --root "$work/site" --port "$port" --no-cache --noindex > "$work/server.log" 2>&1 & pid=$!
curl --noproxy '*' --fail --silent --show-error --retry 10 --retry-connrefused --retry-delay 1 --max-time 2 "http://127.0.0.1:$port/" > "$work/body"
cmp "$work/site/index.html" "$work/body"
kill "$pid"; wait "$pid"; pid=
phase=rollback
"$panack" toolchain rollback > "$work/rollback.log" 2>&1
"$panack" --version | grep -Fx 'panack 0.1.0-alpha.19 (bytecode 10)'
check_http
phase=reselection
"$panack" toolchain use "$version" > "$work/reselect.log" 2>&1
"$panack" --version | grep -Fx "panack $version (bytecode 10)"
check_http
echo 'PASS published alpha.19 upgrade, rollback, reselection and retained HTTP 0.1.0/alpha.18 dispatch and serving'
phase=unsigned-package
if [ "$(uname -s)" = Darwin ]; then
  # Existing installer assertions include actual unsigned package payload installation.
  (cd "$root"; PANACK_PACKAGE_TEST_RUNTIME="$runtime" sh tests/macos_installer.sh)
  echo 'PASS unsigned macOS package payload; signing/notarisation not tested'
fi
