#!/bin/sh
set -eu
work=$(mktemp -d tests/async-filesystem-general.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
panack() {
    if [ -n "${PANACK_TEST_COMPILER:-}" ]; then
        PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run "$PANACK_TEST_COMPILER" "$@"
    else
        ./bin/panack "$@"
    fi
}
cp tests/fixtures/stdlib/filesystem_general/template.panack "$work/main.panack"
printf 'async filesystem general: ok\n' > "$work/expected"
panack run "$work/main.panack" "$work" > "$work/output"
cmp "$work/expected" "$work/output"
panack compile "$work/main.panack" -o "$work/main.bc" > /dev/null
./bin/panack run "$work/main.bc" "$work" > "$work/output"
cmp "$work/expected" "$work/output"
printf 'General async filesystem source/bytecode, bounds, errors and shared types passed.\n'
cp tests/fixtures/stdlib/filesystem_general/ordinary.panack "$work/ordinary.panack"
printf 'ordinary filesystem canonical names: ok\n' > "$work/expected"
panack run "$work/ordinary.panack" "$work" > "$work/output"
cmp "$work/expected" "$work/output"
panack compile "$work/ordinary.panack" -o "$work/ordinary.bc" > /dev/null
./bin/panack run "$work/ordinary.bc" "$work" > "$work/output"
cmp "$work/expected" "$work/output"
printf 'Ordinary canonical filesystem source/bytecode passed.\n'
mkdir "$work/root"
printf 'confined' > "$work/root/file"
ln -s file "$work/root/link"
ln -s ../outside "$work/root/escape"
cp tests/fixtures/stdlib/filesystem_confined/template.panack "$work/confined.panack"
printf 'confined: ok\n' > "$work/expected"
panack run "$work/confined.panack" "$work/root" > "$work/output"
cmp "$work/expected" "$work/output"
panack compile "$work/confined.panack" -o "$work/confined.bc" > /dev/null
./bin/panack run "$work/confined.bc" "$work/root" > "$work/output"
cmp "$work/expected" "$work/output"
printf 'Canonical confined async source/bytecode passed.\n'
sed -e 's@stdlib/filesystem/confined/async@stdlib/filesystem/confined@g' \
    -e 's@stdlib/host/async@stdlib/host@g' \
    -e 's/async main()/main()/g' -e 's/await //g' \
    -e 's/printed = require(host.stdout("confined: ok"))/host.stdout("confined: ok")/' \
    "$work/confined.panack" > "$work/confined-ordinary.panack"
panack run "$work/confined-ordinary.panack" "$work/root" > "$work/output"
cmp "$work/expected" "$work/output"
panack compile "$work/confined-ordinary.panack" -o "$work/confined-ordinary.bc" > /dev/null
./bin/panack run "$work/confined-ordinary.bc" "$work/root" > "$work/output"
cmp "$work/expected" "$work/output"
printf 'Canonical confined ordinary source/bytecode passed.\n'
cp tests/fixtures/stdlib/filesystem_staging/template.panack "$work/staging.panack"
mkdir "$work/staging-source" "$work/staging-bytecode"
printf 'staging: ok\n' > "$work/expected"
panack run "$work/staging.panack" "$work/staging-source" > "$work/output"
cmp "$work/expected" "$work/output"
panack compile "$work/staging.panack" -o "$work/staging.bc" > /dev/null
./bin/panack run "$work/staging.bc" "$work/staging-bytecode" > "$work/output"
cmp "$work/expected" "$work/output"
cat > "$work/forged-stage.panack" <<'SOURCE'
import stdlib/filesystem/staging as stage
main(): Unit { ignored = stage.discard(1); () }
SOURCE
if panack check "$work/forged-stage.panack" > "$work/forged-error" 2>&1; then
  echo 'Forged numeric stage unexpectedly accepted' >&2
  exit 1
fi
grep 'DirectoryStage' "$work/forged-error" > /dev/null
printf 'Opaque staging source/bytecode and numeric rejection passed.\n'
cat > "$work/pure-stage.panack" <<'SOURCE'
import stdlib/filesystem/staging as stage
pure invalid(resource: DirectoryStage): Unit { ignored = stage.discard(resource); () }
main(): Unit { () }
SOURCE
if panack check "$work/pure-stage.panack" > "$work/pure-error" 2>&1; then
  echo 'Pure staging side effect unexpectedly accepted' >&2
  exit 1
fi
grep 'pure' "$work/pure-error" > /dev/null
cat > "$work/constructed-stage.panack" <<'SOURCE'
main(): Unit { forged = DirectoryStage(1); () }
SOURCE
if panack check "$work/constructed-stage.panack" > "$work/constructed-error" 2>&1; then
  echo 'Opaque stage constructor unexpectedly accepted' >&2
  exit 1
fi
grep 'DirectoryStage' "$work/constructed-error" > /dev/null
sed -e 's@import stdlib/filesystem/staging as stage@import stdlib/filesystem/staging/async as stage@' \
    -e 's@import stdlib/filesystem/confined as confined@import stdlib/filesystem/confined/async as confined@' \
    -e 's@import stdlib/host as host@import stdlib/host/async as host@' \
    -e 's/^main()/async main()/' \
    -e 's/stage\.\([a-z_]*\)(/await stage.\1(/g' \
    -e 's/confined.read(/await confined.read(/g' \
    -e 's/host.arguments(/await host.arguments(/g' \
    -e 's/host.stdout(/reported = await host.stdout(/g' \
    "$work/staging.panack" > "$work/staging-async.panack"
mkdir "$work/staging-async-source" "$work/staging-async-bytecode"
printf 'staging: ok\n' > "$work/expected"
panack run "$work/staging-async.panack" "$work/staging-async-source" > "$work/output"
cmp "$work/expected" "$work/output"
panack compile "$work/staging-async.panack" -o "$work/staging-async.bc" > /dev/null
./bin/panack run "$work/staging-async.bc" "$work/staging-async-bytecode" > "$work/output"
cmp "$work/expected" "$work/output"
printf 'Async opaque staging source/bytecode passed.\n'
# Compatibility wrappers retain HostError and the same filesystem effects.
sh tests/fixtures/stdlib/filesystem_legacy/prepare.sh "$work/legacy"
for effect in ordinary async; do
  panack run "$work/legacy/$effect.panack" "$work" > "$work/output"
  test ! -s "$work/output"
  panack compile "$work/legacy/$effect.panack" -o "$work/legacy/$effect.bc" > /dev/null
  panack run "$work/legacy/$effect.bc" "$work" > "$work/output"
  test ! -s "$work/output"
done
printf 'Legacy filesystem ordinary/async source/bytecode contracts passed.\n'
