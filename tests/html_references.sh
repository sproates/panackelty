#!/bin/sh
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-references.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
node scripts/generate_html_entities.cjs --check
cp src/html/references.panack src/html/entities.panack src/html/diagnostics.panack "$work/"
node tests/html_references_generate.cjs tests/fixtures/html_references/entities.json > "$work/main.panack"
"$panack" "$work/main.panack" > "$work/source.out"
grep -qx 'HTML reference corpus: 4462, failures: 0' "$work/source.out"
"$panack" compile "$work/main.panack" -o "$work/corpus.bc" > /dev/null
"$vm" check "$work/corpus.bc" > /dev/null
"$panack" run "$work/corpus.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
# Expected characters derive from codepoints, independently of the generated table.
node - "$work/wrong.json" <<'JS'
const fs = require('node:fs');
const data = JSON.parse(fs.readFileSync('tests/fixtures/html_references/entities.json', 'utf8'));
data['&amp;'].codepoints = [88];
fs.writeFileSync(process.argv[2], JSON.stringify(data));
JS
node tests/html_references_generate.cjs "$work/wrong.json" > "$work/wrong.panack"
if "$panack" "$work/wrong.panack" > "$work/wrong.out"; then
  echo 'Reference oracle accepted a deliberately wrong expected value' >&2
  exit 1
fi
grep -qx 'HTML reference corpus: 4462, failures: 2' "$work/wrong.out"
printf '%s\n' 'HTML references: 2231 names in text and attribute contexts passed in source and saved v10.'
