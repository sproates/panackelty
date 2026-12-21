#!/bin/sh
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-comments.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
"$panack" packages/html/src/comment_test.panack > "$work/unit-source.out"
grep -qx 'tests: 40, failures: 0' "$work/unit-source.out"
"$panack" compile packages/html/src/comment_test.panack -o "$work/unit.bc" > /dev/null
"$vm" check "$work/unit.bc" > /dev/null
"$panack" run "$work/unit.bc" > "$work/unit-bytecode.out"
cmp "$work/unit-source.out" "$work/unit-bytecode.out"
cp packages/html/src/comment.panack packages/html/src/diagnostics.panack "$work/"
node tests/html_tokenizer_generate.cjs tests/fixtures/html_tokenizer/comments.json > "$work/main.panack"
"$panack" "$work/main.panack" > "$work/corpus-source.out"
grep -qx 'HTML comment corpus: 198, failures: 0' "$work/corpus-source.out"
"$panack" compile "$work/main.panack" -o "$work/corpus.bc" > /dev/null
"$vm" check "$work/corpus.bc" > /dev/null
"$panack" run "$work/corpus.bc" > "$work/corpus-bytecode.out"
cmp "$work/corpus-source.out" "$work/corpus-bytecode.out"
# Prove the fixture comparison detects an incorrect expected token.
node - "$work/wrong.json" <<'JS'
const fs = require('node:fs');
const fixture = JSON.parse(fs.readFileSync('tests/fixtures/html_tokenizer/comments.json', 'utf8'));
fixture.cases[0].output[0][1] += 'wrong expectation';
fs.writeFileSync(process.argv[2], JSON.stringify(fixture));
JS
node tests/html_tokenizer_generate.cjs "$work/wrong.json" > "$work/wrong.panack"
if "$panack" "$work/wrong.panack" > "$work/wrong.out"; then
    echo 'HTML corpus oracle accepted a deliberately wrong expected comment' >&2
    exit 1
fi
grep -qx 'HTML comment corpus: 198, failures: 1' "$work/wrong.out"
printf '%s\n' 'HTML tokenizer: 40 focused checks and 198 pinned comment cases passed in source and saved v10.'
