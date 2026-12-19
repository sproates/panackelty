#!/bin/sh
# Build from an already validated native package tree. Never installs it.
set -eu
PATH=/usr/bin:/bin:/usr/sbin:/sbin
export PATH
fail() { printf 'macOS package: %s\n' "$*" >&2; exit 1; }
source_root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
runtime= output= application_identity= installer_identity= notary_profile=
unsigned=false
while [ "$#" -gt 0 ]; do
    case "$1" in
        --runtime|--output|--application-identity|--installer-identity|--notary-profile)
            [ "$#" -ge 2 ] || fail "$1 needs a value"
            case "$1" in
                --runtime) runtime=$2 ;; --output) output=$2 ;;
                --application-identity) application_identity=$2 ;;
                --installer-identity) installer_identity=$2 ;;
                --notary-profile) notary_profile=$2 ;;
            esac
            shift ;;
        --unsigned-test-package) unsigned=true ;;
        *) fail "unknown argument: $1" ;;
    esac
    shift
done
[ "$(uname -s)-$(uname -m)" = Darwin-arm64 ] || fail 'build on macOS arm64'
[ -d "$runtime" ] && [ -n "$output" ] || fail 'provide --runtime PACKAGE_TREE --output FILE.pkg'
case "$output" in /*.pkg) ;; *) fail '--output must be an absolute .pkg path' ;; esac
[ ! -e "$output" ] && [ ! -L "$output" ] || fail 'output already exists'
if "$unsigned"; then
    [ -z "$application_identity$installer_identity$notary_profile" ] || fail 'unsigned mode cannot accept signing options'
else
    [ -n "$application_identity" ] && [ -n "$installer_identity" ] && [ -n "$notary_profile" ] || fail 'release packages require application/installer identities and a notary keychain profile; --unsigned-test-package is local test only'
fi
version=$(cat "$runtime/share/panackelty/VERSION")
printf '%s\n' "$version" | grep -Eq '^[0-9]+\.[0-9]+\.[0-9]+(-[a-z]+\.[0-9]+)?$' || fail 'invalid runtime version'
[ -x "$runtime/bin/panack" ] && [ -x "$runtime/bin/panack-http-server" ] || fail 'incomplete runtime tree'
[ -z "$(find "$runtime" ! -type f ! -type d -print)" ] || fail 'runtime must contain only regular files and directories'
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-macos-package.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -p "$work/tree/panackelty" "$work/component" "$work/scripts" "$work/resources"
cp -R "$runtime/." "$work/tree/panackelty/"
if ! "$unsigned"; then
    # Sign native executables and vendored libraries before archiving their bytes.
    find "$work/tree/panackelty" -type f -print > "$work/files"
    while IFS= read -r native; do
        case "$(file -b "$native")" in
            *Mach-O*) codesign --force --options runtime --timestamp --sign "$application_identity" "$native"
                      codesign --verify --strict "$native" ;;
        esac
    done < "$work/files"
fi
COPYFILE_DISABLE=1 tar -czf "$work/runtime.tar.gz" -C "$work/tree" panackelty
archive_digest=$(shasum -a 256 < "$work/runtime.tar.gz"); archive_digest=${archive_digest%% *}
# Include manager/bootstrap bytes in the immutable system payload identity.
cat "$work/runtime.tar.gz" "$source_root/scripts/install.sh" "$source_root/scripts/macos/bootstrap.sh" "$source_root/scripts/macos/uninstall.sh" > "$work/identity"
identity=$(shasum -a 256 < "$work/identity"); identity=${identity%% *}
slot=$version-$identity
payload=$work/component/Library/Panackelty/payloads/$slot
mkdir -p "$payload"
cp "$work/runtime.tar.gz" "$payload/runtime.tar.gz"
cp "$source_root/scripts/install.sh" "$payload/install.sh"
cp "$source_root/scripts/macos/bootstrap.sh" "$payload/bootstrap"
cp "$source_root/scripts/macos/uninstall.sh" "$payload/uninstall"
printf '%s\n' "$version" > "$payload/version"
printf '%s\n' "$archive_digest" > "$payload/archive.sha256"
printf '2\n' > "$payload/protocol"
find "$payload" -type f -exec chmod 644 {} +
chmod 755 "$payload/bootstrap" "$payload/uninstall"
find "$work/component" -type d -exec chmod 755 {} +
for script in preinstall postinstall; do
    sed -e "s/@SLOT@/$slot/g" -e "s/@IDENTITY@/$identity/g" "$source_root/scripts/macos/$script.sh" > "$work/scripts/$script"
    chmod 755 "$work/scripts/$script"
done
# pkg receipts require a numeric package version; the release identity remains
# in the payload metadata and the payload hash prevents version-name aliasing.
pkg_version=$(printf '%s' "$version" | sed 's/-alpha\././')
pkgbuild --root "$work/component" --scripts "$work/scripts" --identifier com.panackelty.runtime --version "$pkg_version" --install-location / "$work/component.pkg"
cat > "$work/distribution.xml" <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>Panackelty</title>
  <options customize="never" require-scripts="true" hostArchitectures="arm64"/>
  <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
  <volume-check><allowed-os-versions><os-version min="15.0"/></allowed-os-versions></volume-check>
  <conclusion file="conclusion.txt" mime-type="text/plain"/>
  <choices-outline><line choice="default"/></choices-outline>
  <choice id="default" visible="false"><pkg-ref id="com.panackelty.runtime"/></choice>
  <pkg-ref id="com.panackelty.runtime">component.pkg</pkg-ref>
</installer-gui-script>
XML
printf '%s\n' 'Open a new Terminal window and run panack --version.' 'No PATH editing is needed in the standard macOS Terminal.' 'Existing per-user toolchains keep their selected version. Use the terminal installer for explicit user upgrades.' > "$work/resources/conclusion.txt"
if "$unsigned"; then
    productbuild --distribution "$work/distribution.xml" --resources "$work/resources" --package-path "$work" "$work/result.pkg"
    printf '%s\n' 'UNSIGNED TEST PACKAGE: not release acceptance; do not publish.' >&2
else
    productbuild --distribution "$work/distribution.xml" --resources "$work/resources" --package-path "$work" --sign "$installer_identity" "$work/result.pkg"
    xcrun notarytool submit "$work/result.pkg" --keychain-profile "$notary_profile" --wait
    xcrun stapler staple "$work/result.pkg"
    xcrun stapler validate "$work/result.pkg"
    pkgutil --check-signature "$work/result.pkg"
    spctl --assess --type install "$work/result.pkg"
fi
# Only publish the requested output after all selected validation succeeds.
cp "$work/result.pkg" "$output"
printf 'Built %s\n' "$output"
