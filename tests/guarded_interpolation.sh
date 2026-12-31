#!/bin/sh
# Focused GAP-008 acceptance against compiler sources and an installed candidate.
set -eu
make compiler package-tool
root=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-guarded-interpolation.XXXXXX")
trap 'rc=$?; if [ "$rc" != 0 ]; then cat "$work/error" "$work/actual" 2>/dev/null >&2 || :; fi; rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
prefix="$work/tool with spaces"
mkdir -p "$prefix/bin" "$prefix/libexec/panackelty" "$prefix/share/panackelty"
cp bin/panack "$prefix/bin/"
cp panack-vm "$prefix/libexec/panackelty/"
cp VERSION "$prefix/share/panackelty/"
cp build/compiler/candidate.bc "$prefix/share/panackelty/compiler-v10.bc"
cp build/tools/panack-packages.bc "$prefix/share/panackelty/panack-packages-v1.bc"
cp -R src/stdlib "$prefix/share/panackelty/"
panack="$prefix/bin/panack"
unset PANACKELTY_BOOTSTRAP_ROOT PANACK_TEST_COMPILER
for name in port scalars; do
  cp "tests/fixtures/guarded_interpolation/$name.panack" "$work/$name.panack"
  "$panack" check "$work/$name.panack" > "$work/check" 2> "$work/error"
  "$panack" run "$work/$name.panack" > "$work/source" 2> "$work/error"
  cmp "tests/fixtures/guarded_interpolation/$name.stdout" "$work/source"
  "$panack" compile "$work/$name.panack" -o "$work/$name.bc" > "$work/compile" 2> "$work/error"
  "$prefix/libexec/panackelty/panack-vm" check "$work/$name.bc" > "$work/check"
  rm "$work/$name.panack"
  "$panack" run "$work/$name.bc" > "$work/saved" 2> "$work/error"
  cmp "tests/fixtures/guarded_interpolation/$name.stdout" "$work/saved"
  printf 'PASS guarded interpolation source/saved %s\n' "$name"
done
for name in invalid_guard non_scalar unresolved; do
  status=0
  "$panack" compile "$root/tests/fixtures/guarded_interpolation/$name.panack" -o "$work/rejected.bc" > "$work/output" 2> "$work/error" || status=$?
  test "$status" = 1
  test ! -e "$work/rejected.bc"
  case "$name" in
    invalid_guard) diagnostic='function is not completely checked for identity emission: main' ;;
    non_scalar) diagnostic='interpolation requires a scalar local, got non_scalar.panack:Box' ;;
    unresolved) diagnostic='unknown interpolation local missing' ;;
  esac
  grep -Fq "$diagnostic" "$work/error"
  printf 'PASS guarded interpolation rejection %s\n' "$name"
done
# These suites compile the edited checker itself, independently of the candidate.
sh tests/run_probe.sh tests/runner/compiler_module_bindings_unit.panack
sh tests/run_probe.sh tests/runner/compiler_checker_unit.panack
for suite in cli_explanations cli_explanations_proofs; do
  source="tests/functional/cases/$suite/main.panack"
  if [ -f "tests/functional/cases/$suite/source.path" ]; then
    source=$(cat "tests/functional/cases/$suite/source.path")
  fi
  sh tests/run_probe.sh --compile "$source" "$work/$suite.bc"
  if [ "$suite" = cli_explanations ]; then
    (cd "$prefix"; "$prefix/libexec/panackelty/panack-vm" run "$work/$suite.bc") > "$work/actual"
  else
    # The proofs suite deliberately tests an unconfigured embedded seed from
    # the source checkout; its ordinary calls explicitly use the candidate.
    PANACK_TEST_COMPILER="$root/build/compiler/candidate.bc" PANACKELTY_VM_PATH="$root/panack-vm" \
      PANACKELTY_STDLIB_PATH="$root/src/stdlib" ./panack-vm run "$work/$suite.bc" > "$work/actual"
  fi
  cmp "tests/functional/cases/$suite/expected.stdout" "$work/actual"
  printf 'PASS candidate explanations %s\n' "$suite"
done
