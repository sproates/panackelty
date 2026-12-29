#!/bin/sh
# Check explicit bundle selection, unchanged fallback and failure propagation.
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-validation-test.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
cat > "$work/command" <<'SH'
#!/bin/sh
printf '%s\n' "$@" > "$HTML_VALIDATION_ARGUMENTS"
exit "${HTML_VALIDATION_STATUS:-0}"
SH
chmod +x "$work/command"
export HTML_VALIDATION_ARGUMENTS="$work/arguments"
panack=$work/command
. tests/html_validation.sh
unset PANACK_HTML_VALIDATION_BYTECODE
html_test_source html_end_tags
printf '%s\n' tests/html_end_tags.panack > "$work/expected"
cmp "$work/expected" "$work/arguments"
html_test_compile html_document "$work/output.bc"
printf '%s\n' compile packages/html/src/document_test.panack -o "$work/output.bc" > "$work/expected"
cmp "$work/expected" "$work/arguments"
html_test_saved html_end_tags "$work/output.bc"
printf '%s\n' run "$work/output.bc" > "$work/expected"
cmp "$work/expected" "$work/arguments"

html_test_source generate_html_entities --check
printf '%s\n' scripts/generate_html_entities.panack --check > "$work/expected"
cmp "$work/expected" "$work/arguments"
html_test_compile generate_html_entities "$work/generate.bc"
printf '%s\n' compile scripts/generate_html_entities.panack -o "$work/generate.bc" > "$work/expected"
cmp "$work/expected" "$work/arguments"

export PANACK_HTML_VALIDATION_BYTECODE="$work/prepared bundle.bc"
printf 'prepared bytecode\n' > "$PANACK_HTML_VALIDATION_BYTECODE"
# Every registered CLI case has exactly one selector and import. The native-only
# ownership entry is exercised by html_handle_values.sh. Unregistered native
# fixtures stay standalone; corpus mutation arguments reach the selected runner.
sed -n 's/^  .*arguments\[0\] == "\([^"]*\)".*/\1/p' tests/html_validation.panack > "$work/names"
test "$(wc -l < "$work/names" | tr -d ' ')" = 53
test "$(sort -u "$work/names" | wc -l | tr -d ' ')" = 53
while IFS= read -r name; do
    html_bundled "$name"
    grep -q " as $name$" tests/html_validation.panack
    html_test_source "$name"
    printf '%s\n' tests/html_validation.panack "$name" > "$work/expected"
    cmp "$work/expected" "$work/arguments"
    html_test_compile "$name" "$work/copied.bc"
    cmp "$PANACK_HTML_VALIDATION_BYTECODE" "$work/copied.bc"
    html_test_saved "$name" "$work/copied.bc"
    printf '%s\n' run "$work/copied.bc" "$name" > "$work/expected"
    cmp "$work/expected" "$work/arguments"
done < "$work/names"
for name in html_handle_ownership unknown; do
    if html_bundled "$name"; then exit 1; fi
    html_test_source "$name"
    printf '%s\n' "tests/$name.panack" > "$work/expected"
    cmp "$work/expected" "$work/arguments"
done
html_test source html_doctype_corpus --wrong
printf '%s\n' tests/html_validation.panack html_doctype_corpus --wrong > "$work/expected"
cmp "$work/expected" "$work/arguments"
html_test saved html_identifiers "$work/copied.bc" wrong-oracle
printf '%s\n' run "$work/copied.bc" html_identifiers wrong-oracle > "$work/expected"
cmp "$work/expected" "$work/arguments"
html_test source html_topology_profile map 32 --wrong
printf '%s\n' tests/html_validation.panack html_topology_profile map 32 --wrong > "$work/expected"
cmp "$work/expected" "$work/arguments"
html_test saved html_extended_corpus "$work/copied.bc" --wrong-fragment
printf '%s\n' run "$work/copied.bc" html_extended_corpus --wrong-fragment > "$work/expected"
cmp "$work/expected" "$work/arguments"
export HTML_VALIDATION_STATUS=7
status=0
html_test_source html_end_tags || status=$?
test "$status" = 7
status=0
html_test_saved html_end_tags "$work/copied.bc" || status=$?
test "$status" = 7
rm "$PANACK_HTML_VALIDATION_BYTECODE"
if html_test_compile html_end_tags "$work/copied.bc" 2> "$work/error"; then exit 1; fi
test -s "$work/error"
printf '%s\n' 'HTML validation: complete selector inventory, prepared artifacts, standalone fallback and failures checked.'
