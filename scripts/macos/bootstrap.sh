#!/bin/sh
# Executed as the caller, never by Installer's privileged scripts.
set -eu
caller_path=${PATH-}
caller_path_set=${PATH+x}
PATH=/usr/bin:/bin:/usr/sbin:/sbin
export PATH
fail() { printf 'panack: %s\n' "$*" >&2; exit 1; }
[ "$(id -u)" != 0 ] || fail 'run panack as your own user, without sudo'
case "${HOME:-}" in /*) ;; *) fail 'HOME must be absolute' ;; esac
prefix=$HOME/.local/opt/panackelty-installer
if [ -e "$prefix" ] || [ -L "$prefix" ]; then
    [ -d "$prefix" ] && [ ! -L "$prefix" ] && [ -O "$prefix" ] || fail 'unowned user installation'
    [ -f "$prefix/.installer" ] && [ ! -L "$prefix/.installer" ] || fail 'unsupported user installation; use its matching installer'
    case "$(cat "$prefix/.installer")" in panackelty-installer-v1|panackelty-installer-v2|panackelty-installer-v3) ;; *) fail 'unsupported user installation; use its matching installer' ;; esac
fi
if [ -d "$prefix/bootstrap-v3" ]; then
    if [ "$caller_path_set" = x ]; then PATH=$caller_path; export PATH; else unset PATH; fi
    exec "$prefix/bootstrap-v3/dispatcher" "$@"
fi
if [ -e "$prefix/active" ] || [ -L "$prefix/active" ]; then
    [ -f "$prefix/bootstrap/dispatcher" ] && [ ! -L "$prefix/bootstrap/dispatcher" ] && [ -O "$prefix/bootstrap/dispatcher" ] || fail 'missing managed dispatcher'
    if [ "$caller_path_set" = x ]; then PATH=$caller_path; export PATH; else unset PATH; fi
    exec "$prefix/bootstrap/dispatcher" "$@"
fi
if [ ! -L "$prefix/current" ]; then
    # Resolve current once. The immutable identity cannot change beneath the copy.
    payload=$(CDPATH= cd /Library/Panackelty/current && pwd -P) || fail 'system package missing; reinstall Panackelty'
    version=$(cat "$payload/version")
    digest=$(cat "$payload/archive.sha256")
    if ! sh "$payload/install.sh" --version "$version" --archive "$payload/runtime.tar.gz" --sha256 "$digest" --bin-dir /usr/local/bin --no-configure-path >&2; then
        fail 'user preparation failed; retry after package installation finishes, or reinstall the macOS package'
    fi
fi
if [ -d "$prefix/bootstrap-v3" ]; then
    if [ "$caller_path_set" = x ]; then PATH=$caller_path; export PATH; else unset PATH; fi
    exec "$prefix/bootstrap-v3/dispatcher" "$@"
fi
if [ -e "$prefix/active" ] || [ -L "$prefix/active" ]; then
    if [ "$caller_path_set" = x ]; then PATH=$caller_path; export PATH; else unset PATH; fi
    exec "$prefix/bootstrap/dispatcher" "$@"
fi
[ "$(cat "$prefix/.installer")" = panackelty-installer-v1 ] || fail 'unsupported installation protocol'
case "$(readlink "$prefix/current")" in releases/*) ;; *) fail 'invalid user release selection' ;; esac
if [ "$caller_path_set" = x ]; then PATH=$caller_path; export PATH; else unset PATH; fi
exec "$prefix/current/bin/panack" "$@"
