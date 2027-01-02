#!/bin/sh
# Focused native inventory and relocated HTML application preparation.
# Reuse compiler/runtime evidence; no release, live network or global installation.
set -eu
root=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-examples-distribution.XXXXXX")
trap 'status=$?; if [ "$status" -ne 0 ]; then cat "$work/log" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
export LC_ALL=C
unset PANACKELTY_STDLIB_PATH
make native package-tool explain-tool build/tools/http-server.bc > "$work/log" 2>&1
make -o native -o package-tool -o explain-tool -o build/tools/http-server.bc install DESTDIR="$work/stage" PREFIX=/runtime >> "$work/log" 2>&1
runtime="$work/relocated runtime"
mv "$work/stage/runtime" "$runtime"
(cd "$runtime" && find . -type f | sed 's|^./||' | sort) > "$work/installed"
cmp tests/unit/harness/installed-files.txt "$work/installed"
# Compare the new library bytes, not just filenames. Locks created at runtime
# must never become package inputs; the install recipe removes the transient lock.
git ls-files packages/crawl > "$work/crawl-files"
while IFS= read -r file; do cmp "$file" "$runtime/$file"; done < "$work/crawl-files"
test ! -e "$runtime/packages/crawl/.panack-project.lock"
printf 'PASS native inventory and crawler bytes\n'
mkdir -p "$runtime/examples/html"
cp examples/html/prepare_application.panack "$runtime/examples/html/"
for app in site_audit catalogue_collector; do
    mkdir "$runtime/examples/html/$app"
    cp -R "examples/html/$app/src" "$runtime/examples/html/$app/"
    cp "examples/html/$app/panack.json" "examples/html/$app/README.md" "$runtime/examples/html/$app/"
done
mkdir "$work/home"
HOME="$work/home"; export HOME
cd "$work"
panack="$runtime/bin/panack"
export PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
"$panack" compile "$runtime/examples/html/prepare_application.panack" -o "$work/prepare.bc" > "$work/log" 2>&1
for app in site_audit catalogue_collector; do
    manifest="$runtime/examples/html/$app/panack.json"
    "$panack" deps lock --project "$manifest" > "$work/log" 2>&1
    "$panack" run --project "$manifest" --help > "$work/source-$app" 2>> "$work/log"
    "$panack" compile --project "$manifest" -o "$work/$app.bc" >> "$work/log" 2>&1
    "$panack" run "$work/$app.bc" --help > "$work/saved-$app" 2>> "$work/log"
    cmp "$work/source-$app" "$work/saved-$app"
    test -s "$work/source-$app"
    "$panack" run "$work/prepare.bc" "$runtime" "$work" "$app" "$app" > "$work/log" 2>&1
    "$panack" deps lock --project "$work/$app/panack.json" >> "$work/log" 2>&1
    cmp "$runtime/packages/crawl/src/run.panack" "$work/$app/vendor/crawl/src/run.panack"
    printf 'PASS relocated %s source/saved help and vendored preparation\n' "$app"
done
# The dependency check must detect the original omission, not fall back to the checkout.
mv "$runtime/packages/crawl" "$work/withheld-crawl"
rm "$runtime/examples/html/site_audit/panack.lock.json"
if "$panack" deps lock --project "$runtime/examples/html/site_audit/panack.json" > "$work/missing" 2>&1; then
    echo 'FAIL missing crawl package accepted' >&2
    exit 1
fi
printf 'PASS missing crawler dependency rejected\n'
