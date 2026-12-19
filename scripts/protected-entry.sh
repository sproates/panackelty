#!/bin/sh
# Protocol-3 stable entry. Installed only by the protected migration transaction.
set -eu
entry_umask=$(umask)
umask 077
entry_root=$HOME/.local/opt/panackelty-installer
entry_bundle=$entry_root/bootstrap-v3
entry_fail() { printf 'panack entry: %s\n' "$*" >&2; exit 1; }
entry_owned() {
    [ ! -L "$1" ] && [ -O "$1" ] &&
      [ -z "$(find "$1" -prune \( -perm -020 -o -perm -002 \) -print)" ]
}
case "${HOME:-}" in /*) ;; *) entry_fail 'HOME must be absolute' ;; esac
case "$HOME" in *'
'*|*"$(printf '\t')"*) entry_fail 'HOME contains a record separator' ;; esac
for directory in "$HOME" "$HOME/.local" "$HOME/.local/opt" "$entry_root" "$entry_bundle"; do
    [ -d "$directory" ] && entry_owned "$directory" || entry_fail 'unsafe stable entry directory'
done
for file in entry-library.sh manager.sh supervisor entry-protocol; do
    for record in "$file" "$file.sha256"; do
        [ -f "$entry_bundle/$record" ] && entry_owned "$entry_bundle/$record" || entry_fail 'unsafe stable entry file'
    done
    [ "$(wc -c < "$entry_bundle/$file.sha256")" -eq 65 ] || entry_fail 'invalid stable entry identity'
    if command -v sha256sum >/dev/null 2>&1; then entry_digest=$(sha256sum < "$entry_bundle/$file")
    else entry_digest=$(shasum -a 256 < "$entry_bundle/$file"); fi
    [ "${entry_digest%% *}" = "$(cat "$entry_bundle/$file.sha256")" ] || entry_fail 'stable entry changed'
done
[ "$(wc -c < "$entry_bundle/entry-protocol")" -eq 2 ] &&
  [ "$(cat "$entry_bundle/entry-protocol")" = 3 ] || entry_fail 'unsupported stable entry protocol'
[ -x "$entry_bundle/supervisor" ] || entry_fail 'stable supervisor is not executable'
. "$entry_bundle/manager.sh"
. "$entry_bundle/entry-library.sh"
entry_main "$@"
