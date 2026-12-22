#!/bin/sh
. tests/unit/harness/common.sh
. tests/unit/harness/archive.sh
# Nested make must not inherit the outer dry-run flags or command-line overrides.
unset MAKEFLAGS MFLAGS MAKELEVEL CFLAGS CPPFLAGS LDFLAGS LDLIBS
case_name=configurable-native-build-flags
capture 0 15 make --always-make --dry-run native
for flag in -O2 -std=c11 -Wall -Wextra -Werror -pedantic; do token_present "$work/stdout" "$flag"; done
capture 0 15 make --always-make --dry-run native 'CFLAGS=-O0 -g' CPPFLAGS=-DPANACK_BUILD_TEST=1 LDFLAGS=-L/tmp LDLIBS=-lm
for flag in -O0 -g -DPANACK_BUILD_TEST=1 -L/tmp -lm -std=c11 -Wall -Wextra -Werror -pedantic; do token_present "$work/stdout" "$flag"; done
absent "$work/stdout" '-O2'
pass
# Record the original inode as well as its bytes: relinking identical VM bytes
# still invalidates concurrent compiler commands on some platforms.
shared_vm_inode=$(ls -di "$root/panack-vm" | awk '{ print $1 }')
cp "$root/panack-vm" "$work/shared-vm-bytes"
case_name=checksum-from-spaced-checkout
checkout=$work/'checkout with spaces (test)'
mkdir "$checkout"
for name in Makefile VERSION bin bootstrap src scripts tests examples packages tools docs README.md ROADMAP.md CONTRIBUTING.md LICENSE CHANGELOG.md SECURITY.md; do
    # Source compilation checks physical containment, including bootstrap tools.
    # A real copied checkout also tests packaging without borrowing source roots.
    cp -R "$root/$name" "$checkout/$name"
