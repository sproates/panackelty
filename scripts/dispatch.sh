#!/bin/sh
# Versioned dispatcher. Runtime and registry are selected from one generation.
set -eu
caller_umask=$(umask)
umask 077
root=$HOME/.local/opt/panackelty-installer
fail() { printf 'panack: %s\n' "$*" >&2; exit 1; }
[ -d "$root" ] && [ ! -L "$root" ] && [ -O "$root" ] || fail 'invalid managed installation'
# During pre-commit migration the old selection remains authoritative.
if [ ! -e "$root/active" ] && [ ! -L "$root/active" ]; then
    [ "$(cat "$root/.installer")" = panackelty-installer-v1 ] || fail 'incomplete manager activation; rerun the installer'
    [ -L "$root/current" ] || fail 'missing legacy runtime'
    case "$(readlink "$root/current")" in releases/*) ;; *) fail 'invalid legacy selection' ;; esac
    umask "$caller_umask"
    exec "$root/current/bin/panack" "$@"
fi
library=$(dirname "$0")/manager.sh
[ -f "$library" ] && [ ! -L "$library" ] && [ -O "$library" ] || fail 'missing owned manager'
. "$library"
manager_open || fail 'invalid committed generation; repair the managed installation'
# Application operations take the shared mutation lock or their own use lease.
# Cleanup owns the maintenance gate and does not acquire a self-blocking lease.
case "${1:-}" in
    install|update|uninstall|cleanup|list|info) umask "$caller_umask"; exec "$root/$manager_runtime/bin/panack" "$@" ;;
    check|compile|run|explain|disasm|coverage-*|inventory*|locate|--*|''|*/*|*.panack|*.bc) ;;
    *) umask "$caller_umask"; exec "$root/$manager_runtime/bin/panack" "$@" ;;
esac
store=$HOME/.local/share/panackelty/applications-v1
manager_owned_dir "$store" || fail 'invalid application storage'
manager_owned_dir "$store/leases" || fail 'invalid lease storage'
mkdir "$store/.use-lock" 2>/dev/null || fail 'application maintenance or launch registration is in progress'
gate=true; lease=
cleanup() {
    if "$gate"; then rmdir "$store/.use-lock" 2>/dev/null || :; fi
    if [ -n "$lease" ]; then rm -f "$lease/supervisor"; rmdir "$lease" 2>/dev/null || :; fi
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
# Refresh under the gate before leasing; cleanup cannot retire the selected files.
manager_open || fail 'invalid committed generation'
lease=$(mktemp -d "$store/leases/use.XXXXXXXX")
printf '%s\n%s\n%s\n' "$$" "$manager_runtime" "$manager_name" > "$lease/supervisor"
rmdir "$store/.use-lock"; gate=false
runtime=$root/$manager_runtime
use=$lease; lease=
umask "$caller_umask"
exec "$runtime/libexec/panackelty/application-runner" "$use" "$runtime/bin/panack" "$@"
