#!/bin/sh
# Exercise the actual launcher under each available shell, without rebuilding.
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-project-stdin.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -p "$work/bin" "$work/bootstrap" "$work/src/stdlib" "$work/build/tools"
cp bin/panack "$work/bin/panack"
cp build/tools/application-runner "$work/build/tools/application-runner"
touch "$work/bootstrap/compiler-v10.bc" "$work/build/tools/panack-packages.bc"
printf 'test\n' > "$work/VERSION"
cat > "$work/panack-vm" <<'VM'
#!/bin/sh
set -eu
if [ "${PROJECT_STDIN_LIFETIME:-}" = yes ]; then
  # Preparation and compilation must retain the supervisor's independent FD9.
  "$PROJECT_STDIN_RUNNER" --lock-lease "$PROJECT_STDIN_LEASE" || { echo 'lifetime descriptor lost or overwritten' >&2; exit 1; }
fi
case "$2" in
  */panack-packages.bc)
    [ "${PROJECT_STDIN_CASE:-}" != prepare-failure ] || exit 17
    printf 'resolved\n'
    exit 0 ;;
esac
[ "${PROJECT_STDIN_CASE:-}" != compiler-failure ] || exit 23
if [ "${PROJECT_STDIN_CASE:-}" = closed ]; then
  if (: 9<&0) 2>/dev/null; then echo 'closed stdin was reopened' >&2; exit 1; fi
  exit 0
fi
cat
VM
chmod +x "$work/panack-vm"
printf 'first line\nsecond line\000\377\n' > "$work/input"
mkdir "$work/lease"
printf 'panack-invocation-v1\n123\n' > "$work/lease/supervisor"
PROJECT_STDIN_LEASE=$work/lease; PROJECT_STDIN_RUNNER=$work/build/tools/application-runner
export PROJECT_STDIN_LEASE PROJECT_STDIN_RUNNER
for interpreter in sh bash dash; do
  command -v "$interpreter" >/dev/null 2>&1 || continue
  for cache in '' "$work/cache"; do
    export PANACKELTY_COMPILE_CACHE_DIR=$cache
    "$interpreter" "$work/bin/panack" run --project "$work/panack.json" < "$work/input" > "$work/out"
    cmp "$work/input" "$work/out"
    PROJECT_STDIN_LIFETIME=yes "$interpreter" "$work/bin/panack" run --project "$work/panack.json" 9<> "$work/lease/supervisor" < "$work/input" > "$work/out"
    cmp "$work/input" "$work/out"
    cat "$work/input" | "$interpreter" "$work/bin/panack" run --project "$work/panack.json" > "$work/out"
    cmp "$work/input" "$work/out"
    "$interpreter" "$work/bin/panack" run --project "$work/panack.json" < /dev/null > "$work/out"
    test ! -s "$work/out"
    PROJECT_STDIN_CASE=closed "$interpreter" "$work/bin/panack" run --project "$work/panack.json" <&-
    for failure in prepare-failure compiler-failure; do
      result=0
      PROJECT_STDIN_CASE=$failure "$interpreter" "$work/bin/panack" run --project "$work/panack.json" < "$work/input" > "$work/out" || result=$?
      case "$failure" in prepare-failure) expected=17 ;; *) expected=23 ;; esac
      [ "$result" = "$expected" ] || { echo 'project failure status lost' >&2; exit 1; }
    done
  done
done
echo 'Project launcher stdin: file, pipe, EOF, closed descriptor, cache and failure controls passed.'
