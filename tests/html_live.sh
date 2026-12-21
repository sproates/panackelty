#!/bin/sh
# A source workflow and the complete saved-v10 matrix through both public packages.
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "$PWD/build/html-live-check.XXXXXX")
peer=
cleanup() {
  if [ -n "$peer" ]; then kill "$peer" 2>/dev/null || :; wait "$peer" 2>/dev/null || :; fi
  rm -r "$work"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
PANACKELTY_COMPILE_CACHE_DIR=$work/cache
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
ports=${PANACK_HTTP_CLIENT:-build/vm/http_client}
project=examples/html/extract_url/panack.json
"$panack" compile --project "$project" -o "$work/client.bc" > /dev/null
"$panack" compile --project tests/fixtures/html_live/panack.json -o "$work/server.bc" > /dev/null
"$vm" check "$work/client.bc" > /dev/null
"$vm" check "$work/server.bc" > /dev/null
port=$("$ports" port)
"$panack" run "$work/server.bc" "$port" > "$work/server.out" 2> "$work/server.err" &
peer=$!
ready=false
for attempt in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
  if curl --silent --fail --max-time 1 "http://127.0.0.1:$port/ready" > "$work/ready"; then ready=true; break; fi
  kill -0 "$peer" 2>/dev/null || { cat "$work/server.err"; exit 1; }
  sleep 0.05
done
[ "$ready" = true ] || { cat "$work/server.err"; exit 1; }
grep -qx ready "$work/ready"
# Compile once for the error matrix. Recompiling the identical project for each
# argument adds no coverage; retain one complete source workflow and compare it.
"$panack" run --project "$project" "http://127.0.0.1:$port/page" '.price' > "$work/source.out" 2> "$work/source.err"
test ! -s "$work/source.err"
printf '£12 & delivery\n€8 today\n' > "$work/source.expected"
cmp "$work/source.expected" "$work/source.out"
for scenario in page absent full exact over redirect missing invalid many large overlap selector url usage; do
  path=$scenario
  selector='.price'
  expected_status=1
  case "$scenario" in
    page) expected_status=0; printf '£12 & delivery\n€8 today\n' > "$work/expected" ;;
    absent) path=page; selector='.absent'; expected_status=0; : > "$work/expected" ;;
    full) selector=p; expected_status=0; awk 'BEGIN { for (i=0;i<256;i++) print "x" }' > "$work/expected" ;;
    exact) selector='div, p'; expected_status=0; awk 'BEGIN { for (j=0;j<2;j++) { for (i=0;i<16383;i++) printf "λ"; print "a" } }' > "$work/expected" ;;
    over) selector='div, p'; printf '%s\n' 'Extracted text exceeds 65536 bytes' > "$work/expected" ;;
    redirect) printf '%s\n' 'HTTP 302: expected a successful response; redirects are not followed' > "$work/expected" ;;
    missing) printf '%s\n' 'HTTP 404: expected a successful response; redirects are not followed' > "$work/expected" ;;
    invalid) printf '%s\n' 'Response must be UTF-8' > "$work/expected" ;;
    many) selector=p ;;
    large) selector=p ;;
    overlap) selector='div, p'; printf '%s\n' 'Extracted text exceeds 65536 bytes' > "$work/expected" ;;
    selector) path=page; selector='[' ;;
    url) : ;;
    usage) expected_status=2; printf '%s\n' 'Usage: extract_url URL SELECTOR' > "$work/expected" ;;
  esac
  set -- run "$work/client.bc"
  if [ "$scenario" = url ]; then set -- "$@" 'http://user@localhost/' "$selector"
  elif [ "$scenario" != usage ]; then set -- "$@" "http://127.0.0.1:$port/$path" "$selector"; fi
  status=0
  "$panack" "$@" > "$work/out" 2> "$work/err" || status=$?
  if [ "$status" != "$expected_status" ]; then cat "$work/out" "$work/err"; echo "$scenario: expected $expected_status, got $status" >&2; exit 1; fi
  if [ "$status" = 0 ]; then cmp "$work/expected" "$work/out"; test ! -s "$work/err"
  else
    test ! -s "$work/out"
    case "$scenario" in
      many) grep -q 'result limit' "$work/err" ;;
      large) grep -q 'body' "$work/err" ;;
      selector) grep -q '^Query at byte ' "$work/err" ;;
      url) grep -q 'userinfo' "$work/err" ;;
      *) cmp "$work/expected" "$work/err" ;;
    esac
  fi
  if [ "$scenario" = page ]; then cmp "$work/source.out" "$work/out"; fi
done
printf '%s\n' 'Live HTML extraction: source workflow and 14 saved-v10 cases passed through the local Panackelty HTTP server.'
