#!/bin/sh
# Failed fixture commands must retain their status and expose captured evidence.
set -eu
repository=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-crawl-diagnostics.XXXXXX")
cleanup() { rm -rf "$work"; }
trap cleanup 0
trap 'exit 1' HUP INT TERM
mkdir -p "$work/bin" "$work/checkout/build"
ln -s "$repository/tests" "$work/checkout/tests"
ln -s "$repository/examples" "$work/checkout/examples"
cat > "$work/bin/fixture-command" <<'SH'
#!/bin/sh
printf 'captured fixture evidence\n'
exit 17
SH
chmod +x "$work/bin/fixture-command"
for suite in crawl_acceptance crawl_lifetime; do
    status=0
    (cd "$work/checkout" && PANACK_BIN="$work/bin/fixture-command" sh "tests/$suite.sh") > "$work/out" 2> "$work/error" || status=$?
    [ "$status" = 17 ] || { cat "$work/error" >&2; echo 'fixture failure status lost' >&2; exit 1; }
    grep -F 'captured fixture evidence' "$work/error" >/dev/null
    case "$suite" in
        crawl_acceptance) grep -F 'phase=diagnostic-reports' "$work/error" >/dev/null ;;
        crawl_lifetime) grep -F 'phase=compile-server' "$work/error" >/dev/null ;;
    esac
done
echo 'Crawl harness failure phases, captured evidence and exit statuses passed.'
