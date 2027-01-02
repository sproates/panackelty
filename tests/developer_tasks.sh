#!/bin/sh
set -eu
make native package-tool
root=$(pwd -P)
work=$(mktemp -d "$root/build/developer-tasks.XXXXXX")
phase=setup
cleanup() {
  code=$?
  if [ "$code" != 0 ]; then
    printf 'Developer tasks failed: %s\n' "$phase" >&2
    for file in "$work"/*.log "$work"/*.err "$work"/*.out; do [ ! -f "$file" ] || { printf '%s\n' "$file" >&2; tail -12 "$file" >&2; }; done
  fi
  rm -r "$work"
  return "$code"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_COMPILE_CACHE_DIR="$root/build/developer-task-cache"
project="$root/examples/tools/developer_tools/panack.json"
panack="$root/bin/panack"
vm="$root/panack-vm"
phase=compile
"$panack" compile --project "$project" -o "$work/tools.bc" > "$work/compile.log" 2>&1
mkdir "$work/config-check"
cp examples/tools/developer_tools/src/task_config.panack "$work/config-check/task_config.panack"
cp tests/fixtures/developer_tasks_config.panack "$work/config-check/main.panack"
"$panack" compile "$work/config-check/main.panack" -o "$work/config.bc" >> "$work/compile.log" 2>&1
"$panack" compile tests/fixtures/developer_tasks_write.panack -o "$work/write.bc" >> "$work/compile.log" 2>&1
for artifact in tools config write; do "$vm" check "$work/$artifact.bc" > /dev/null; done
"$panack" run "$work/config-check/main.panack" > "$work/config-source.out"
"$panack" run "$work/config.bc" > "$work/config-saved.out"
cmp "$work/config-source.out" "$work/config-saved.out"
tail -1 "$work/config-saved.out"
fixture="$work/project with spaces"
mkdir -p "$fixture/input/sub" "$fixture/input/generated" "$fixture/output" "$fixture/sub folder" "$work/elsewhere"
index=0
while [ "$index" -lt 19 ]; do printf 'hello\n' > "$fixture/input/file-$index.txt"; index=$((index+1)); done
printf 'world\n' > "$fixture/input/sub/λ note.txt"
printf ignored > "$fixture/input/generated/ignored.txt"
ln -s ../file-0.txt "$fixture/input/sub/link.txt"
cat > "$fixture/verify.sh" <<'SH'
set -eu
for path in input/*.txt; do
  name=${path#input/}
  /usr/bin/tr a-z A-Z < "$path" > expected
  /usr/bin/cmp expected "output/$name.out"
done
/usr/bin/tr a-z A-Z < 'input/sub/λ note.txt' > expected
/usr/bin/cmp expected 'output/sub/λ note.txt.out'
test ! -e output/generated/ignored.txt.out
test ! -e output/sub/link.txt.out
/bin/rm expected
printf 'verified 20 files\n'
SH
cat > "$fixture/sub folder/relative-child" <<'SH'
#!/bin/sh
set -eu
test "${PARENT_SECRET-unset}" = unset
test "$MESSAGE" = chosen
test "${EMPTY-notset}" = ''
/bin/cat
printf '|%s|%s\n' "$1" "$MESSAGE"
printf 'child diagnostic' >&2
SH
chmod +x "$fixture/sub folder/relative-child"
printf 'printf first > first.marker\nprintf "first output\\n"\n' > "$fixture/first.sh"
printf 'printf never > never.marker\n' > "$fixture/never.sh"
printf 'printf "failed output\\n"\nprintf "child failed\\n" >&2\nexit 7\n' > "$fixture/failed.sh"
printf 'echo $$ > child.pid\nexec /bin/sleep 30\n' > "$fixture/timeout.sh"
printf 'kill -TERM $$\n' > "$fixture/signal.sh"
printf "printf '\\\\377'\n" > "$fixture/invalid-text.sh"
cat > "$fixture/large.sh" <<'SH'
/usr/bin/awk 'BEGIN { for(i=0;i<65537;i++) printf "x" }'
SH
write_config() { "$vm" run "$work/write.bc" "$fixture/tasks.json" "$vm" "$work/tools.bc" "$1"; }
invoke() {
  if [ "$mode" = source ]; then "$panack" run --project "$project" "$@"
  else "$panack" run "$work/tools.bc" "$@"; fi
}
expect() {
  wanted=$1; shift; code=0
  (cd "$work/elsewhere"; invoke "$@") > "$work/result.out" 2> "$work/result.err" || code=$?
  test "$code" = "$wanted"
}
for mode in source saved; do
  phase="$mode-build"
  write_config build
  expect 0 tasks "$fixture/tasks.json"
  printf 'build\n' > "$work/list.expected"
  cmp "$work/list.expected" "$work/result.out"
  test ! -s "$work/result.err"
  expect 0 task "$fixture/tasks.json" build
  grep -qx 'built 20 file(s)' "$work/result.out"
  grep -qx 'verified 20 files' "$work/result.out"
  cp "$work/result.out" "$work/build-$mode.out"
  expect 0 task "$fixture/tasks.json" build
  cmp "$work/build-$mode.out" "$work/result.out"
  printf 'changed\n' > "$fixture/input/file-0.txt"
  expect 0 task "$fixture/tasks.json" build
  printf 'CHANGED\n' > "$work/changed.expected"
  cmp "$work/changed.expected" "$fixture/output/file-0.txt.out"
  printf 'hello\n' > "$fixture/input/file-0.txt"
  phase="$mode-literal-and-invalid"
  write_config literal
  export PARENT_SECRET=not-inherited
  expect 0 task "$fixture/tasks.json" literal
  unset PARENT_SECRET
  printf 'input λ|literal $(touch should-not-exist)|chosen\n' > "$work/literal.expected"
  cmp "$work/literal.expected" "$work/result.out"
  grep -qx 'child diagnostic' "$work/result.err"
  test ! -e "$fixture/sub folder/should-not-exist"
  expect 2 task "$fixture/tasks.json" unknown
  test ! -s "$work/result.out"
  write_config invalid-unselected
  expect 2 task "$fixture/tasks.json" test
  test ! -e "$fixture/first.marker"
  test ! -s "$work/result.out"
  expect 2 tasks "$fixture/tasks.json"
  printf 'Developer task %s workflows passed\n' "$mode"
done
cmp "$work/build-source.out" "$work/build-saved.out"
# The omitted default must allow work beyond the former five-second ceiling.
cat > "$fixture/delay.json" <<'JSON'
{"schema":1,"tasks":[{"name":"delay","steps":[{"name":"wait","executable":"/bin/sleep","arguments":["6"]}]}]}
JSON
mode=saved
phase=default-timeout
expect 0 task "$fixture/delay.json" delay
grep -qx 'task delay: complete' "$work/result.err"
# A task default applies at execution, and a step can override it.
cat > "$fixture/override.json" <<'JSON'
{"schema":1,"tasks":[{"name":"override","timeout_seconds":1,"steps":[{"name":"wait","executable":"/bin/sleep","arguments":["2"],"timeout_seconds":10}]}]}
JSON
expect 0 task "$fixture/override.json" override
cat > "$fixture/inherited.json" <<'JSON'
{"schema":1,"tasks":[{"name":"inherited","timeout_seconds":1,"steps":[{"name":"wait","executable":"/bin/sh","arguments":["timeout.sh"]},{"name":"never","executable":"/bin/sh","arguments":["never.sh"]}]}]}
JSON
for mode in source saved; do
  phase="$mode-inherited-timeout"
  expect 1 task "$fixture/inherited.json" inherited
  grep -q 'inherited/wait:.*did not complete' "$work/result.err"
  ! kill -0 "$(cat "$fixture/child.pid")" 2>/dev/null
  test ! -e "$fixture/never.marker"
done
mode=saved
phase=failures
for kind in failed timeout signal invalid-text large missing; do
  write_config "$kind"
  expect 1 task "$fixture/tasks.json" test
  test -f "$fixture/first.marker"
  grep -qx 'first output' "$work/result.out"
  test ! -e "$fixture/never.marker"
  grep -F 'test/problem:' "$work/result.err" > /dev/null
  case "$kind" in
    failed) grep -q 'process exited 7' "$work/result.err"; grep -qx 'failed output' "$work/result.out" ;;
    timeout) grep -q 'did not complete' "$work/result.err"; ! kill -0 "$(cat "$fixture/child.pid")" 2>/dev/null ;;
    signal) grep -q 'terminated by signal' "$work/result.err" ;;
    invalid-text) grep -q 'not UTF-8' "$work/result.err" ;;
    large) grep -q 'exceeded' "$work/result.err" ;;
    missing) grep -q 'could not start' "$work/result.err" ;;
  esac
  rm "$fixture/first.marker"
done
phase=config-input-failures
expect 2 task "$fixture/absent.json" test
test ! -s "$work/result.out"
printf '\377' > "$fixture/invalid.json"
expect 2 tasks "$fixture/invalid.json"
grep -q 'must be UTF-8' "$work/result.err"
printf '%65537s' '' > "$fixture/large.json"
expect 2 tasks "$fixture/large.json"
test ! -s "$work/result.out"
expect 2 task "$fixture/tasks.json"
expect 2 tasks "$fixture/tasks.json" extra
test ! -s "$work/result.out"
grep -q '^Usage:' "$work/result.err"
# Relative CONFIG is resolved from the caller, then directories from that file.
write_config literal
expect 0 task '../project with spaces/tasks.json' literal
cmp "$work/literal.expected" "$work/result.out"
phase=installed-relocated
(cd examples/tools/developer_tools; "$panack" pack --output "$work/tools.tar.gz") > "$work/pack.log" 2>&1
mkdir "$work/relocated" "$work/application-home"
tar -xzf "$work/tools.tar.gz" -C "$work/relocated"
test -f "$work/relocated/tasks.example.json"
env HOME="$work/application-home" "$panack" install --path "$work/relocated" --offline > "$work/install.log" 2>&1
mv "$work/relocated" "$work/moved-source"
write_config literal
(cd "$work/elsewhere"; env HOME="$work/application-home" "$panack" dev-tools task "$fixture/tasks.json" literal) > "$work/installed.out" 2> "$work/installed.err"
cmp "$work/literal.expected" "$work/installed.out"
# The shipped example is runnable after packing and source relocation too.
env HOME="$work/application-home" "$panack" dev-tools tasks "$work/moved-source/tasks.example.json" > "$work/example-list.out"
printf 'inspect\nmessage\n' > "$work/example-list.expected"
cmp "$work/example-list.expected" "$work/example-list.out"
env HOME="$work/application-home" "$panack" dev-tools task "$work/moved-source/tasks.example.json" message > "$work/example-message.out" 2> "$work/example-message.err"
printf 'HELLO FROM A CONFIGURED TASK\n' > "$work/example-message.expected"
cmp "$work/example-message.expected" "$work/example-message.out"
# Exercise the documented workflow unchanged against a copy of the real ledger.
# Preserve its relative launcher layout; no outputs enter the author checkout.
phase=ledger-project-workflow
mkdir -p "$work/review/bin" "$work/review/examples/tools"
ln -s "$panack" "$work/review/bin/panack"
cp -R examples/tools/ledger "$work/review/examples/tools/ledger"
ledger="$work/review/examples/tools/ledger"
expect 0 task "$ledger/tasks.json" package
grep -qx 'Result: reconciled' "$work/result.out"
grep -qx 'Calculated closing: 89.95' "$work/result.out"
test -s "$ledger/build/ledger.bc"
test -s "$ledger/build/ledger.tar.gz"
mkdir "$work/ledger-unpacked"
tar -xzf "$ledger/build/ledger.tar.gz" -C "$work/ledger-unpacked"
cmp "$ledger/src/main.panack" "$work/ledger-unpacked/src/main.panack"
cmp "$ledger/balanced.json" "$work/ledger-unpacked/balanced.json"
# Invalid real project source must stop the workflow before compile/sample/pack.
phase=ledger-project-failure
rm "$ledger/build/ledger.bc" "$ledger/build/ledger.tar.gz"
printf '\nthis is not valid Panackelty\n' >> "$ledger/src/main.panack"
expect 1 task "$ledger/tasks.json" package
grep -q 'package/check: process exited' "$work/result.err"
test ! -e "$ledger/build/ledger.bc"
test ! -e "$ledger/build/ledger.tar.gz"
! grep -q 'task package/compile' "$work/result.err"
printf 'Developer tasks: configuration, ordered builds, failures and installed relocation passed.\n'
