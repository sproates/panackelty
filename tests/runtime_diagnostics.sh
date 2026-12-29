#!/bin/sh
. tests/unit/harness/common.sh
child=
trap 'if [ -n "$child" ]; then kill "$child" 2>/dev/null || :; wait "$child" 2>/dev/null || :; fi; rm -rf "$work"' 0
compiler=${PANACK_TEST_COMPILER:-$root/build/diagnostic-compiler.bc}
mkdir -p "$work/tool/bin" "$work/tool/bootstrap" "$work/tool/build/tools" "$work/tool/src" "$work/tmp"
cp bin/panack "$work/tool/bin/panack"
cp "$compiler" "$work/tool/bootstrap/compiler-v10.bc"
cp VERSION "$work/tool/VERSION"
cp "${RUNTIME_DIAGNOSTICS_RUNNER:-build/tools/application-runner}" "$work/tool/build/tools/application-runner"
ln -s "$root/panack-vm" "$work/tool/native-vm"
ln -s "$root/src/stdlib" "$work/tool/src/stdlib"
ln -s "$root/build/tools/panack-packages.bc" "$work/tool/build/tools/panack-packages.bc"
cat > "$work/tool/panack-vm" <<'VM'
#!/bin/sh
base=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ "${1-}" = --failure-report ]; then printf 'execution\n' >> "$base/../executions"; fi
if [ "${3-}" = compile ] && [ -f "$base/../no-map" ]; then
  for argument do [ "$argument" != --source-map ] || exit 88; done
fi
if [ "${3-}" = locate ]; then
  printf 'locate\n' >> "$base/../lookups"
  if [ -f "$base/../hang" ]; then exec sleep 5; fi
  if [ -f "$base/../corrupt" ]; then
    for report do :; done
    case "$(cat "$base/../corrupt")" in
      identity) dd if=/dev/zero of="$report" bs=1 seek=8 count=32 conv=notrunc 2>/dev/null ;;
      index) printf '77777777' | dd of="$report" bs=1 seek=42 count=4 conv=notrunc 2>/dev/null ;;
      large) dd if=/dev/zero of="$report" bs=300 count=1 2>/dev/null ;;
      *) printf 'invalid report' > "$report" ;;
    esac
  fi
fi
exec "$base/native-vm" "$@"
VM
chmod +x "$work/tool/panack-vm"
panack=$work/tool/bin/panack
export TMPDIR=$work/tmp
unset PANACKELTY_BOOTSTRAP_ROOT
invoke() {
  expected=$1; shift
  status=0; "$panack" "$@" > "$work/out" 2> "$work/error" || status=$?
  [ "$status" = "$expected" ] || { cat "$work/error" >&2; fail "status $status instead of $expected"; }
  [ -z "$(ls -A "$work/tmp")" ] || fail 'private workspace leaked'
}
case_name=runtime-source-saved-imported-generic-frames
for name in nested imported generic; do
  source=$root/tests/experiments/source_mapping/fixtures/$name.panack
  invoke 1 run --source-errors "$source"
  contains "$work/error" 'error: VM trap: index is out of bounds'
  contains "$work/error" 'runtime source context:'
  contains "$work/error" 'location: project/'
  contains "$work/error" 'frame: 1'
  cp "$work/error" "$work/source-error"
  invoke 0 compile "$source" -o "$work/$name.bc" --source-map "$work/$name.pmap"
  invoke 1 run --source-errors "$work/$name.bc" --source "$source" --source-map "$work/$name.pmap"
  cmp "$work/error" "$work/source-error" || fail 'source/saved locations differ'
