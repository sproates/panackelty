#!/bin/sh
# Exercise real release asset admission and an isolated signing-adapter boundary.
. tests/unit/harness/common.sh
case_name=release-assets-require-signed-installer
version=0.1.0-alpha.17
commit=0123456789abcdef0123456789abcdef01234567
assets=$work/assets
mkdir "$assets"
digest() { shasum -a 256 "$1" | awk '{print $1}'; }
asset() {
    name=$1
    printf 'fixture %s\n' "$name" > "$assets/$name"
    checksum=$(digest "$assets/$name")
    printf '%s  %s\n' "$checksum" "$name" > "$assets/$name.sha256"
    printf 'archive=%s\nsha256=%s\nsource_commit=%s\n' "$name" "$checksum" "$commit" > "$assets/$name.provenance"
}
for target in linux-x86_64 macos-arm64; do asset "panackelty-$version-$target.tar.gz"; done
runtime=panackelty-browser-runtime-$version.tar.gz
asset "$runtime"
rm "$assets/$runtime.provenance"
reject_assets() {
    if sh scripts/release_assets.sh "$assets" "$version" "$commit" complete > "$work/out" 2> "$work/error"; then fail "$1"; fi
}
reject_assets 'accepted missing Installer package'
package=panackelty-$version-macos-arm64.pkg
asset "$package"
reject_assets 'accepted package without notarisation evidence'
cat >> "$assets/$package.provenance" <<FACTS
notarization=accepted
stapled=true
gatekeeper=accepted
runtime_archive_sha256=$(digest "$assets/panackelty-$version-macos-arm64.tar.gz")
FACTS
sh scripts/release_assets.sh "$assets" "$version" "$commit" complete
pass

case_name=release-assets-refuse-tampering-and-stale-evidence
cp "$assets/$package" "$work/original"
printf changed >> "$assets/$package"
reject_assets 'accepted changed package'
cp "$work/original" "$assets/$package"
cp "$assets/$package.provenance" "$work/provenance"
for field in source_commit runtime_archive_sha256 notarization stapled gatekeeper; do
    sed "s/^$field=.*/$field=wrong/" "$work/provenance" > "$assets/$package.provenance"
    reject_assets "accepted wrong $field"
done
cp "$work/provenance" "$assets/$package.provenance"
printf "source_commit=contradiction
" >> "$assets/$package.provenance"
reject_assets 'accepted contradictory provenance'
cp "$work/provenance" "$assets/$package.provenance"
cp "$assets/$package.sha256" "$work/checksum"
printf '%s  ../outside\n' "$(digest "$assets/$package")" > "$assets/$package.sha256"
reject_assets 'accepted redirected checksum'
cp "$work/checksum" "$assets/$package.sha256"
touch "$assets/extra"
reject_assets 'accepted extra asset'
rm "$assets/extra"
mv "$assets/$package" "$work/package"
ln -s "$work/package" "$assets/$package"
reject_assets 'accepted symlink package'
rm "$assets/$package"
mv "$work/package" "$assets/$package"
sh scripts/release_assets.sh "$assets" "$version" "$commit" complete > "$work/out"
mkdir "$work/native"
cp "$assets/panackelty-$version-macos-arm64.tar.gz"* "$work/native/"
sh scripts/release_assets.sh "$work/native" "$version" "$commit" native-macos > "$work/out"
pass

