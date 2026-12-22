#!/bin/sh
set -eu
case "${1:-all}" in
    all|html_end_tags|html_formatting|html_adoption|html_markers|html_tables|html_foster|html_forms|html_select|html_body|html_generic|html_head_recovery|html_wrappers|html_select_profile|html_foster_profile|html_table_profile|html_formatting_profile) ;;
    *) echo 'unknown recovery case' >&2; exit 2 ;;
esac
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-end.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
case "${1:-all}" in
all|html_end_tags)
html_test_source html_end_tags > "$work/source.out"
html_test_compile html_end_tags "$work/end.bc" > /dev/null
"$vm" check "$work/end.bc" > /dev/null
html_test_saved html_end_tags "$work/end.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
grep -qx 'tests: 60, failures: 0' "$work/source.out"
;;
esac
case "${1:-all}" in
all|html_formatting)
html_test_source html_formatting > "$work/format-source.out"
html_test_compile html_formatting "$work/format.bc" > /dev/null
"$vm" check "$work/format.bc" > /dev/null
html_test_saved html_formatting "$work/format.bc" > "$work/format-saved.out"
cmp "$work/format-source.out" "$work/format-saved.out"
grep -qx 'tests: 10, failures: 0' "$work/format-source.out"
;;
esac
case "${1:-all}" in
all|html_adoption)
html_test_source html_adoption > "$work/adoption-source.out"
html_test_compile html_adoption "$work/adoption.bc" > /dev/null
"$vm" check "$work/adoption.bc" > /dev/null
html_test_saved html_adoption "$work/adoption.bc" > "$work/adoption-saved.out"
cmp "$work/adoption-source.out" "$work/adoption-saved.out"
grep -qx 'tests: 6, failures: 0' "$work/adoption-source.out"
;;
esac
case "${1:-all}" in
all|html_markers)
html_test_source html_markers > "$work/marker-source.out"
html_test_compile html_markers "$work/marker.bc" > /dev/null
"$vm" check "$work/marker.bc" > /dev/null
html_test_saved html_markers "$work/marker.bc" > "$work/marker-saved.out"
cmp "$work/marker-source.out" "$work/marker-saved.out"
grep -qx 'tests: 7, failures: 0' "$work/marker-source.out"
;;
esac
case "${1:-all}" in
all|html_tables)
html_test_source html_tables > "$work/table-source.out"
html_test_compile html_tables "$work/table.bc" > /dev/null
"$vm" check "$work/table.bc" > /dev/null
html_test_saved html_tables "$work/table.bc" > "$work/table-saved.out"
cmp "$work/table-source.out" "$work/table-saved.out"
grep -qx 'tests: 8, failures: 0' "$work/table-source.out"
;;
esac
case "${1:-all}" in
all|html_foster)
html_test_source html_foster > "$work/foster-source.out"
html_test_compile html_foster "$work/foster.bc" > /dev/null
"$vm" check "$work/foster.bc" > /dev/null
html_test_saved html_foster "$work/foster.bc" > "$work/foster-saved.out"
cmp "$work/foster-source.out" "$work/foster-saved.out"
grep -qx 'tests: 6, failures: 0' "$work/foster-source.out"
;;
esac
case "${1:-all}" in
all|html_forms)
html_test_source html_forms > "$work/forms-source.out"
html_test_compile html_forms "$work/forms.bc" > /dev/null
"$vm" check "$work/forms.bc" > /dev/null
html_test_saved html_forms "$work/forms.bc" > "$work/forms-saved.out"
cmp "$work/forms-source.out" "$work/forms-saved.out"
grep -qx 'tests: 7, failures: 0' "$work/forms-source.out"
;;
esac
case "${1:-all}" in
all|html_select)
html_test_source html_select > "$work/select-source.out"
html_test_compile html_select "$work/select.bc" > /dev/null
"$vm" check "$work/select.bc" > /dev/null
html_test_saved html_select "$work/select.bc" > "$work/select-saved.out"
cmp "$work/select-source.out" "$work/select-saved.out"
grep -qx 'tests: 8, failures: 0' "$work/select-source.out"
;;
esac
case "${1:-all}" in
all|html_body)
html_test_source html_body > "$work/body-source.out"
html_test_compile html_body "$work/body.bc" > /dev/null
"$vm" check "$work/body.bc" > /dev/null
html_test_saved html_body "$work/body.bc" > "$work/body-saved.out"
cmp "$work/body-source.out" "$work/body-saved.out"
grep -qx 'tests: 10, failures: 0' "$work/body-source.out"
;;
esac
case "${1:-all}" in
all|html_generic)
html_test_source html_generic > "$work/generic-source.out"
html_test_compile html_generic "$work/generic.bc" > /dev/null
"$vm" check "$work/generic.bc" > /dev/null
html_test_saved html_generic "$work/generic.bc" > "$work/generic-saved.out"
cmp "$work/generic-source.out" "$work/generic-saved.out"
grep -qx 'tests: 7, failures: 0' "$work/generic-source.out"
;;
esac
case "${1:-all}" in
all|html_head_recovery)
html_test_source html_head_recovery > "$work/head-source.out"
html_test_compile html_head_recovery "$work/head.bc" > /dev/null
"$vm" check "$work/head.bc" > /dev/null
html_test_saved html_head_recovery "$work/head.bc" > "$work/head-saved.out"
cmp "$work/head-source.out" "$work/head-saved.out"
grep -qx 'tests: 10, failures: 0' "$work/head-source.out"
;;
esac
case "${1:-all}" in
all|html_wrappers)
html_test_source html_wrappers > "$work/wrapper-source.out"
html_test_compile html_wrappers "$work/wrapper.bc" > /dev/null
"$vm" check "$work/wrapper.bc" > /dev/null
html_test_saved html_wrappers "$work/wrapper.bc" > "$work/wrapper-saved.out"
cmp "$work/wrapper-source.out" "$work/wrapper-saved.out"
grep -qx 'tests: 10, failures: 0' "$work/wrapper-source.out"
;;
esac
case "${1:-all}" in
all|html_select_profile)
html_test_compile html_select_profile "$work/select-profile.bc" > /dev/null
"$vm" check "$work/select-profile.bc" > /dev/null
html_test_source html_select_profile > "$work/select-profile-source.csv"
html_test_saved html_select_profile "$work/select-profile.bc" > "$work/select-profile-saved.csv"
cut -d, -f1-3,5-6 "$work/select-profile-source.csv" > "$work/select-source-shape.csv"
cut -d, -f1-3,5-6 "$work/select-profile-saved.csv" > "$work/select-saved-shape.csv"
cmp "$work/select-source-shape.csv" "$work/select-saved-shape.csv"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- source html_select_profile; else set -- saved html_select_profile "$work/select-profile.bc"; fi
  if html_test "$@" --wrong > "$work/select-wrong.out" 2> "$work/select-wrong.err"; then
    echo 'Mutated select oracle unexpectedly passed' >&2; exit 1
  fi
  grep -qx 'Select tree oracle mismatch' "$work/select-wrong.err"
