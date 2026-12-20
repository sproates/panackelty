#!/bin/sh

set -eu

if [ "$#" -ne 2 ]; then
  echo "usage: release_archive_smoke.sh ARCHIVE VERSION" >&2
  exit 2
fi

archive=$1
release_version=$2
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
case "$archive" in
  /*) ;;
  *) archive=$(pwd)/$archive ;;
esac

temporary=$(mktemp -d "${TMPDIR:-/tmp}/panack-release.XXXXXX")
server_pid=
cleanup() {
  if [ -n "$server_pid" ]; then kill "$server_pid" 2>/dev/null || :; wait "$server_pid" 2>/dev/null || :; fi
  rm -rf "$temporary"
}
trap cleanup EXIT HUP INT TERM
http_client=${PANACK_HTTP_CLIENT:?}

fail() {
  echo "release smoke: $*" >&2
  exit 1
}

run_clean() {
  PATH="$runtime_path" PANACKELTY_STDLIB_PATH=/unavailable \
    "$panack" "$@"
}

mkdir -p "$temporary/unpacked" "$temporary/relocated" "$temporary/runtime-bin"
tar -xzf "$archive" -C "$temporary/unpacked"
test -x "$temporary/unpacked/panackelty/bin/panack" || \
  fail "archive does not contain panackelty/bin/panack"
mv "$temporary/unpacked/panackelty" "$temporary/relocated/toolchain"

# Release executables must not depend on a developer's Homebrew/build prefix.
# Linux runtime packages and macOS system libraries remain OS prerequisites.
native_vm=$temporary/relocated/toolchain/libexec/panackelty/panack-vm
case "$(uname -s)" in
  Darwin)
    otool -L "$native_vm" >"$temporary/libraries"
    awk 'NR > 1 && $1 !~ /^\/usr\/lib\// && $1 !~ /^\/System\/Library\// { bad=1 }
      END { exit bad }' "$temporary/libraries" || fail "native library outside macOS system directories"
    ;;
  Linux)
    ldd "$native_vm" >"$temporary/libraries"
    if grep -F 'not found' "$temporary/libraries" >/dev/null; then
      fail "native runtime library missing"
    fi
    awk '{ for (i=1;i<=NF;i++) if ($i ~ /^\// && $i !~ /^\/(usr\/)?lib(64)?\//) bad=1 }
      END { exit bad }' "$temporary/libraries" || fail "native library outside Linux system directories"
    ;;
esac

for utility in dirname mktemp rm readlink; do
  utility_path=$(command -v "$utility")
  ln -s "$utility_path" "$temporary/runtime-bin/$utility"
done
runtime_path=$temporary/runtime-bin
panack=$temporary/relocated/toolchain/bin/panack
workspace=$temporary/workspace
mkdir -p "$workspace"
cd "$workspace"

printf 'panack %s (bytecode 10)\n' "$release_version" >version.expected
run_clean --version >version.stdout 2>version.stderr || \
  fail "--version failed"
cmp version.expected version.stdout || fail "--version output differs"
test ! -s version.stderr || fail "--version wrote unexpected stderr"

run_clean --help >help.stdout 2>help.stderr || fail "--help failed"
grep 'usage: panack ' help.stdout >/dev/null || fail "--help is missing usage"
test ! -s help.stderr || fail "--help wrote unexpected stderr"
grep -F 'panack deps --help' help.stdout >/dev/null || fail "top-level help omits packages"

# The relocated distribution must perform real gzip, checksum and cache work
# without Git, curl, tar or build tools on the command's PATH.
for operation in '' lock update restore; do
  if [ -n "$operation" ]; then
    run_clean deps "$operation" --help >deps-help.stdout 2>deps-help.stderr
  else
    run_clean deps --help >deps-help.stdout 2>deps-help.stderr
  fi
  grep -F 'usage: panack deps add ALIAS SOURCE' deps-help.stdout >/dev/null || fail "dependency addition help missing"
  grep -F 'panack deps lock --project PATH' deps-help.stdout >/dev/null || fail "package lock help missing"
  grep -F 'panack deps update --project PATH' deps-help.stdout >/dev/null || fail "package update help missing"
  grep -F 'panack deps restore --project PATH' deps-help.stdout >/dev/null || fail "package restore help missing"
  grep -F -- '--offline forbids network access' deps-help.stdout >/dev/null || fail "offline help missing"
  test ! -s deps-help.stderr || fail "package help wrote stderr"
done
run_clean deps add --help >deps-help.stdout 2>deps-help.stderr
for source in 'add http' '--path DIRECTORY' '--archive ARCHIVE_OR_HTTPS_URL' '--git HTTPS_URL --ref REF'; do
  grep -F -- "$source" deps-help.stdout >/dev/null || fail "dependency source help missing: $source"
done
test ! -s deps-help.stderr || fail "dependency addition help wrote stderr"
mkdir -p app/src library/src command-link
cat >app/panack.json <<EOF
{"schema":1,"package":"installed.app","version":"1.0.0","language":"modules-v1","toolchain":"$release_version","source":"src","entry":"main.panack","exports":{},"dependencies":{"lib":{"archive":"../library.tar.gz"}}}
EOF
cat >library/panack.json <<EOF
{"schema":1,"package":"installed.library","version":"1.0.0","language":"modules-v1","toolchain":"$release_version","source":"src","exports":{"api":"api.panack"},"dependencies":{}}
EOF
printf '%s\n' 'pub pure answer(): Nat { 42 }' >library/src/api.panack
printf '%s\n' 'import lib/api as lib' 'main(): Void { print(lib.answer()) }' >app/src/main.panack
COPYFILE_DISABLE=1 tar --format ustar -czf library.tar.gz -C library .
ln -s "$panack" command-link/panack
panack=$workspace/command-link/panack
run_clean deps lock --project app/panack.json >deps.stdout
cp app/panack.lock.json original.lock
run_clean run --project app/panack.json >deps.stdout
test "$(cat deps.stdout)" = 42 || fail "installed archive program output differs"
rm -r app/.panack_modules
run_clean deps restore --project app/panack.json --offline >deps.stdout
cmp original.lock app/panack.lock.json || fail "installed restore changed lock"
run_clean check --project app/panack.json >deps.stdout
run_clean compile --project app/panack.json -o dependency.bc >deps.stdout
run_clean deps update --project app/panack.json lib >deps.stdout
tool=$temporary/relocated/toolchain/share/panackelty/panack-packages-v1.bc
mv "$tool" "$tool.saved"
run_clean run dependency.bc >deps.stdout
test "$(cat deps.stdout)" = 42 || fail "bytecode needs package tool"
if run_clean deps --help >deps.stdout 2>deps.stderr; then
  fail "missing package tool accepted"
else
  test "$?" = 127 || fail "missing package tool status differs"
fi
grep -F 'package tool not found' deps.stderr >/dev/null || fail "missing tool explanation absent"
mv "$tool.saved" "$tool"

cat >hello.panack <<'EOF'
import stdlib/host as host

main(): Void {
  arguments: [Str] = host.arguments()
  selected: Option[Str] = Some(arguments[0])
  print(arguments.len())
  match selected {
    Some(value) => print(value),
    None() => print("missing")
  }
}
EOF

printf 'ok\n' >check.expected
run_clean check hello.panack >check.stdout 2>check.stderr || \
  fail "source check failed"
cmp check.expected check.stdout || fail "source check output differs"
test ! -s check.stderr || fail "source check wrote unexpected stderr"

printf '2\nalpha\n' >source.expected
run_clean run hello.panack alpha beta >source.stdout 2>source.stderr || \
  fail "source execution failed"
cmp source.expected source.stdout || fail "source output differs"
test ! -s source.stderr || fail "source execution wrote unexpected stderr"

cat >fruit.panack <<'EOF'
record Fruit { value: Nat }
impl Fruit {
  pure apple(): Nat { self.value }
  pure banana(): Nat { self.value + 1 }
}
main(): Void {
  first = Fruit(10)
  second = Fruit(20)
  print(first.apple())
  print(first.banana())
  print(second.apple())
  print(second.banana())
}
EOF
printf '10\n11\n20\n21\n' >fruit.expected
run_clean run fruit.panack >fruit.stdout
cmp fruit.expected fruit.stdout || fail "original Fruit output differs"
run_clean compile fruit.panack -o fruit.bc >/dev/null
rm fruit.panack
run_clean run fruit.bc >fruit.stdout
cmp fruit.expected fruit.stdout || fail "original Fruit saved-bytecode output differs"

# Exercise owned dispatch through the relocated installed toolchain, including
# project manifests and saved bytecode after the copied sources are removed.
for fixture in owned_method_dispatch owned_imports owned_generic_methods owned_intrinsics \
    owned_callbacks owned_async_handlers owned_core_methods owned_server_map \
    owned_server_map_alias owned_server_map_facade owned_server_map_identity owned_server_map_namespace; do
  cp -R "$root/tests/functional/cases/$fixture" "$workspace/$fixture"
done
for fixture in owned_method_dispatch owned_imports owned_generic_methods owned_intrinsics \
    owned_callbacks owned_async_handlers owned_core_methods owned_server_map \
    owned_server_map_alias owned_server_map_facade owned_server_map_identity owned_server_map_namespace; do
  directory="$workspace/$fixture"
  if [ -f "$directory/panack.json" ]; then
    run_clean run --project "$directory/panack.json" >owned.stdout
    run_clean compile --project "$directory/panack.json" -o "$workspace/$fixture.bc" >/dev/null
  else
    source="$directory/main.panack"
    if [ -f "$directory/source.path" ]; then
      original=$(cat "$directory/source.path")
      source="$workspace/${original#tests/functional/cases/}"
    fi
    run_clean run "$source" >owned.stdout
    run_clean compile "$source" -o "$workspace/$fixture.bc" >/dev/null
  fi
  cmp "$directory/expected.stdout" owned.stdout || fail "$fixture source output differs"
  cp "$directory/expected.stdout" "$workspace/$fixture.expected"
done
for fixture in owned_method_dispatch owned_imports owned_generic_methods owned_intrinsics \
    owned_callbacks owned_async_handlers owned_core_methods owned_server_map \
    owned_server_map_alias owned_server_map_facade owned_server_map_identity owned_server_map_namespace; do
  rm -rf "$workspace/$fixture"
done
for expected in "$workspace"/owned_*.expected; do
  run_clean run "${expected%.expected}.bc" >owned.stdout
  cmp "$expected" owned.stdout || fail "owned saved-bytecode output differs"
done
printf 'main(): Void { print("abc"->len()) }\n' >obsolete-arrow.panack
if run_clean check obsolete-arrow.panack >owned.stdout 2>owned.stderr; then
  fail "obsolete arrow accepted"
fi
grep -F 'arrow receiver calls are not supported' owned.stderr >/dev/null || \
  fail "arrow migration diagnostic missing"

printf 'wrote hello.bc\n' >compile.expected
run_clean compile hello.panack -o hello.bc >compile.stdout 2>compile.stderr || \
  fail "compilation failed"
test -s hello.bc || fail "compilation did not create bytecode"
cmp compile.expected compile.stdout || fail "compilation output differs"
test ! -s compile.stderr || fail "compilation wrote unexpected stderr"

printf '1\ngamma\n' >bytecode.expected
run_clean run hello.bc gamma >bytecode.stdout 2>bytecode.stderr || \
  fail "bytecode execution failed"
cmp bytecode.expected bytecode.stdout || fail "bytecode output differs"
test ! -s bytecode.stderr || fail "bytecode execution wrote unexpected stderr"

cat >inferred.panack <<'EOF'
main(): Void {
  name = "Ada"
  mut total = 0
  for value in [1, 2, 3] { total = total + value }
  print(name)
  print(total)
}
EOF
printf 'Ada\n6\n' >inferred.expected
run_clean run inferred.panack >inferred.stdout 2>inferred.stderr || \
  fail "inferred source execution failed"
cmp inferred.expected inferred.stdout || fail "inferred source output differs"
test ! -s inferred.stderr || fail "inferred source wrote unexpected stderr"

cat >broken.panack <<'EOF'
main(): Void {
  print(missing)
}
EOF
printf 'error: %s/broken.panack:2:9: unknown local value missing\n' "$(pwd -P)" >broken.expected
cat >>broken.expected <<'EOF'
  2 |   print(missing)
    |         ^
EOF
if run_clean check broken.panack >broken.stdout 2>broken.stderr; then
  fail "invalid source was accepted"
fi
test ! -s broken.stdout || fail "invalid source wrote unexpected stdout"
cmp broken.expected broken.stderr || fail "source excerpt differs"

printf 'not Panackelty bytecode' >malformed.bc
if run_clean check malformed.bc >malformed.stdout 2>malformed.stderr; then
  fail "malformed bytecode was accepted"
fi
test ! -s malformed.stdout || fail "malformed bytecode wrote unexpected stdout"
grep 'not a Panackelty bytecode file' malformed.stderr >/dev/null || \
  fail "malformed-bytecode diagnostic differs"

namespace_source=$temporary/relocated/toolchain/examples/namespaces/trip_planner/main.panack
printf 'wrote inventory trip.pinv\n' >inventory.expected
run_clean inventory "$namespace_source" -o trip.pinv >inventory.stdout 2>inventory.stderr || \
  fail "packaged source inventory failed"
cmp inventory.expected inventory.stdout || fail "inventory output differs"
test ! -s inventory.stderr || fail "inventory wrote unexpected stderr"
run_clean inventory-check "$namespace_source" --inventory trip.pinv \
  >inventory-check.stdout 2>inventory-check.stderr || fail "packaged inventory check failed"
grep -Fx 'inventory: valid' inventory-check.stdout >/dev/null || \
  fail "inventory check did not confirm validity"
test ! -s inventory-check.stderr || fail "inventory check wrote unexpected stderr"

run_clean compile "$namespace_source" -o trip.bc >coverage-compile.stdout \
  2>coverage-compile.stderr || fail "packaged coverage fixture compile failed"
test -s trip.bc || fail "packaged coverage fixture produced no bytecode"
test ! -s coverage-compile.stderr || fail "coverage fixture compile wrote unexpected stderr"
cat "$root/tests/functional/expected/examples/trip_planner.stdout" >coverage.expected
run_clean coverage-run trip.bc trip.pinv trip.pcov >coverage.stdout 2>coverage.stderr || \
  fail "packaged coverage collection failed"
cmp coverage.expected coverage.stdout || fail "coverage collection changed program output"
test -s trip.pcov || fail "coverage collection produced no record"
test ! -s coverage.stderr || fail "coverage collection wrote unexpected stderr"
run_clean coverage-report "$namespace_source" --inventory trip.pinv --coverage trip.pcov \
  >coverage-report.stdout 2>coverage-report.stderr || fail "packaged coverage report failed"
grep -F 'coverage: single-execution terminal=1' coverage-report.stdout >/dev/null || \
  fail "coverage report is missing its terminal record"
test ! -s coverage-report.stderr || fail "coverage report wrote unexpected stderr"

run_clean coverage-session trip-session trip.bc trip.pinv -- \
  >coverage-session.stdout 2>coverage-session.stderr || \
  fail "packaged coverage session failed"
cmp coverage.expected coverage-session.stdout || fail "coverage session changed program output"
run_clean coverage-aggregate --source "$namespace_source" trip.pinv --session trip-session \
  >coverage-aggregate.stdout 2>coverage-aggregate.stderr || \
  fail "packaged coverage aggregation failed"
grep -F 'aggregate sessions=1 executions=1' coverage-aggregate.stdout >/dev/null || \
  fail "coverage aggregation is missing its session summary"
test ! -s coverage-aggregate.stderr || fail "coverage aggregation wrote unexpected stderr"

for example in http_server http_contextual_server; do
  http_manifest=$temporary/relocated/toolchain/examples/network/$example/panack.json
  peer_mode=example
  if [ "$example" = http_contextual_server ]; then peer_mode=installed-contextual; fi
  run_clean check --project "$http_manifest" >http-check.stdout 2>http-check.stderr || \
    fail "installed HTTP example project check failed"
  test ! -s http-check.stderr || fail "installed HTTP example check wrote unexpected stderr"
  run_clean compile --project "$http_manifest" -o http-server.bc \
    >http-compile.stdout 2>http-compile.stderr || fail "installed HTTP example compile failed"
  test -s http-server.bc || fail "installed HTTP example produced no bytecode"
  test ! -s http-compile.stderr || fail "installed HTTP example compile wrote unexpected stderr"
  for mode in source bytecode; do
    http_port=$("$http_client" port)
    if [ "$mode" = source ]; then
      env PATH="$runtime_path" PANACKELTY_STDLIB_PATH=/unavailable \
        "$panack" run --project "$http_manifest" "$http_port" >http-run.stdout 2>http-run.stderr &
    else
      env PATH="$runtime_path" PANACKELTY_STDLIB_PATH=/unavailable \
        "$panack" run http-server.bc "$http_port" >http-run.stdout 2>http-run.stderr &
    fi
    server_pid=$!
    # Source execution compiles before opening the listener. Wait for the
    # application's readiness signal before starting the HTTP protocol check.
    printf 'Listening on http://127.0.0.1:%s/\n' "$http_port" >http-run.expected
    remaining=900
    until cmp -s http-run.stdout http-run.expected; do
      if ! kill -0 "$server_pid" 2>/dev/null || [ "$remaining" = 0 ]; then
        cat http-run.stdout http-run.stderr >&2
        fail "installed HTTP example did not become ready: $example/$mode"
      fi
      remaining=$((remaining - 1))
      sleep 0.05
    done
    if ! "$http_client" "$http_port" "$peer_mode"; then
      cat http-run.stdout http-run.stderr >&2
      fail "independent HTTP client rejected installed example $example/$mode"
    fi
    kill -TERM "$server_pid"
    remaining=100
    while kill -0 "$server_pid" 2>/dev/null; do
      test "$remaining" != 0 || fail "installed HTTP example shutdown timed out"
      remaining=$((remaining - 1))
      sleep 0.05
    done
    wait "$server_pid" || fail "installed HTTP example execution failed"
    server_pid=
    printf 'Listening on http://127.0.0.1:%s/\n' "$http_port" >http-run.expected
    cmp http-run.stdout http-run.expected || fail "installed HTTP example readiness changed"
    test ! -s http-run.stderr || fail "installed HTTP example wrote unexpected stderr"
  done
done

sh "$root/tests/html_package.sh" "$temporary/relocated/toolchain" "$root"

sh "$root/tests/functional/cases/cli_commands/package_relocation.sh" \
  "$temporary/relocated/toolchain/share/panackelty/compiler-v10.bc" \
  "$release_version" \
  "$temporary/relocated/toolchain/share/panackelty/stdlib" \
  "$temporary/relocated/toolchain/libexec/panackelty/panack-vm" \
  "$panack"

echo "release smoke: ok"
