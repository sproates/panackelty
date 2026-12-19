#!/bin/sh
set -eu
umask 022
PATH=/usr/bin:/bin:/usr/sbin:/sbin
export PATH
root=/Library/Panackelty
[ "${3:-/}" = / ] || exit 1
[ "$(cat "$root/.mutation/slot")" = '@SLOT@' ] || exit 1
payload=$root/payloads/@SLOT@
[ -x "$payload/bootstrap" ] && [ "$(cat "$payload/protocol")" = 1 ] || exit 1
actual=$(shasum -a 256 < "$payload/runtime.tar.gz"); actual=${actual%% *}
[ "$actual" = "$(cat "$payload/archive.sha256")" ] || exit 1
mkdir -p /usr/local/bin /etc/paths.d
# Preflight checked ownership; check again before replacing global command state.
if [ -e /usr/local/bin/panack ] || [ -L /usr/local/bin/panack ]; then
    [ -L /usr/local/bin/panack ] && [ "$(readlink /usr/local/bin/panack)" = "$root/current/bootstrap" ] || exit 1
else
    ln -s "$root/current/bootstrap" /usr/local/bin/panack
fi
if [ ! -e /etc/paths.d/panackelty ]; then
    printf '%s\n' /usr/local/bin > /etc/paths.d/panackelty
    chmod 644 /etc/paths.d/panackelty
fi
ln -s payloads/@SLOT@ "$root/.mutation/current"
mv -fh "$root/.mutation/current" "$root/current"
rm "$root/.mutation/slot"
rmdir "$root/.mutation"
printf '%s\n' 'Panackelty installed. Open a new Terminal window and run panack --version.' 'Existing user toolchains retain their selected version; use the terminal installer for an explicit user upgrade.'