done
;;
esac
case "${1:-all}" in
all|html_foster_profile)
html_test_compile html_foster_profile "$work/foster-profile.bc" > /dev/null
"$vm" check "$work/foster-profile.bc" > /dev/null
html_test_source html_foster_profile > "$work/foster-profile-source.csv"
html_test_saved html_foster_profile "$work/foster-profile.bc" > "$work/foster-profile-saved.csv"
cut -d, -f1-3,5-6 "$work/foster-profile-source.csv" > "$work/foster-source-shape.csv"
cut -d, -f1-3,5-6 "$work/foster-profile-saved.csv" > "$work/foster-saved-shape.csv"
cmp "$work/foster-source-shape.csv" "$work/foster-saved-shape.csv"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- source html_foster_profile; else set -- saved html_foster_profile "$work/foster-profile.bc"; fi
  if html_test "$@" --wrong > "$work/foster-wrong.out" 2> "$work/foster-wrong.err"; then
    echo 'Mutated foster oracle unexpectedly passed' >&2; exit 1
  fi
  grep -qx 'Foster tree oracle mismatch' "$work/foster-wrong.err"
done
;;
esac
case "${1:-all}" in
all|html_table_profile)
html_test_compile html_table_profile "$work/table-profile.bc" > /dev/null
"$vm" check "$work/table-profile.bc" > /dev/null
html_test_source html_table_profile > "$work/table-profile-source.csv"
html_test_saved html_table_profile "$work/table-profile.bc" > "$work/table-profile-saved.csv"
cut -d, -f1-3,5-6 "$work/table-profile-source.csv" > "$work/table-source-shape.csv"
cut -d, -f1-3,5-6 "$work/table-profile-saved.csv" > "$work/table-saved-shape.csv"
cmp "$work/table-source-shape.csv" "$work/table-saved-shape.csv"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- source html_table_profile; else set -- saved html_table_profile "$work/table-profile.bc"; fi
  if html_test "$@" --wrong > "$work/table-wrong.out" 2> "$work/table-wrong.err"; then
    echo 'Mutated table oracle unexpectedly passed' >&2; exit 1
  fi
  grep -qx 'Table tree oracle mismatch' "$work/table-wrong.err"
done
;;
esac
case "${1:-all}" in
all|html_formatting_profile)
html_test_compile html_formatting_profile "$work/profile.bc" > /dev/null
"$vm" check "$work/profile.bc" > /dev/null
html_test_source html_formatting_profile > "$work/profile-source.csv"
html_test_saved html_formatting_profile "$work/profile.bc" > "$work/profile-saved.csv"
cut -d, -f1-3,5-6 "$work/profile-source.csv" > "$work/source-shape.csv"
cut -d, -f1-3,5-6 "$work/profile-saved.csv" > "$work/saved-shape.csv"
cmp "$work/source-shape.csv" "$work/saved-shape.csv"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- source html_formatting_profile; else set -- saved html_formatting_profile "$work/profile.bc"; fi
  if html_test "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated formatting oracle unexpectedly passed' >&2; exit 1
  fi
  grep -qx 'Formatting tree oracle mismatch' "$work/wrong.err"
done
;;
esac
