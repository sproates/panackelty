#!/bin/sh
# Explicit system-only removal; user runtimes and applications are preserved.
set -eu
PATH=/usr/bin:/bin:/usr/sbin:/sbin
export PATH
[ "$(id -u)" = 0 ] && [ "${1:-}" = --system-only ] || { echo 'Usage: sudo /Library/Panackelty/current/uninstall --system-only' >&2; exit 1; }
root=/Library/Panackelty
[ -d "$root" ] && [ ! -L "$root" ] && [ -f "$root/.installer" ] && [ ! -L "$root/.installer" ] && [ "$(cat "$root/.installer")" = panackelty-system-v1 ] || exit 1
mkdir "$root/.mutation" || { echo 'System installation locked; see interruption recovery.' >&2; exit 1; }
trap 'rmdir "$root/.mutation" 2>/dev/null || :' 0
if [ -L /usr/local/bin/panack ] && [ "$(readlink /usr/local/bin/panack)" = "$root/current/bootstrap" ]; then rm /usr/local/bin/panack; fi
if [ -f /etc/paths.d/panackelty ] && [ ! -L /etc/paths.d/panackelty ] && [ "$(cat /etc/paths.d/panackelty)" = /usr/local/bin ]; then rm /etc/paths.d/panackelty; fi
# Retain immutable payloads for explicit administrator maintenance. This also
# allows already-started first-use copies to finish without forced deletion.
[ ! -L "$root/current" ] || rm "$root/current"
printf '%s\n' 'System command removed. User toolchains and system payloads are retained.' 'Reinstall the package to restore the command. No user data has been removed.'
