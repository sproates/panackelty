#!/bin/sh
# Failed fixture commands must retain their status and expose captured evidence.
set -eu
root=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-crawl-diagnostics.XXXXXX")
cleanup() {
    if [ -f "$work/created" ]; then
        while IFS= read -r directory; do
            case "$directory" in "$root"/build/crawl-lifetime.*|"$root"/build/crawl-acceptance.*) rm -rf "$directory" ;; esac
        done < "$work/created"
    fi
    rm -rf "$work"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
mkdir "$work/bin"
REAL_MKTEMP=$(command -v mktemp); CREATED_RECORD=$work/created
export REAL_MKTEMP CREATED_RECORD
cat > "$work/bin/mktemp" <<'SH'
#!/bin/sh
directory=$("$REAL_MKTEMP" "$@") || exit $?
printf '%s\n' "$directory" >> "$CREATED_RECORD"
printf '%s\n' "$directory"
SH
cat > "$work/bin/fixture-command" <<'SH'
#!/bin/sh
printf 'captured fixture evidence\n'
exit 17
SH
chmod +x "$work/bin/mktemp" "$work/bin/fixture-command"
for suite in crawl_acceptance crawl_lifetime; do
    status=0
    PATH="$work/bin:$PATH" PANACK_BIN="$work/bin/fixture-command" sh "tests/$suite.sh" > "$work/out" 2> "$work/error" || status=$?
    [ "$status" = 17 ] || { cat "$work/error" >&2; echo 'fixture failure status lost' >&2; exit 1; }
    grep -F 'captured fixture evidence' "$work/error" >/dev/null
    case "$suite" in
        crawl_acceptance) grep -F 'phase=diagnostic-reports' "$work/error" >/dev/null ;;
        crawl_lifetime) grep -F 'phase=compile-server' "$work/error" >/dev/null ;;
    esac
done
echo 'Crawl harness failure phases, captured evidence and exit statuses passed.'