# Only the disposable script copy's fixed tool PATH is rewritten. There is no
# production command override; real credentials, keychains and Apple services
# are never used by this fixture.
case_name=macos-release-adapter-cleans-success-and-failure
mkdir -p "$work/sandbox/scripts/macos" "$work/stubs" "$work/runner" "$work/runtime"
sed "s|PATH=/usr/bin:/bin:/usr/sbin:/sbin|PATH=$work/stubs:/usr/bin:/bin:/usr/sbin:/sbin|" scripts/release_macos_package.sh > "$work/sandbox/scripts/release_macos_package.sh"
cat > "$work/stubs/uname" <<'STUB'
#!/bin/sh
case "$1" in -s) echo Darwin ;; -m) echo arm64 ;; esac
STUB
cat > "$work/stubs/security" <<'STUB'
#!/bin/bash
set -eu
printf '%s\n' "$1" >> "$FIXTURE_CALLS"
[ "${FIXTURE_FAIL:-}" != "$1" ] || exit 1
case "$1" in
 list-keychains)
   if [ "$#" = 3 ]; then printf '    "/fixture/login.keychain-db"\n';
   else printf '%s\n' "$*" >> "$FIXTURE_SELECTIONS"; fi ;;
 default-keychain)
   if [ "$#" = 3 ]; then printf '    "/fixture/login.keychain-db"\n';
   else printf '%s\n' "$*" >> "$FIXTURE_SELECTIONS"; fi ;;
 create-keychain) touch "${@: -1}" ;;
 delete-keychain) rm "$2" ;;
 find-identity)
   if [ "${FIXTURE_FAIL:-}" = identity ]; then exit 0; fi
   printf '  1) AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA "Developer ID Application: Fixture"\n'
   printf '  2) BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB "Developer ID Installer: Fixture"\n' ;;
esac
STUB
cat > "$work/stubs/xcrun" <<'STUB'
#!/bin/sh
printf 'notary\n' >> "$FIXTURE_CALLS"
[ "${FIXTURE_FAIL:-}" != notary ]
STUB
cat > "$work/sandbox/scripts/macos/build-package.sh" <<'STUB'
#!/bin/sh
set -eu
printf 'builder\n' >> "$FIXTURE_CALLS"
[ -z "${MACOS_SIGNING_P12_PASSWORD:-}${MACOS_SIGNING_P12_BASE64:-}${MACOS_NOTARY_KEY_BASE64:-}" ] || exit 8
[ "${FIXTURE_FAIL:-}" != builder ] || exit 1
if [ "${FIXTURE_FAIL:-}" = signal ]; then kill -TERM "$PPID"; exit 1; fi
[ "$1" = --runtime ] && [ "$3" = --output ]
[ "$5" = --application-identity ] && [ "$7" = --installer-identity ] && [ "$9" = --notary-profile ]
printf 'signed-fixture\n' > "$4"
STUB
chmod +x "$work/stubs/"*
RUNNER_TEMP=$work/runner
FIXTURE_CALLS=$work/calls
FIXTURE_SELECTIONS=$work/selections
MACOS_SIGNING_P12_BASE64=Zml4dHVyZQ==
MACOS_SIGNING_P12_PASSWORD=fixture-password
MACOS_APPLICATION_IDENTITY=AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA
MACOS_INSTALLER_IDENTITY=BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB
MACOS_NOTARY_KEY_BASE64=Zml4dHVyZQ==
MACOS_NOTARY_KEY_ID=fixture-key
MACOS_NOTARY_ISSUER_ID=fixture-issuer
export RUNNER_TEMP FIXTURE_CALLS FIXTURE_SELECTIONS MACOS_SIGNING_P12_BASE64 MACOS_SIGNING_P12_PASSWORD MACOS_APPLICATION_IDENTITY MACOS_INSTALLER_IDENTITY MACOS_NOTARY_KEY_BASE64 MACOS_NOTARY_KEY_ID MACOS_NOTARY_ISSUER_ID
for failure in none create-keychain import identity notary builder signal; do
    FIXTURE_FAIL=$failure; export FIXTURE_FAIL
    : > "$FIXTURE_CALLS"; : > "$FIXTURE_SELECTIONS"
    rm -f "$work/result.pkg"
    if bash "$work/sandbox/scripts/release_macos_package.sh" "$work/runtime" "$work/result.pkg" > "$work/out" 2> "$work/error"; then
        [ "$failure" = none ] || fail "accepted signing failure: $failure"
        test -f "$work/result.pkg" || fail 'missing successful fixture package'
    else
        [ "$failure" != none ] || { cat "$work/error"; fail 'adapter fixture failed'; }
        test ! -e "$work/result.pkg" || fail "published after $failure"
    fi
    test -z "$(find "$RUNNER_TEMP" -mindepth 1 -print)" || fail 'retained signing material'
    contains "$FIXTURE_SELECTIONS" 'default-keychain -d user -s /fixture/login.keychain-db'
    contains "$FIXTURE_SELECTIONS" 'list-keychains -d user -s /fixture/login.keychain-db'
