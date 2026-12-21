#!/bin/sh
# Installer executes this as root. Never read user profiles or registries here.
set -eu
umask 022
PATH=/usr/bin:/bin:/usr/sbin:/sbin
export PATH
fail() { printf 'Panackelty package: %s\n' "$*" >&2; exit 1; }
[ "${3:-/}" = / ] || fail 'install on the running system volume only'
[ "$(uname -m)" = arm64 ] || fail 'requires Apple silicon'
[ "$(sw_vers -productVersion | cut -d . -f 1)" -ge 15 ] || fail 'requires macOS 15 or newer'
root=/Library/Panackelty
for directory in /Library /usr/local /usr/local/bin /etc/paths.d "$root" "$root/payloads"; do
    [ ! -L "$directory" ] || fail "refusing symlink: $directory"
    if [ -e "$directory" ]; then
        [ -d "$directory" ] && [ "$(stat -f %u "$directory")" = 0 ] || fail "unowned directory: $directory"
        mode=$(stat -f %Lp "$directory")
        [ $((0$mode & 0022)) -eq 0 ] || fail "writable system directory: $directory"
    fi
done
if [ -e "$root" ]; then
    [ -f "$root/.installer" ] && [ ! -L "$root/.installer" ] && [ "$(cat "$root/.installer")" = panackelty-system-v1 ] || fail 'unrecognised system installation'
fi
if [ -e "$root/payloads/@SLOT@" ] || [ -L "$root/payloads/@SLOT@" ]; then
    installed=$root/payloads/@SLOT@
    [ -d "$installed" ] && [ ! -L "$installed" ] || fail 'unsafe existing payload destination'
    [ -z "$(find "$installed" ! -type f ! -type d -print)" ] || fail 'unsafe existing payload contents'
    # A same-identity reinstall must not overwrite modified immutable files.
    actual=$(cat "$installed/runtime.tar.gz" "$installed/install.sh" "$installed/bootstrap" "$installed/uninstall" | shasum -a 256)
    actual=${actual%% *}
    [ "$actual" = '@IDENTITY@' ] || fail 'existing payload was modified; preserve it for inspection'
fi
if [ -e /usr/local/bin/panack ] || [ -L /usr/local/bin/panack ]; then
    [ -L /usr/local/bin/panack ] && [ "$(readlink /usr/local/bin/panack)" = "$root/current/bootstrap" ] || fail 'unrelated /usr/local/bin/panack'
fi
if [ -e /etc/paths.d/panackelty ] || [ -L /etc/paths.d/panackelty ]; then
    [ -f /etc/paths.d/panackelty ] && [ ! -L /etc/paths.d/panackelty ] && [ "$(cat /etc/paths.d/panackelty)" = /usr/local/bin ] || fail 'unrelated PATH registration'
fi
if [ -e "$root/current" ] || [ -L "$root/current" ]; then
    [ -L "$root/current" ] || fail 'unrelated current selection'
    case "$(readlink "$root/current")" in payloads/*) ;; *) fail 'unrelated current selection' ;; esac
    case "$(cat "$root/current/protocol")" in 1|2|3) ;; *) fail 'package downgrade would lose bootstrap compatibility' ;; esac
fi
mkdir -p "$root/payloads"
chmod 755 "$root" "$root/payloads"
if [ ! -f "$root/.installer" ]; then printf '%s\n' panackelty-system-v1 > "$root/.installer"; fi
chmod 644 "$root/.installer"
mkdir "$root/.mutation" 2>/dev/null || fail 'system installation is locked; see interruption recovery'
# Installer may not run postinstall after failure. Leave the lock for explicit
# recovery rather than allowing another mutation over a partial transaction.
printf '%s\n' '@SLOT@' > "$root/.mutation/slot"
