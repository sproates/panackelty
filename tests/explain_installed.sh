#!/bin/sh
set -eu
root=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-explain-installed.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
prefix="$work/release with spaces"
mkdir -p "$prefix/bin" "$prefix/share/panackelty" "$prefix/libexec/panackelty" "$work/cache"
chmod 700 "$work/cache"
cp bin/panack "$prefix/bin/panack"
cp VERSION "$prefix/share/panackelty/VERSION"
cp bootstrap/compiler-v10.bc "$prefix/share/panackelty/compiler-v10.bc"
cp build/explain/explorer.bc "$prefix/share/panackelty/panack-explain.bc"
cp panack-vm "$prefix/libexec/panackelty/panack-vm"
cp build/explain/terminal "$prefix/libexec/panackelty/panack-terminal"
cp -R src/stdlib "$prefix/share/panackelty/stdlib"
ln -s "$prefix" "$work/current"
(unset PANACKELTY_BOOTSTRAP_ROOT; PANACK_BIN="$work/current/bin/panack" PANACKELTY_EXPLAIN_CACHE_DIR="$work/cache" expect tools/explain/test.exp)
for pass in 1 2; do
 PANACKELTY_EXPLAIN_CACHE_TRACE=1 PANACKELTY_BOOTSTRAP_ROOT="$root" PANACKELTY_EXPLAIN_CACHE_DIR="$work/cache" expect tests/explain_cache_terminal.exp "$work/current/bin/panack" tools/explain/samples/capture.panack greeting "$work/replay-$pass.log"
done
grep -q 'explain cache: hit' "$work/replay-2.log"
# Inspect launcher permissions with a terminal shim; model/data tests use the VM.
cat > "$prefix/libexec/panackelty/panack-terminal" <<'SH'
#!/bin/sh
printf '%s\n' "${PANACKELTY_EXPLAIN_CACHE_DIR:-}" "${PANACKELTY_EXPLORER_PATH:-}" "${PANACKELTY_STDLIB_PATH:-}"
printf '%s\n' "$@"
SH
chmod +x "$prefix/libexec/panackelty/panack-terminal"
PANACKELTY_EXPLAIN_CACHE_DIR="$work/cache" "$work/current/bin/panack" explain --interactive ignored.panack --function main > "$work/actual"
test "$(head -1 "$work/actual")" = "$work/cache"
! grep -q '/current/' "$work/actual"
chmod 777 "$work/cache"
PANACKELTY_EXPLAIN_CACHE_DIR="$work/cache" "$work/current/bin/panack" explain --interactive ignored.panack --function main > "$work/actual"
test -z "$(head -1 "$work/actual")"
chmod 700 "$work/cache"
ln -s "$work/cache" "$work/cache-link"
PANACKELTY_EXPLAIN_CACHE_DIR="$work/cache-link" "$work/current/bin/panack" explain --interactive ignored.panack --function main > "$work/actual"
test -z "$(head -1 "$work/actual")"
printf 'PASS installed PTY, physical bundle paths and cache-directory permissions\n'