done
unset MACOS_SIGNING_P12_BASE64
if bash "$work/sandbox/scripts/release_macos_package.sh" "$work/runtime" "$work/result.pkg" > "$work/out" 2> "$work/error"; then fail 'accepted missing signing secret'; fi
contains "$work/error" 'missing signing prerequisite: MACOS_SIGNING_P12_BASE64'
pass

case_name=release-preflight-stops-before-expensive-validation
# Extract the literal shell blocks, as the publication harness does. YAML syntax
# and job wiring are checked separately; the isolated compiler lane has no Ruby.
workflow_script() {
    awk -v step="$1" '
        $0 == "      - name: " step { selected=1; matches++; next }
        selected && /^      - / { selected=0 }
        selected && /^        run: \|$/ { body=1; next }
        body && /^          / { print substr($0,11); lines++; next }
        body && NF==0 { print ""; next }
        body { body=0; selected=0 }
        END { exit (matches!=1 || lines==0) }
    ' .github/workflows/release.yml
}
workflow_script 'Check required signing secrets without printing values' > "$work/preflight.sh"
if bash "$work/preflight.sh" > "$work/out" 2> "$work/error"; then fail 'preflight accepted missing credentials'; fi
contains "$work/error" 'Missing signing prerequisite: MACOS_SIGNING_P12_BASE64'
MACOS_SIGNING_P12_BASE64=Zml4dHVyZQ==; export MACOS_SIGNING_P12_BASE64
bash "$work/preflight.sh" > "$work/out" 2> "$work/error" || fail 'preflight rejected configured credentials'
MACOS_APPLICATION_IDENTITY=invalid; export MACOS_APPLICATION_IDENTITY
if bash "$work/preflight.sh" > "$work/out" 2> "$work/error"; then fail 'preflight accepted malformed fingerprint'; fi
pass

case_name=release-workflow-cleans-retained-keychain-after-interruption
FIXTURE_FAIL=none; export FIXTURE_FAIL
residual=$RUNNER_TEMP/panack-release-signing.interrupted
mkdir "$residual"
printf '    "/fixture/login.keychain-db"\n' > "$residual/original-default"
touch "$residual/signing.keychain-db"
workflow_script 'Remove temporary signing material' > "$work/cleanup.sh"
PATH="$work/stubs:$PATH" bash -e "$work/cleanup.sh" > "$work/out" 2> "$work/error" || fail 'workflow cleanup failed'
test ! -e "$residual" || fail 'workflow retained keychain material'
contains "$FIXTURE_SELECTIONS" 'default-keychain -d user -s /fixture/login.keychain-db'
pass

case_name=release-workflow-stages-exact-native-assets
workflow_script 'Verify native release asset set' > "$work/native-stage.sh"
mkdir -p "$work/staging/scripts" "$work/staging/build/compiler" "$work/staging/runner"
cp scripts/release_assets.sh "$work/staging/scripts/"
printf '%s\n' "$version" > "$work/staging/VERSION"
cp "$assets/"* "$work/staging/build/"
for target in linux-x86_64 macos-arm64; do
    (cd "$work/staging" && PACKAGE_MODE=fresh PACKAGE_TARGET="$target" RUNNER_TEMP="$work/staging/runner" GITHUB_SHA="$commit" bash -e "$work/native-stage.sh") || fail 'native staging rejected build outputs'
    (cd "$work/staging" && PACKAGE_MODE=reused PACKAGE_TARGET="$target" RUNNER_TEMP="$work/staging/runner" GITHUB_SHA="$commit" bash -e "$work/native-stage.sh") || fail 'native staging rejected reused assets'
    rm -r "$work/staging/runner/native-release-assets"
done
if (cd "$work/staging" && PACKAGE_MODE=unknown PACKAGE_TARGET=linux-x86_64 RUNNER_TEMP="$work/staging/runner" GITHUB_SHA="$commit" bash -e "$work/native-stage.sh"); then fail 'unknown package mode accepted'; fi
pass