done
[ "$(wc -l < "$work/lookups" | tr -d ' ')" = 6 ] || fail 'multiple replays per failure'
pass
case_name=runtime-fallback-and-single-execution
printf 'invalid map' > "$work/bad.pmap"
invoke 1 run --source-errors "$work/nested.bc" --source "$root/tests/experiments/source_mapping/fixtures/nested.panack" --source-map "$work/bad.pmap"
contains "$work/error" 'source context unavailable:'
absent "$work/error" 'frame: 0'
invoke 1 run --source-errors "$work/nested.bc"
contains "$work/error" 'source context unavailable:'
touch "$work/corrupt"
invoke 1 run --source-errors "$root/tests/experiments/source_mapping/fixtures/nested.panack"
contains "$work/error" 'source context unavailable:'
rm "$work/corrupt"
pass
cat > "$work/arguments.panack" <<'PANACK'
import stdlib/host as host
main(): Void { for argument in host.arguments() { print(argument) }; host.stderr("error-like program text"); host.exit(23) }
PANACK
case_name=runtime-arguments-and-deliberate-exit
invoke 23 run --source-errors "$work/arguments.panack" -- 'two words' '' '--source-errors'
printf 'two words\n\n--source-errors\n' > "$work/expected"
cmp "$work/expected" "$work/out" || fail 'argument boundary changed'
printf 'error-like program text\n' > "$work/expected"
cmp "$work/expected" "$work/error" || fail 'deliberate exit invented diagnostic'
pass
case_name=runtime-success-stdin-and-no-replay
before=$(wc -l < "$work/lookups")
printf abc | "$panack" run --source-errors "$root/examples/async_console_input.panack" > "$work/out" 2> "$work/error"
contains "$work/out" 'Received 3 characters.'
test ! -s "$work/error" || fail 'successful run reported an error'
[ "$(wc -l < "$work/lookups")" = "$before" ] || fail 'success replayed'
pass
cat > "$work/await.panack" <<'PANACK'
import stdlib/console/async as console
async main(): Unit {
  written = await console.write_line("ready")
  read = await console.read(1)
  values: [Nat] = []
  value = values[0]
  ()
}
PANACK
case_name=runtime-streaming-await-and-signal
mkfifo "$work/input"
exec 7<> "$work/input"
"$panack" run --source-errors "$work/await.panack" < "$work/input" 7<&- > "$work/out" 2> "$work/error" & child=$!
tries=0
while ! grep -q ready "$work/out" && [ "$tries" -lt 200 ]; do sleep .05; tries=$((tries + 1)); done
contains "$work/out" ready
[ -z "$(find "$work/tmp" -type f ! -perm 0600 -print)" ] || fail "diagnostic files are not private"
# Seeing ready while stdin is blocked proves stdout is not buffered by the coordinator.
printf x >&7
status=0; wait "$child" || status=$?; child=
[ "$status" = 1 ] || fail 'await trap changed status'
contains "$work/error" 'expression: values[0]'
"$panack" run --source-errors "$work/await.panack" < "$work/input" 7<&- > "$work/out" 2> "$work/error" & child=$!
tries=0
while ! grep -q ready "$work/out" && [ "$tries" -lt 200 ]; do sleep .05; tries=$((tries + 1)); done
contains "$work/out" ready
kill -TERM "$child"
status=0; wait "$child" || status=$?; child=
exec 7>&-
[ "$status" = 143 ] || fail "signal status $status"
[ -z "$(ls -A "$work/tmp")" ] || fail 'signal leaked workspace'
test ! -s "$work/error" || fail 'signal invented a trap'
pass
case_name=runtime-report-descriptor-is-not-inherited
cc -std=c11 -Wall -Wextra -Werror tests/runtime_diagnostics_child.c -o "$work/child"
cat > "$work/process.panack" <<'PANACK'
import stdlib/process/legacy as process
import stdlib/host as host
import stdlib/path as paths
import stdlib/time as time
main(): Void {
  command <- paths.from_text(host.arguments()[0]) or problem { return host.exit(2) }
  output <- process.run(command, [], bytes(), paths.current(), [], time.seconds(5), 1024) or problem { return host.exit(3) }
  host.exit(output.exit_code)
}
PANACK
invoke 0 run --source-errors "$work/process.panack" -- "$work/child"
pass
case_name=runtime-project-dependency-and-saved-replay
mkdir -p "$work/project/src" "$work/library/src"
version=$(cat VERSION)
cat > "$work/library/panack.json" <<JSON
{"schema":1,"package":"diagnostic.library","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{"api":"api.panack"},"dependencies":{}}
JSON
printf 'pub pure pick(items: [Nat], index: Nat): Nat { items[index] }\n' > "$work/library/src/api.panack"
cat > "$work/project/panack.json" <<JSON
{"schema":1,"package":"diagnostic.app","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","entry":"main.panack","exports":{},"dependencies":{"lib":{"path":"../library"}}}
JSON
printf 'import lib/api::{pick}\nmain(): Void { print(pick([], 0)) }\n' > "$work/project/src/main.panack"
# A source run prepares an initially unlocked project through the usual route.
invoke 1 run --source-errors --project "$work/project/panack.json"
test -f "$work/project/panack.lock.json" || fail "source diagnostics skipped project preparation"
contains "$work/error" 'library/src/api.panack:pick'
contains "$work/error" 'expression: items[index]'
cp "$work/error" "$work/project-error"
invoke 0 compile --project "$work/project/panack.json" -o "$work/project.bc" --source-map "$work/project.pmap"
invoke 1 run --source-errors --project "$work/project/panack.json" "$work/project.bc" --source-map "$work/project.pmap"
cmp "$work/error" "$work/project-error" || fail 'project source/saved context differs'
printf '\n// source changed\n' >> "$work/library/src/api.panack"
invoke 1 run --source-errors --project "$work/project/panack.json" "$work/project.bc" --source-map "$work/project.pmap"
contains "$work/error" 'source context unavailable:'
pass
case_name=runtime-nested-artifact-is-never-parent-mapped
cat > "$work/nested-bytecode.panack" <<'PANACK'
import stdlib/host as host
import stdlib/filesystem/legacy as files
import stdlib/path as paths
main(): Void {
  file <- paths.from_text(host.arguments()[0]) or problem { return host.exit(2) }
  artifact <- files.read(file, 16777216) or problem { return host.exit(3) }
  host.run(artifact, [])
}
PANACK
invoke 1 run --source-errors "$work/nested-bytecode.panack" -- "$work/nested.bc"
contains "$work/error" 'failure belongs to a nested bytecode invocation'
absent "$work/error" 'frame: 0'
pass
case_name=runtime-deep-stack-truncation
cat > "$work/deep.panack" <<'PANACK'
pure recurse(depth: Nat): Nat {
  if depth > 0 { 1 + recurse(depth - 1) } else { values: [Nat] = []; values[0] }
}
main(): Void { print(recurse(40)) }
PANACK
invoke 1 run --source-errors "$work/deep.panack"
contains "$work/error" 'frame: 31'
contains "$work/error" 'call context truncated after 32 frames'
absent "$work/error" 'frame: 32'
pass
case_name=runtime-optional-metadata-does-not-change-success
printf 'main(): Void { print("once") }\n' > "$work/success.panack"
invoke 0 compile "$work/success.panack" -o "$work/success.bc"
invoke 0 run --source-errors "$work/success.bc" --source "$work/missing.panack" --source-map "$work/missing.pmap"
printf 'once\n' > "$work/expected"
cmp "$work/out" "$work/expected" || fail 'success executed more than once'
test ! -s "$work/error" || fail 'optional metadata failed success'
invoke 0 run --source-errors --project "$work/missing/panack.json" "$work/success.bc" --source-map "$work/missing.pmap"
cmp "$work/out" "$work/expected" || fail 'missing project prevented success'
test ! -s "$work/error" || fail 'optional project metadata failed success'
pass
case_name=runtime-unavailable-workspace-retains-ordinary-execution
TMPDIR="$work/missing/directory" "$panack" run --source-errors "$work/success.panack" > "$work/out" 2> "$work/error"
cmp "$work/out" "$work/expected" || fail 'optional workspace prevented success'
test ! -s "$work/error" || fail 'workspace fallback changed successful output'
pass
case_name=runtime-rejects-wrong-identity-and-malformed-coordinates
printf 'main(): Void { print("once"); values: [Nat] = []; value = values[0]; }\n' > "$work/once.panack"
for corruption in identity index large; do
  printf '%s\n' "$corruption" > "$work/corrupt"
  before=$(wc -l < "$work/executions" | tr -d ' ')
  invoke 1 run --source-errors "$work/once.panack"
  [ "$(wc -l < "$work/executions" | tr -d ' ')" = "$((before + 1))" ] || fail 'application reran'
  cmp "$work/out" "$work/expected" || fail 'application output changed'
  contains "$work/error" 'source context unavailable:'
  absent "$work/error" 'frame: 0'
done
rm "$work/corrupt"
pass
case_name=runtime-mapping-preparation-fallback
: > "$work/no-map"
invoke 0 run --source-errors "$work/success.panack"
cmp "$work/out" "$work/expected" || fail 'mapping preparation prevented success'
test ! -s "$work/error" || fail 'optional mapping preparation leaked error'
invoke 1 run --source-errors "$work/once.panack"
cmp "$work/out" "$work/expected" || fail 'mapping fallback reran application'
contains "$work/error" 'source context unavailable:'
rm "$work/no-map"
pass
case_name=runtime-preserves-native-signal-termination
"$work/child" --signal "$panack" run --source-errors "$work/await.panack"
[ -z "$(ls -A "$work/tmp")" ] || fail 'native signal leaked workspace'
pass
case_name=runtime-bounded-replay-preserves-the-original-trap
cc -O2 -std=c11 -Wall -Wextra -Werror -DPANACK_DIAGNOSTIC_REPLAY_SECONDS=1 src/packages/application_runner.c -o "$work/timeout-runner"
cp "$work/timeout-runner" "$work/tool/build/tools/application-runner"
: > "$work/hang"
invoke 1 run --source-errors "$work/once.panack"
contains "$work/error" 'error: VM trap: index is out of bounds'
contains "$work/error" 'source context unavailable:'
cmp "$work/out" "$work/expected" || fail 'timeout changed application output'
pass
case_name=runtime-optional-nonregular-map-does-not-block
rm "$work/hang"
mkfifo "$work/map-pipe"
invoke 1 run --source-errors "$work/nested.bc" --source "$root/tests/experiments/source_mapping/fixtures/nested.panack" --source-map "$work/map-pipe"
contains "$work/error" 'source context unavailable:'
pass
case_name=runtime-relocated-installed-layout
prefix=$work/installed
mkdir -p "$prefix/bin" "$prefix/libexec/panackelty" "$prefix/share/panackelty"
cp bin/panack "$prefix/bin/panack"
cp panack-vm "$prefix/libexec/panackelty/panack-vm"
cp build/tools/application-runner "$prefix/libexec/panackelty/application-runner"
cp "$compiler" "$prefix/share/panackelty/compiler-v10.bc"
cp build/tools/panack-packages.bc "$prefix/share/panackelty/panack-packages-v1.bc"
cp VERSION "$prefix/share/panackelty/VERSION"
cp -R src/stdlib "$prefix/share/panackelty/stdlib"
mv "$prefix" "$work/relocated"
status=0; "$work/relocated/bin/panack" run --source-errors "$work/once.panack" > "$work/out" 2> "$work/error" || status=$?
[ "$status" = 1 ] || fail 'installed diagnostic status changed'
contains "$work/error" 'runtime source context:'
contains "$work/error" 'expression: values[0]'
cmp "$work/out" "$work/expected" || fail 'installed output changed'
[ -z "$(ls -A "$work/tmp")" ] || fail 'installed workspace leaked'
pass
case_name=runtime-broken-diagnostic-output-preserves-exit-status
"$work/child" --closed-diagnostics "$work/relocated/bin/panack" run --source-errors "$work/once.panack" > "$work/out"
cmp "$work/out" "$work/expected" || fail 'closed diagnostic reader changed program output'
[ -z "$(ls -A "$work/tmp")" ] || fail 'closed diagnostic reader leaked workspace'
pass
