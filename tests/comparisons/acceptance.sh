#!/bin/sh
# Optional external comparison. Native artifacts are explicit inputs, not rebuilt here.
set -eu
export PYTHONDONTWRITEBYTECODE=1
export PYTHONOPTIMIZE=0
: "${PANACK_COMPARE_PYTHON:?Set this to Python in the pinned comparison environment}"
[ "$#" -eq 3 ] || { echo 'Usage: acceptance.sh SECTIONS.bc CATALOGUE.bc SERVER.bc' >&2; exit 2; }
sections=$1
catalogue=$2
server=$3
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
python=$PANACK_COMPARE_PYTHON
work=$(mktemp -d "$PWD/build/html-comparative-results.XXXXXX")
peer=
cleanup() {
  if [ -n "$peer" ]; then kill -KILL "$peer" 2>/dev/null || :; wait "$peer" 2>/dev/null || :; fi
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
mkdir "$work/fixtures"
for artifact in "$sections" "$catalogue" "$server"; do "$vm" check "$artifact" > /dev/null; done
shasum -a 256 "$sections" "$catalogue" "$server" "$vm" > "$work/artifacts.sha256"
"$python" --version > "$work/environment.txt"
"$python" -m pip freeze >> "$work/environment.txt"
"$panack" --version >> "$work/environment.txt"
"$panack" tests/fixtures/html_sections/generate.panack "$work/fixtures" > "$work/generate.out"
printf '\377' > "$work/fixtures/invalid-utf8.html"
"$python" tests/comparisons/sections_compare.py "$work/fixtures" "$panack" "$sections" > "$work/sections.txt"
status=0
"$python" tests/comparisons/sections_compare.py "$work/fixtures" "$panack" "$sections" --wrong > "$work/sections-wrong.out" 2> "$work/sections-wrong.err" || status=$?
[ "$status" -eq 1 ]
grep -q 'Unclassified application differences: .*handbook' "$work/sections-wrong.err"
[ "$(grep -c '^unclassified_difference=.*handbook' "$work/sections-wrong.out")" -eq 4 ]
"$python" tests/comparisons/html_real_sites.py > "$work/real-sites.txt"
ports=${PANACK_HTTP_CLIENT:-build/vm/http_client}
port=$("$ports" port)
base="http://127.0.0.1:$port"
"$panack" run "$server" "$port" > "$work/server.out" 2> "$work/server.err" &
peer=$!
ready=false
for attempt in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
  if curl --silent --fail --max-time 1 "$base/ready" > /dev/null; then ready=true; break; fi
  kill -0 "$peer" 2>/dev/null || { cat "$work/server.err" >&2; exit 1; }
  sleep 0.05
done
[ "$ready" = true ] || { cat "$work/server.err" >&2; exit 1; }
"$python" tests/comparisons/crawl_correctness.py "$base" "$panack" "$catalogue" > "$work/crawl.txt"
status=0
"$python" tests/comparisons/crawl_correctness.py "$base" "$panack" "$catalogue" --wrong > "$work/crawl-wrong.out" 2> "$work/crawl-wrong.err" || status=$?
[ "$status" -eq 1 ]
grep -q 'Record oracle mismatch' "$work/crawl-wrong.err"
[ "$(grep -c '^record_mismatch=' "$work/crawl-wrong.out")" -eq 2 ]
printf 'Comparative acceptance passed; results: %s\n' "$work"
