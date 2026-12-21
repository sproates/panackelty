#!/bin/bash
# Hosted release adapter. Credentials exist only in a private temporary keychain.
set +x
set -euo pipefail
PATH=/usr/bin:/bin:/usr/sbin:/sbin
export PATH
fail() { printf 'macOS release: %s\n' "$*" >&2; exit 1; }
[ "$#" = 2 ] || fail 'expected validated runtime directory and absolute output path'
[ "$(uname -s)-$(uname -m)" = Darwin-arm64 ] || fail 'requires macOS arm64'
[ -n "${RUNNER_TEMP:-}" ] && [ -d "$RUNNER_TEMP" ] || fail 'requires runner temporary directory'
for name in MACOS_SIGNING_P12_BASE64 MACOS_SIGNING_P12_PASSWORD MACOS_APPLICATION_IDENTITY MACOS_INSTALLER_IDENTITY MACOS_NOTARY_KEY_BASE64 MACOS_NOTARY_KEY_ID MACOS_NOTARY_ISSUER_ID; do
    [ -n "${!name:-}" ] || fail "missing signing prerequisite: $name"
done
for identity in "$MACOS_APPLICATION_IDENTITY" "$MACOS_INSTALLER_IDENTITY"; do
    [[ "$identity" =~ ^[A-Fa-f0-9]{40}$ ]] || fail 'signing identities must be full certificate fingerprints'
done
runtime=$1 output=$2
source_root=$(cd "$(dirname "$0")/.." && pwd -P)
umask 077
work=$(mktemp -d "$RUNNER_TEMP/panack-release-signing.XXXXXX")
keychain=$work/signing.keychain-db
original_keychains=()
original_default=
changed_keychains=false
cleanup() {
    status=$?
    trap - EXIT
    if "$changed_keychains"; then
        security default-keychain -d user -s "$original_default" >/dev/null 2>&1 || status=1
        security list-keychains -d user -s "${original_keychains[@]}" >/dev/null 2>&1 || status=1
    fi
    if [ -e "$keychain" ]; then security delete-keychain "$keychain" >/dev/null 2>&1 || status=1; fi
    rm -rf "$work"
    exit "$status"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
security list-keychains -d user > "$work/original-keychains" || fail 'cannot read keychain search list'
security default-keychain -d user > "$work/original-default" || fail 'cannot read default keychain'
while IFS= read -r line; do
    line=$(printf '%s\n' "$line" | sed 's/^[[:space:]]*"//; s/"[[:space:]]*$//')
    [ -z "$line" ] || original_keychains+=("$line")
done < "$work/original-keychains"
original_default=$(sed 's/^[[:space:]]*"//; s/"[[:space:]]*$//' "$work/original-default")
[ "${#original_keychains[@]}" -gt 0 ] && [ -n "$original_default" ] || fail 'empty original keychain configuration'
# create-keychain can change the search list even before explicit selection.
changed_keychains=true
printf '%s' "$MACOS_SIGNING_P12_BASE64" | base64 --decode > "$work/signing.p12"
printf '%s' "$MACOS_NOTARY_KEY_BASE64" | base64 --decode > "$work/notary.p8"
keychain_password=$(openssl rand -hex 32)
security create-keychain -p "$keychain_password" "$keychain" > "$work/security.log" 2>&1 || fail 'cannot create temporary keychain'
security set-keychain-settings -lut 3600 "$keychain" > "$work/security.log" 2>&1 || fail 'cannot configure temporary keychain'
security unlock-keychain -p "$keychain_password" "$keychain" > "$work/security.log" 2>&1 || fail 'cannot unlock temporary keychain'
security import "$work/signing.p12" -k "$keychain" -P "$MACOS_SIGNING_P12_PASSWORD" -T /usr/bin/codesign -T /usr/bin/productbuild > "$work/security.log" 2>&1 || fail 'cannot import signing identities'
security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k "$keychain_password" "$keychain" > "$work/security.log" 2>&1 || fail 'cannot authorise signing tools'
security list-keychains -d user -s "$keychain" "${original_keychains[@]}" > "$work/security.log" 2>&1 || fail 'cannot select signing keychain'
security default-keychain -d user -s "$keychain" > "$work/security.log" 2>&1 || fail 'cannot select temporary default keychain'
security find-identity -v -p codesigning "$keychain" > "$work/application-identities"
security find-identity -v -p basic "$keychain" > "$work/installer-identities"
awk -v identity="$MACOS_APPLICATION_IDENTITY" 'toupper($2)==toupper(identity) && /Developer ID Application:/ {found=1} END {exit !found}' "$work/application-identities" || fail 'Developer ID Application identity unavailable'
awk -v identity="$MACOS_INSTALLER_IDENTITY" 'toupper($2)==toupper(identity) && /Developer ID Installer:/ {found=1} END {exit !found}' "$work/installer-identities" || fail 'Developer ID Installer identity unavailable'
xcrun notarytool store-credentials panackelty-release --key "$work/notary.p8" --key-id "$MACOS_NOTARY_KEY_ID" --issuer "$MACOS_NOTARY_ISSUER_ID" --keychain "$keychain" > "$work/notary.log" 2>&1 || fail 'notarisation credentials were not accepted'
rm "$work/signing.p12" "$work/notary.p8"
unset MACOS_SIGNING_P12_BASE64 MACOS_SIGNING_P12_PASSWORD MACOS_NOTARY_KEY_BASE64 keychain_password
sh "$source_root/scripts/macos/build-package.sh" --runtime "$runtime" --output "$output" \
    --application-identity "$MACOS_APPLICATION_IDENTITY" --installer-identity "$MACOS_INSTALLER_IDENTITY" --notary-profile panackelty-release
