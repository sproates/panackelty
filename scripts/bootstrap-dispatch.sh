#!/bin/sh
# Stable protocol-2 reader; versioned command logic lives in the selected runtime.
set -eu
root=$HOME/.local/opt/panackelty-installer
fail() { printf 'panack: %s\n' "$*" >&2; exit 1; }
for directory in "$HOME" "$HOME/.local" "$HOME/.local/opt" "$root" "$root/bootstrap"; do
    [ -d "$directory" ] && [ ! -L "$directory" ] && [ -O "$directory" ] &&
      [ -z "$(find "$directory" -prune \( -perm -002 -o -perm -020 \) -print)" ] || fail 'unsafe manager ancestor'
done
for record in bootstrap/manager.sh bootstrap/manager.sh.sha256 .installer; do
    [ -f "$root/$record" ] && [ ! -L "$root/$record" ] && [ -O "$root/$record" ] &&
      [ -z "$(find "$root/$record" -prune \( -perm -002 -o -perm -020 \) -print)" ] || fail 'unsafe bootstrap record'
done
if command -v sha256sum >/dev/null 2>&1; then digest=$(sha256sum < "$root/bootstrap/manager.sh"); else digest=$(shasum -a 256 < "$root/bootstrap/manager.sh"); fi
[ "${digest%% *}" = "$(cat "$root/bootstrap/manager.sh.sha256")" ] || fail 'bootstrap reader changed'
. "$root/bootstrap/manager.sh"
if [ ! -e "$root/active" ] && [ ! -L "$root/active" ]; then
    [ "$(cat "$root/.installer")" = panackelty-installer-v1 ] || fail 'missing committed generation'
    [ -L "$root/current" ] || fail 'missing legacy runtime'
    selection=$(readlink "$root/current")
    manager_slot "$selection" || fail 'invalid legacy selection'
    exec "$root/$selection/bin/panack" "$@"
fi
manager_open || fail 'invalid committed generation'
exec "$root/$manager_runtime/libexec/panackelty/dispatch.sh" "$@"
