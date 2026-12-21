#!/bin/sh
# Exercise orchestration without recompiling the programs it launches.
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-check-runner.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir "$work/bin"
cat > "$work/bin/sh" <<'SH'
#!/bin/sh
printf '%s\n' "$1" >> "$HTML_CHECK_LOG"
if [ "$1" = "${HTML_CHECK_FAIL:-}" ]; then exit 7; fi
exit 0
SH
chmod +x "$work/bin/sh"
PATH="$work/bin:$PATH"
HTML_CHECK_LOG="$work/calls"
export PATH HTML_CHECK_LOG
make -f tests/html_check.mk -j4 OUTPUT="$work/success with spaces" > "$work/success.out" 2>&1
sort "$work/calls" > "$work/actual"
cat > "$work/expected" <<'EXPECTED'
tests/html_attributes.sh
tests/html_check_runner.sh
tests/html_document.sh
tests/html_end_tags.sh
tests/html_open.sh
tests/html_page_structure.sh
tests/html_references.sh
tests/html_script.sh
tests/html_source_coverage.sh
tests/html_text.sh
tests/html_tokenizer.sh
tests/html_topology.sh
tests/html_tree.sh
EXPECTED
cmp "$work/expected" "$work/actual"
for failing in html_check_runner html_source_coverage html_document html_end_tags html_references; do
  : > "$work/calls"
  if HTML_CHECK_FAIL="tests/$failing.sh" make -f tests/html_check.mk -j4 OUTPUT="$work/$failing" > "$work/failure.out" 2>&1; then
    echo "HTML validation concealed failure in $failing" >&2
    exit 1
  fi
  grep -qx "tests/$failing.sh" "$work/calls"
  if [ "$failing" = html_references ] && grep -qx tests/html_text.sh "$work/calls"; then
    echo 'Core group continued after failure' >&2
    exit 1
  fi
done
: > "$work/calls"
if make -f tests/html_check.mk -j4 OUTPUT="$work/success with spaces" > "$work/existing.out" 2>&1; then
  echo 'HTML validation reused an existing output directory' >&2
  exit 1
fi
test ! -s "$work/calls"
printf '%s\n' 'HTML validation orchestration: unique groups, failure propagation and output isolation passed.'
