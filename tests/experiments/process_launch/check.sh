#!/bin/sh
set -eu
probe=$1
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-launch-trace.XXXXXX")
trap 'rm -rf "$work"' 0
fail() { echo "FAIL launch trace: $*" >&2; exit 1; }
PANACK_PROCESS_LAUNCH_TRACE=$work/trace
export PANACK_PROCESS_LAUNCH_TRACE
"$probe" /usr/bin/true 3 > "$work/out"
[ ! -e "$work/trace" ] || fail 'successful launch wrote a trace'
"$probe" /usr/bin/true 3 group-race > "$work/out"
grep -q 'summary launches=3 failures=0' "$work/out" || fail 'group setup ordering failed'
[ ! -e "$work/trace" ] || fail 'ordered group setup wrote a failure trace'
"$probe" /usr/bin/true 3 inherited-gate > "$work/out"
grep -q 'summary launches=3 failures=0' "$work/out" || fail 'inherited gate writer blocked launch'
for mode in group-absent group-error-after-assignment; do
    rm -f "$work/trace"
    if "$probe" /usr/bin/true 1 "$mode" > "$work/out"; then fail "accepted $mode"; fi
    grep -q 'exec_attempts=0$' "$work/out" || fail "executed before valid group setup: $mode"
    grep -q 'code=launch_failed' "$work/out" || fail "lost launch error: $mode"
    if [ "$mode" = group-absent ]; then
        grep -q 'stage=group-ready errno=1$' "$work/trace" || fail 'missing child group verification'
    else
        grep -q 'stage=setpgid errno=5$' "$work/trace" || fail 'ignored genuine setup error'
    fi
done
for mode in cancel timeout; do
    if "$probe" /usr/bin/true 1 "group-$mode" > "$work/out"; then fail "ignored group $mode"; fi
    grep -q 'exec_attempts=0$' "$work/out" || fail "executed after group $mode"
    expected=$mode
    if [ "$mode" = cancel ]; then expected=cancelled; fi
    grep -q "code=$expected" "$work/out" || fail "lost group $mode outcome"
done
for stage in setpgid chdir stdin stdout stderr execve; do
    rm -f "$work/trace"
    if "$probe" /usr/bin/true 1 "$stage" > "$work/out" 2> "$work/error"; then
        fail "accepted injected $stage failure"
    fi
    [ ! -s "$work/error" ] || fail 'diagnostics contaminated stderr'
    grep -q "stage=$stage errno=5$" "$work/trace" || fail "lost stage or errno for $stage"
    [ "$(wc -l < "$work/trace")" -eq 1 ] || fail 'duplicate trace'
    grep -Eq 'child_pgid=[0-9]+ child_sid=[0-9]+ parent_group_errno=[0-9]+ stage=' "$work/trace" || fail 'missing group/session snapshot'
    grep -q 'code=launch_failed' "$work/out" || fail 'changed public error code'
    if [ "$stage" != execve ]; then
        grep -q 'exec_attempts=0$' "$work/out" || fail 'executed after setup failure'
    fi
done
rm "$work/trace"
if "$probe" "$work/private-executable-name" 1 > "$work/out"; then fail 'accepted missing executable'; fi
grep -q 'stage=execve errno=2$' "$work/trace" || fail 'missing executable stage'
if grep -q 'private-executable-name\|--version' "$work/trace"; then fail 'trace leaked arguments'; fi
PANACK_PROCESS_LAUNCH_TRACE=$work/absent/trace
export PANACK_PROCESS_LAUNCH_TRACE
if "$probe" /usr/bin/true 1 execve > "$work/out" 2> "$work/error"; then fail 'trace failure hid launch failure'; fi
grep -q 'code=launch_failed' "$work/out" || fail 'trace failure changed error'
[ ! -s "$work/error" ] || fail 'trace failure wrote stderr'
ln -s "$work/trace" "$work/link"
cp "$work/trace" "$work/before"
PANACK_PROCESS_LAUNCH_TRACE=$work/link
export PANACK_PROCESS_LAUNCH_TRACE
if "$probe" /usr/bin/true 1 execve > "$work/out"; then fail 'accepted failed launch with symlink trace'; fi
cmp "$work/trace" "$work/before" || fail 'followed trace symlink'
mkfifo "$work/fifo"
PANACK_PROCESS_LAUNCH_TRACE=$work/fifo
export PANACK_PROCESS_LAUNCH_TRACE
if "$probe" /usr/bin/true 1 execve > "$work/out"; then fail 'accepted failed launch with FIFO trace'; fi
unset PANACK_PROCESS_LAUNCH_TRACE
"$probe" /usr/bin/true 1 > "$work/out"
echo 'Process launch stage, errno, privacy and diagnostic-failure contracts passed.'
