#!/bin/sh
# Reuse unchanged, already-built VM/compiler/helper artifacts. This exercises the
# actual Makefile inventory without rebuilding unrelated native components.
. tests/unit/harness/common.sh
trap 'status=$?; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
for artifact in panack-vm build/tools/panack-packages.bc build/explain/terminal build/explain/explorer.bc build/tools/http-server.bc; do
    test -f "$artifact" || fail "build required artifact first: $artifact"
done
make -o panack-vm -o explain-tool -o build/tools/http-server.bc install DESTDIR="$work/stage" PREFIX=/runtime > "$work/install.log"
(cd "$work/stage/runtime" && find . -type f | sed 's|^./||' | sort) > "$work/files"
sort tests/unit/harness/installed-files.txt > "$work/expected"
cmp "$work/files" "$work/expected" || fail 'installed inventory differs'
mv "$work/stage/runtime" "$work/relocated runtime"
installed=$work/relocated\ runtime/bin/panack
HOME="$work/home"; export HOME
mkdir -p "$HOME" "$work/app/src"
version=$(cat VERSION)
cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"example.installed","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"commands":{"relocated-tool":"main.panack"}}
JSON
printf 'main(): Void { print("relocated application") }\n' > "$work/app/src/main.panack"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/application.tar.gz" -C "$work/app" .
case_name=application-relocated-installed-toolchain
PANACKELTY_VM_PATH=/not-the-vm PANACKELTY_COMPILER_PATH=/not-the-compiler "$installed" install "$work/application.tar.gz" --offline > "$work/out" 2> "$work/error"
mv "$work/app" "$work/author-moved"
(cd "$work" && "$installed" relocated-tool > "$work/out")
contains "$work/out" 'relocated application'
"$installed" uninstall relocated-tool > "$work/out" 2> "$work/error"
pass

case_name=application-relocated-publishing-and-directory-install
(cd "$work/author-moved"; "$installed" pack --output "$work/packed.tar.gz") > "$work/out" 2> "$work/error"
"$installed" install --path "$work/author-moved" --offline > "$work/out" 2> "$work/error"
"$installed" relocated-tool > "$work/out"; contains "$work/out" 'relocated application'
"$installed" uninstall relocated-tool > "$work/out" 2> "$work/error"
"$installed" install "$work/packed.tar.gz" --offline > "$work/out" 2> "$work/error"
"$installed" relocated-tool > "$work/out"; contains "$work/out" 'relocated application'
pass

# Repeat the author and bundled-tool journey through the relocated distribution.
PANACK_CREATION_COMMAND="$installed" sh tests/project_creation.sh

case_name=project-init-missing-bundle-preserves-empty-destination
mv "$work/relocated runtime/packages/http" "$work/held-http"
mkdir "$work/missing-http"
if "$installed" init "$work/missing-http" --http > "$work/out" 2> "$work/error"; then fail 'missing bundled HTTP accepted'; fi
test -d "$work/missing-http" && test -z "$(ls -A "$work/missing-http")" || fail 'failed preparation changed empty destination'
mv "$work/held-http" "$work/relocated runtime/packages/http"
pass
