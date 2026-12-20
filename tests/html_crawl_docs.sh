#!/bin/sh
# Focused acceptance of the complete Markdown programs, not the compiler suite.
set -eu
mkdir -p build
work=$(mktemp -d "$PWD/build/html-crawl-docs.XXXXXX")
server=
cleanup() {
  status=$?
  if [ -n "$server" ]; then kill "$server" 2>/dev/null || :; wait "$server" 2>/dev/null || :; fi
  if [ "$status" -ne 0 ]; then
    for log in "$work"/*.log "$work"/*.err; do
      [ ! -f "$log" ] || tail -30 "$log" >&2
    done
  fi
  rm -rf "$work"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
for project in page-links site-titles; do
  ./bin/panack init "$work/$project" > "$work/$project-init.log"
  ./bin/panack deps add html --path "$PWD/packages/html" --project "$work/$project/panack.json" > "$work/$project-deps.log"
done
./bin/panack deps add crawl --path "$PWD/packages/crawl" --project "$work/site-titles/panack.json" > "$work/crawl-deps.log"
# Extract only explicitly marked complete programs. Other reference snippets
# intentionally rely on surrounding declarations and are reviewed separately.
awk '/<!-- example:html-links -->/{selected=1;next} selected && /^```panack/{code=1;next} code && /^```/{exit} code{print}' docs/guides/HTML_EXTRACTION.md > "$work/page-links/src/main.panack"
awk '/<!-- example:site-titles -->/{selected=1;next} selected && /^```panack/{code=1;next} code && /^```/{exit} code{print}' docs/guides/CRAWLING.md > "$work/site-titles/src/main.panack"
test -s "$work/page-links/src/main.panack"
test -s "$work/site-titles/src/main.panack"
./bin/panack compile --project "$work/page-links/panack.json" -o "$work/links.bc" > "$work/compile-links.log" 2>&1
./panack-vm check "$work/links.bc"
./bin/panack compile --project "$work/site-titles/panack.json" -o "$work/crawl.bc" > "$work/compile-crawl.log" 2>&1
./panack-vm check "$work/crawl.bc"
mkdir "$work/pages"
printf '<!doctype html><h1>Stationery</h1><a href="/notebook">Notebook</a><a href="/writing">Pen &amp; pencil</a>\n' > "$work/page.html"
printf 'Notebook: /notebook\nPen & pencil: /writing\n' > "$work/links.expected"
for mode in source saved; do
  if [ "$mode" = source ]; then ./bin/panack run --project "$work/page-links/panack.json" "$work/page.html" > "$work/links.$mode"
  else ./bin/panack run "$work/links.bc" "$work/page.html" > "$work/links.$mode"; fi
  cmp "$work/links.expected" "$work/links.$mode"
done
printf '<!doctype html><h1>No links</h1>\n' > "$work/empty.html"
./bin/panack run "$work/links.bc" "$work/empty.html" > "$work/empty.out"
test ! -s "$work/empty.out"
printf '\377' > "$work/bad.html"
status=0
./bin/panack run "$work/links.bc" "$work/bad.html" > "$work/bad.out" 2> "$work/bad.err" || status=$?
test "$status" = 1
test ! -s "$work/bad.out"
grep -qx 'Input must be UTF-8' "$work/bad.err"
printf '<!doctype html><h1>Home</h1><a href="/about.html">About</a>\n' > "$work/pages/index.html"
printf '<!doctype html><h1>About</h1><a href="/index.html">Home</a>\n' > "$work/pages/about.html"
printf 'User-agent: *\nAllow: /\n' > "$work/pages/robots.txt"
port=$(build/vm/http_client port)
./bin/panack http-server --root "$work/pages" --port "$port" > "$work/server.out" 2> "$work/server.err" &
server=$!
for attempt in 1 2 3 4 5 6 7 8 9 10; do
  if curl -fsS "http://127.0.0.1:$port/index.html" > /dev/null 2>&1; then break; fi
  sleep 0.1
done
base=http://127.0.0.1:$port
printf '%s/about.html: About\n%s/index.html: Home\n' "$base" "$base" > "$work/crawl.expected"
for mode in source saved; do
  if [ "$mode" = source ]; then ./bin/panack run --project "$work/site-titles/panack.json" "$base/index.html" > "$work/crawl.$mode" 2> "$work/crawl.$mode.err"
  else ./bin/panack run "$work/crawl.bc" "$base/index.html" > "$work/crawl.$mode" 2> "$work/crawl.$mode.err"; fi
  LC_ALL=C sort "$work/crawl.$mode" > "$work/crawl.sorted"
  cmp "$work/crawl.expected" "$work/crawl.sorted"
  test ! -s "$work/crawl.$mode.err"
done
printf 'User-agent: *\nDisallow: /about.html\n' > "$work/pages/robots.txt"
./bin/panack run "$work/crawl.bc" "$base/index.html" > "$work/robots.out" 2> "$work/robots.err"
printf '%s/index.html: Home\n' "$base" > "$work/robots.expected"
cmp "$work/robots.expected" "$work/robots.out"
test ! -s "$work/robots.err"
status=0
./bin/panack run "$work/crawl.bc" bad-url > "$work/url.out" 2> "$work/url.err" || status=$?
test "$status" = 1
test ! -s "$work/url.out"
printf '%s\n' 'Guide source/saved execution, duplicate discovery, robots skip and invalid input passed.'
