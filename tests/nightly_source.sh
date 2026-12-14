#!/bin/sh
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fail() { echo "FAIL nightly source: $*" >&2; exit 1; }
script=$root/scripts/nightly_source.sh
git init -q "$work/source"
cd "$work/source"
git -c user.name=Fixture -c user.email=fixture@example.invalid commit --allow-empty -qm first
pinned=$(git rev-parse HEAD)
git branch selected
# The selected branch moves after the one-time resolution.
git checkout -q selected
git -c user.name=Fixture -c user.email=fixture@example.invalid commit --allow-empty -qm second
if sh "$script" verify "$pinned" > "$work/out" 2>&1; then fail 'accepted moved branch'; fi
git checkout -q --detach "$pinned"
[ "$(sh "$script" verify "$pinned")" = "sha=$pinned" ] || fail 'pinned source rejected'
for invalid in '' abc 000000000000000000000000000000000000000x; do
    if sh "$script" verify "$invalid" > "$work/out" 2>&1; then fail 'accepted invalid revision'; fi
    if sh "$script" aggregate "$invalid" success success success > "$work/out" 2>&1; then fail 'accepted missing source evidence'; fi
done
sh "$script" aggregate "$pinned" success success success > "$work/out"
for result in failure cancelled skipped ''; do
    for position in 1 2 3; do
        a=success b=success c=success
        case "$position" in 1) a=$result ;; 2) b=$result ;; 3) c=$result ;; esac
        if sh "$script" aggregate "$pinned" "$a" "$b" "$c" > "$work/out" 2>&1; then
            fail 'accepted incomplete matrix evidence'
        fi
    done
done
echo 'Nightly immutable-source, branch-movement and failure-evidence contracts passed.'

# Exercise the isolated wrapper's failure reporting without rebuilding a compiler.
mkdir "$work/bin"
mkdir tests
cp "$root/tests/profile_command.sh" tests/
unset VALIDATION_PROFILE_FILE
cat > "$work/bin/make" <<'STUB'
#!/bin/sh
[ "$1" != clean ] || exit 0
[ "$1" = ci-runtime ] || exit 98
printf 'process-launch pid=1 child=2 stage=execve errno=1\n' > "$PANACK_PROCESS_LAUNCH_TRACE"
exit "$LAUNCH_WRAPPER_STATUS"
STUB
chmod +x "$work/bin/make"
for status in 0 23; do
    actual=0
    PATH="$work/bin:$PATH" LAUNCH_WRAPPER_STATUS=$status sh "$root/tests/without_interpreter.sh" runtime > "$work/out" 2> "$work/err" || actual=$?
    [ "$actual" = "$status" ] || fail 'wrapper changed validation status'
    if [ "$status" = 0 ]; then
        [ ! -s "$work/err" ] || fail 'successful wrapper printed expected failures'
    else
        grep -q 'stage=execve errno=1' "$work/err" || fail 'wrapper lost failed launch stage'
    fi
done
echo 'Isolated validation preserves failure status and launch diagnostics.'
