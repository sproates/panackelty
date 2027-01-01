#!/bin/sh
# Focused publisher/recipient lock agreement; no installation or network access.
set -eu
root=$(pwd -P)
work=$(mktemp -d "$root/build/application-pack-lock.XXXXXX")
trap 'result=$?; if [ "$result" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
panack=$root/bin/panack
version=$(cat VERSION)
mkdir -p "$work/app/src" "$work/recipient"
cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"example.pack_lock","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"commands":{"pack-lock-example":"main.panack"}}
JSON
printf 'main(): Void { print("packed") }\n' > "$work/app/src/main.panack"
# No lock is required when there are no dependencies.
(cd "$work/app"; "$panack" pack --output "$work/no-lock.tar.gz") > "$work/out" 2> "$work/error"
test ! -e "$work/app/panack.lock.json"
"$panack" deps lock --project "$work/app/panack.json" > "$work/out" 2> "$work/error"
(cd "$work/app"; "$panack" pack --output "$work/locked.tar.gz") > "$work/out" 2> "$work/error"
cp "$work/app/panack.lock.json" "$work/lock-before"
sed 's/"version":"1.0.0"/"version":"1.0.1"/' "$work/app/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/app/panack.json"
if (cd "$work/app"; "$panack" pack --output "$work/stale.tar.gz") > "$work/out" 2> "$work/error"; then
    echo 'pack accepted a stale dependency-free publisher lock' >&2; exit 1
fi
grep -q PKG_LOCK_STALE "$work/error"
grep -q 'deps update' "$work/error"
test ! -e "$work/stale.tar.gz"
test ! -e "$work/stale.tar.gz.sha256"
cmp "$work/lock-before" "$work/app/panack.lock.json"
"$panack" deps update --project "$work/app/panack.json" > "$work/out" 2> "$work/error"
(cd "$work/app"; "$panack" pack --output "$work/updated.tar.gz") > "$work/out" 2> "$work/error"
# Exercise the recipient's actual restoration policy without touching its registry.
tar -xzf "$work/updated.tar.gz" -C "$work/recipient"
PANACKELTY_VERSION="$version" "$root/panack-vm" run "$root/build/tools/panack-packages.bc" app-restore "$work/recipient" offline > "$work/out" 2> "$work/error"
printf '%s\n' 'Application packing: absent/current/stale/refreshed publisher locks passed.'