case_name=release-rejects-partial-package-inputs-before-validation
workflow_script 'Check archive reuse inputs before validation' > "$work/package-inputs.sh"
LINUX_RUN='' LINUX_ATTEMPT='' MACOS_RUN=123 MACOS_ATTEMPT=1 bash -e "$work/package-inputs.sh" || fail 'independent platform inputs rejected'
if LINUX_RUN=123 LINUX_ATTEMPT='' MACOS_RUN='' MACOS_ATTEMPT='' bash -e "$work/package-inputs.sh"; then fail 'partial package identity accepted'; fi
if LINUX_RUN='' LINUX_ATTEMPT='' MACOS_RUN=0123 MACOS_ATTEMPT=1 bash -e "$work/package-inputs.sh"; then fail 'malformed package identity accepted'; fi
pass

case_name=rehearsal-requires-every-producer-without-fresh-fallback
env REHEARSAL=true VALIDATION_RUN=123 VALIDATION_ATTEMPT=1 LINUX_RUN=234 LINUX_ATTEMPT=1 MACOS_RUN=345 MACOS_ATTEMPT=2 bash -e "$work/package-inputs.sh" || fail 'complete rehearsal request rejected'
for missing in VALIDATION_RUN VALIDATION_ATTEMPT LINUX_RUN LINUX_ATTEMPT MACOS_RUN MACOS_ATTEMPT; do
    if env REHEARSAL=true VALIDATION_RUN=123 VALIDATION_ATTEMPT=1 LINUX_RUN=234 LINUX_ATTEMPT=1 MACOS_RUN=345 MACOS_ATTEMPT=2 "$missing=" bash -e "$work/package-inputs.sh" > "$work/out" 2> "$work/error"; then fail "accepted missing rehearsal input: $missing"; fi
done
if env REHEARSAL=true VALIDATION_RUN='' VALIDATION_ATTEMPT='' LINUX_RUN='' LINUX_ATTEMPT='' MACOS_RUN='' MACOS_ATTEMPT='' bash -e "$work/package-inputs.sh" > "$work/out" 2> "$work/error"; then fail 'empty rehearsal starts fresh work'; fi
contains "$work/error" 'fresh work is disabled'
workflow_script 'Require a completed validation route' > "$work/validation-route.sh"
REHEARSAL=true VALIDATION_MODE=reused bash -e "$work/validation-route.sh" || fail 'reused validation rejected'
if REHEARSAL=true VALIDATION_MODE=fresh bash -e "$work/validation-route.sh"; then fail 'rehearsal accepts fresh validation mode'; fi
if (cd "$work/staging" && REHEARSAL=true PACKAGE_MODE=fresh PACKAGE_TARGET=linux-x86_64 RUNNER_TEMP="$work/staging/runner" GITHUB_SHA="$commit" bash -e "$work/native-stage.sh"); then fail 'rehearsal accepts fresh package mode'; fi
test ! -e "$work/staging/runner/native-release-assets" || fail 'rehearsal staged fresh assets'
pass

case_name=rehearsal-verifies-complete-assets-before-reporting-success
workflow_script 'Verify the unpublished asset set' > "$work/rehearsal-verify.sh"
cp -R "$assets" "$work/staging/rehearsal-assets"
(cd "$work/staging" && GITHUB_SHA="$commit" GITHUB_STEP_SUMMARY="$work/summary" bash -e "$work/rehearsal-verify.sh") || fail 'valid rehearsal assets rejected'
contains "$work/summary" 'No tag or release was created by this rehearsal'
rm "$work/summary"
printf tampered >> "$work/staging/rehearsal-assets/panackelty-$version-linux-x86_64.tar.gz"
if (cd "$work/staging" && GITHUB_SHA="$commit" GITHUB_STEP_SUMMARY="$work/summary" bash -e "$work/rehearsal-verify.sh"); then fail 'rehearsal accepted altered assets'; fi
test ! -e "$work/summary" || fail 'failed rehearsal reported success'
pass