done
# Builds must own the executable they relink; a symlink shares the live root VM.
cp "$root/panack-vm" "$checkout/panack-vm"
cd "$checkout"
# A cold explorer build compiles much of the compiler itself (84s standalone
# on hosted Linux). Bound that build independently from packaging and smoke.
prepare_tools() {
    tool_build=$1
    capture 0 90 make "BUILD_DIR=$tool_build" native package-tool
    capture 0 240 make "BUILD_DIR=$tool_build" explain-tool
    capture 0 90 make "BUILD_DIR=$tool_build" "$tool_build/tools/http-server.bc"
}
prepare_tools build
# Includes source/saved HTML consumers compiled against the relocated package.
# Alpha.17 smoke takes 353s on hosted Linux in its independent package lane;
# this harness also shares the runner with compiler probes. Keep a finite hang
# watchdog with contention headroom, separate from the reported phase budgets.
capture 0 900 make quick-start
sed -n '/^timing:/p' "$work/stdout"
set -- "$checkout"/build/panackelty-*.tar.gz
test "$#" = 1 && test -f "$1" || fail 'expected exactly one archive'
archive=$1
archive_name=${archive##*/}
test -f "$archive.sha256" || fail 'missing checksum'
if command -v sha256sum >/dev/null 2>&1; then
    digest=$(sha256sum < "$archive" | awk '{print $1}')
else
    digest=$(shasum -a 256 < "$archive" | awk '{print $1}')
fi
printf '%s  %s\n' "$digest" "$archive_name" > "$work/checksum"
equal_files "$archive.sha256" "$work/checksum"
pass
case_name=archive-members-and-relocation
cd "$checkout"
prepare_tools "$work/archive-build"
capture 0 90 make package-archive "BUILD_DIR=$work/archive-build"
set -- "$work"/archive-build/panackelty-*.tar.gz
test "$#" = 1 && test -f "$1" || fail 'expected exactly one custom-build archive'
archive=$1
archive_contract "$archive" || fail 'unsafe archive paths, types or owner metadata'
mkdir "$work/extracted"
tar -xzf "$archive" -C "$work/extracted"
(cd "$work/extracted/panackelty" && find . -type f | sed 's|^./||' | sort) > "$work/files"
{
    cat "$root/tests/unit/harness/installed-files.txt"
    printf 'LICENSE\nREADME.md\ndocs/guides/INSTALLATION.md\n'
    find "$root/examples" -type f -print | sed "s|^$root/||"
} | sort > "$work/expected"
equal_files "$work/files" "$work/expected"
# A candidate archive may differ from the documented published download version,
# but a malformed documented version must not be silently normalised away.
case_name=quick-start-rejects-malformed-documented-version
cp "$work/extracted/panackelty/docs/guides/INSTALLATION.md" "$work/readme-original"
sed 's/^panack [0-9][^ ]* (bytecode [0-9][0-9]*)$/panack invalid (bytecode 10)/' "$work/readme-original" > "$work/extracted/panackelty/docs/guides/INSTALLATION.md"
bad_archive=$work/malformed-transcript.tar.gz
tar -czf "$bad_archive" -C "$work/extracted" panackelty
if command -v sha256sum >/dev/null 2>&1; then
    (cd "$work" && sha256sum malformed-transcript.tar.gz) > "$bad_archive.sha256"
else
    (cd "$work" && shasum -a 256 malformed-transcript.tar.gz) > "$bad_archive.sha256"
fi
capture failure 15 sh "$root/tests/quick_start.sh" "$bad_archive" "$(cat "$root/VERSION")"
cp "$work/readme-original" "$work/extracted/panackelty/docs/guides/INSTALLATION.md"
pass
case_name=archive-members-and-relocation
mkdir "$work/relocated"
mv "$work/extracted/panackelty" "$work/relocated/toolchain"
version=$(cat "$root/VERSION")
printf 'panack %s (bytecode 10)\n' "$version" > "$work/version"
cat > "$work/logical-import.panack" <<'PROGRAM'
import stdlib/format as format
import stdlib/time/async as time
import stdlib/environment/async as environment
import stdlib/host/async as async_host
import stdlib/filesystem/legacy/async as files
import stdlib/path as path
main(): Void {
  print(format.decimal(1 / 8, places: 2))
  print(Some(42).value_or(0))
  print(time.seconds(1).ticks())
  print(path.current().display())
}
PROGRAM
printf '0.12\n42\n1000000000\n.\n' > "$work/import.stdout"
# Empty stdlib override prevents the source checkout from masking missing resources.
unset PANACKELTY_STDLIB_PATH
cd "$work"
command=$work/relocated/toolchain/bin/panack
capture 0 15 "$command" --version
equal_files "$work/stdout" "$work/version"
test ! -s "$work/stderr" || fail 'version stderr'
capture 0 30 "$command" run "$work/logical-import.panack"
equal_files "$work/stdout" "$work/import.stdout"
test ! -s "$work/stderr" || fail 'relocated import stderr'
capture 0 30 "$command" run "$work/relocated/toolchain/examples/collections_and_bytes.panack"
equal_files "$work/stdout" "$root/tests/functional/expected/examples/collections_and_bytes.stdout"
capture 0 30 "$command" run "$work/relocated/toolchain/examples/namespaces/trip_planner/main.panack"
equal_files "$work/stdout" "$root/tests/functional/expected/examples/trip_planner.stdout"
test ! -s "$work/stderr" || fail 'relocated trip planner stderr'
pass
case_name=installed-files-and-logical-imports
cd "$checkout"
destination=$work/'installation with spaces (test)'
# The custom BUILD_DIR archive relinked this checkout's VM. Prepare its default
# tool artifacts before timing installation, which must reuse their bytecode.
prepare_tools build
capture 0 30 make install "DESTDIR=$destination" PREFIX=/usr/local
absent "$work/stdout" './bin/panack compile'
installed=$destination/usr/local
(cd "$installed" && find . -type f | sed 's|^./||' | sort) > "$work/files"
equal_files "$work/files" "$root/tests/unit/harness/installed-files.txt"
cd "$work"
capture 0 15 "$installed/bin/panack" --help
contains "$work/stdout" 'usage: panack '
capture 0 15 "$installed/bin/panack" --version
equal_files "$work/stdout" "$work/version"
test ! -s "$work/stderr" || fail 'installed version stderr'
capture 0 30 "$installed/bin/panack" run "$work/logical-import.panack"
equal_files "$work/stdout" "$work/import.stdout"
test ! -s "$work/stderr" || fail 'installed import stderr'
pass
case_name=compiler-artifact-from-spaced-checkout
# Sources were copied when this isolated checkout was created.
for stage in stage1 stage2; do
    mkdir -p "$checkout/build/bootstrap/$stage"
    cp "$root/bootstrap/compiler-v10.bc" "$checkout/build/bootstrap/$stage/compiler.bc"
done
cd "$checkout"
capture 0 30 env PANACK_TEST_COMPILER="$checkout/build/bootstrap/stage2/compiler.bc" PANACK_TEST_NAMESPACE_EMISSION=1 ./bin/panack run tests/runner/compiler_driver.panack
contains "$work/stdout" 'PASS byte-identical compiler output'
test "$(tail -n 1 "$work/stdout")" = 'tests: 41, failures: 0' || fail 'compiler driver summary'
pass
case_name=archive-rejects-invalid-metadata-and-links
cd "$work"
mkdir -p forged/panackelty
printf 'fixture\n' > forged/panackelty/file
case "$(uname -s)" in
    Darwin) owner_flags='--uid 0 --gid 0 --uname root --gname root'; bad_flags='--uid 1 --gid 1 --uname other --gname other' ;;
    *) owner_flags='--owner=root --group=root'; bad_flags='--owner=1 --group=1' ;;
esac
# Deliberately split these fixed option lists, never user input.
COPYFILE_DISABLE=1 tar $owner_flags -C forged -czf good.tar.gz panackelty
archive_contract good.tar.gz || fail 'archive checker rejects valid control'
COPYFILE_DISABLE=1 tar $bad_flags -C forged -czf bad.tar.gz panackelty
if archive_contract bad.tar.gz; then fail 'archive checker accepts wrong ownership'; fi
ln -s /tmp forged/panackelty/link
COPYFILE_DISABLE=1 tar $owner_flags -C forged -czf bad.tar.gz panackelty
if archive_contract bad.tar.gz; then fail 'archive checker accepts symlink'; fi
COPYFILE_DISABLE=1 tar $owner_flags -C forged/panackelty -czf bad.tar.gz file
if archive_contract bad.tar.gz; then fail 'archive checker accepts wrong top-level directory'; fi
pass
case_name=distribution-preserves-shared-vm
test "$(ls -di "$root/panack-vm" | awk '{ print $1 }')" = "$shared_vm_inode" || fail 'distribution replaced shared VM'
equal_files "$root/panack-vm" "$work/shared-vm-bytes"
pass
