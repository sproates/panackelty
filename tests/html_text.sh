#!/bin/sh
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-text.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
export PANACKELTY_BOOTSTRAP_ROOT=$PWD
html_test_source html_text_corpus > "$work/source.out"
grep -qx 'HTML text corpus: 14 accepted, 0 explicit unsupported, 10 inapplicable states, failures: 0' "$work/source.out"
html_test_compile html_text_corpus "$work/corpus.bc" > /dev/null
"$vm" check "$work/corpus.bc" > /dev/null
html_test_saved html_text_corpus "$work/corpus.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
if html_test_saved html_text_corpus "$work/corpus.bc" --wrong > "$work/wrong.out"; then
  echo 'Text corpus accepted a deliberately wrong expectation' >&2
  exit 1
fi
grep -qx 'HTML text corpus: 14 accepted, 0 explicit unsupported, 10 inapplicable states, failures: 1' "$work/wrong.out"
cat "$work/source.out"

# Run batching and prepared navigation have independent boundary/budget oracles.
html_test_source html_pipeline > "$work/pipeline-source.out" || { cat "$work/pipeline-source.out"; exit 1; }
grep -qx 'tests: 5, failures: 0' "$work/pipeline-source.out"
html_test_compile html_pipeline "$work/pipeline.bc" > /dev/null
"$vm" check "$work/pipeline.bc" > /dev/null
html_test_saved html_pipeline "$work/pipeline.bc" > "$work/pipeline-saved.out"
cmp "$work/pipeline-source.out" "$work/pipeline-saved.out"
cat "$work/pipeline-source.out"
