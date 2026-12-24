#!/bin/sh
# Independent source release. All language operations use the supplied runtime;
# this script never builds a compiler, VM, native archive or macOS installer.
set -eu
export LC_ALL=C
fail() { printf 'HTTP release: %s\n' "$*" >&2; exit 1; }
[ "$#" = 6 ] || fail 'expected prepare|check|publish RUNTIME VERSION TOOLCHAIN COMMIT DIRECTORY'
operation=$1 runtime=$2 version=$3 toolchain=$4 commit=$5 output=$6
case "$operation" in prepare|check|publish) ;; *) fail 'unknown operation' ;; esac
case "$runtime:$output" in /*:/*) ;; *) fail 'runtime and output must be absolute paths' ;; esac
vm=$runtime/libexec/panackelty/panack-vm
packages=$runtime/share/panackelty/panack-packages-v1.bc
compiler=$runtime/share/panackelty/compiler-v10.bc
panack=$runtime/bin/panack
tool() { "$vm" run "$packages" "$@"; }
[ "$(cat "$runtime/share/panackelty/VERSION")" = "$toolchain" ] || fail 'toolchain identity differs'
[ "$(cat "$runtime/share/panackelty/http-command-ownership")" = 1 ] &&
    [ "$(tool app-http-capability)" = 1 ] || fail 'a published ownership-capable toolchain is required'
tool toolchain-compare "$version" "$version" >/dev/null
tool toolchain-compare "$toolchain" "$toolchain" >/dev/null
printf '%s\n' "$commit" | grep -Eq '^[0-9a-f]{40}$' || fail 'source must be a full commit'
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
[ "$(git -C "$root" rev-parse HEAD)" = "$commit" ] || fail 'checkout differs from requested source'
export PANACKELTY_VERSION="$toolchain" PANACKELTY_STDLIB_PATH="$runtime/share/panackelty/stdlib"
export PANACKELTY_VM_PATH="$vm" PANACKELTY_COMPILER_PATH="$compiler"
archive=panack-http-server-$version.tar.gz
tag=http-server-v$version
repo=sproates/panackelty
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-http-release.XXXXXXXX")
pid=
cleanup() { status=$?; if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; fi; rm -r "$work"; exit "$status"; }
trap cleanup 0
trap 'exit 1' HUP INT TERM
hash_file() { value=$(shasum -a 256 "$1"); printf '%s\n' "${value%% *}"; }
provenance() { printf 'schema=1\nsource=%s\nversion=%s\ntoolchain=%s\narchive=%s\nsha256=%s\n' "$commit" "$version" "$toolchain" "$archive" "$digest"; }
if [ "$operation" = prepare ]; then
    [ ! -e "$output" ] && [ ! -L "$output" ] || fail 'output already exists'
    mkdir "$output" "$work/source" "$work/project"
    git -C "$root" archive "$commit" tools/http-server/src packages/static_http/panack.json packages/static_http/src packages/http/panack.json packages/http/src > "$work/source.tar"
    tar -xf "$work/source.tar" -C "$work/source"
    cp -R "$work/source/tools/http-server/src" "$work/project/src"
    mkdir "$work/project/vendor"
    for library in static_http http; do
        cp -R "$work/source/packages/$library" "$work/project/vendor/$library"
        sed -E 's/"toolchain"[[:space:]]*:[[:space:]]*"[^"]*"/"toolchain":"'"$toolchain"'"/g' \
            "$work/project/vendor/$library/panack.json" > "$work/manifest"
        mv "$work/manifest" "$work/project/vendor/$library/panack.json"
    done
    printf '{"schema":1,"package":"panackelty.http_server","version":"%s","language":"modules-v1","toolchain":"%s","source":"src","exports":{},"dependencies":{"static_http":{"path":"vendor/static_http"}},"commands":{"http-server":"main.panack"},"files":["vendor"]}\n' "$version" "$toolchain" > "$work/project/panack.json"
    "$panack" deps lock --project "$work/project/panack.json" >&2
    COPYFILE_DISABLE=1 tar --format ustar -czf "$output/$archive" -C "$work/project" panack.json panack.lock.json src vendor
    digest=$(hash_file "$output/$archive")
    printf '%s  %s\n' "$digest" "$archive" > "$output/$archive.sha256"
    provenance > "$output/provenance.txt"
    printf '%s\n' "$digest"
    exit 0
fi
[ -d "$output" ] && [ ! -L "$output" ] || fail 'asset directory is missing or symlinked'
for file in "$archive" "$archive.sha256" provenance.txt; do
    [ -f "$output/$file" ] && [ ! -L "$output/$file" ] || fail 'asset is missing or symlinked'
done
digest=$(hash_file "$output/$archive")
printf '%s  %s\n' "$digest" "$archive" > "$work/checksum"
cmp -s "$work/checksum" "$output/$archive.sha256" || fail 'archive checksum differs'
provenance > "$work/provenance"
cmp -s "$work/provenance" "$output/provenance.txt" || fail 'release provenance differs'
if [ "$operation" = check ]; then
    tool app-http-extract "$output/$archive" "$work" "$digest" offline > "$work/digest"
    tool app-http-metadata "$work/source" > "$work/metadata"
    [ "$(sed -n '1p' "$work/metadata")" = panackelty.http_server ] &&
        [ "$(sed -n '2p' "$work/metadata")" = "$version" ] &&
        [ "$(sed -n '3p' "$work/metadata")" = "$toolchain" ] || fail 'archive manifest identity differs'
    tool app-http-restore "$work/source" offline >&2
    tool app-http-prepare "$work/source" http-server > "$work/resolved.json"
    "$vm" run "$compiler" compile --resolved-project "$work/resolved.json" -o "$work/server.bc" >&2
    "$vm" check "$work/server.bc" >&2
    # Saved execution must not depend on the publisher source or caller directory.
    mv "$work/source" "$work/source-moved"
    "$vm" run "$work/server.bc" --version > "$work/version"
    grep -Fx 'panackelty-http-server 1' "$work/version" >/dev/null
    "$vm" run "$work/server.bc" --help > "$work/help"
    grep -F -- '--root DIRECTORY' "$work/help" >/dev/null
    mkdir "$work/site"
    printf 'release index' > "$work/site/index.html"
    printf 'a\000b' > "$work/site/binary.txt"
    printf private > "$work/private.txt"
    ln -s ../private.txt "$work/site/outside"
    "${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror "$root/tests/http_client.c" -o "$work/client"
    port=$("$work/client" port)
    "$vm" run "$work/server.bc" --root "$work/site" --port "$port" --no-cache --noindex > "$work/server.log" 2> "$work/server-error.log" & pid=$!
    ready=false
    for attempt in 1 2 3 4 5 6 7 8 9 10; do
        if curl --silent --max-time 2 "http://127.0.0.1:$port/" -o "$work/body"; then ready=true; break; fi
        kill -0 "$pid" || fail 'server exited before readiness'
        sleep 0.1
    done
    "$ready" || fail 'server readiness timeout'
    cmp "$work/site/index.html" "$work/body"
    curl --fail --silent --show-error --max-time 5 -D "$work/headers" "http://127.0.0.1:$port/binary.txt" > "$work/body"
    cmp "$work/site/binary.txt" "$work/body"
    grep -i 'Cache-Control: no-store' "$work/headers" >/dev/null
    grep -i 'X-Robots-Tag: noindex' "$work/headers" >/dev/null
    for pair in 'missing:404' 'outside:404' '%2e%2e/private.txt:400'; do
        status=$(curl --path-as-is --silent --show-error --max-time 5 -o "$work/body" -w '%{http_code}' "http://127.0.0.1:$port/${pair%:*}")
        [ "$status" = "${pair#*:}" ] || fail 'file confinement/status contract differs'
    done
    kill -TERM "$pid"; wait "$pid"; pid=
    [ ! -s "$work/server-error.log" ] || fail 'server reported an error'
    printf 'PASS HTTP source release %s (%s)\n' "$version" "$digest"
    exit 0
fi
# The workflow reaches this operation only after both platform checks. Publication
# is create-only. A partial failure leaves the draft/tag for manual diagnosis.
[ "${GITHUB_REPOSITORY:-}" = "$repo" ] && [ "${GITHUB_REF:-}" = refs/heads/main ] &&
    [ "${GITHUB_EVENT_NAME:-}" = workflow_dispatch ] && [ "${GITHUB_SHA:-}" = "$commit" ] || fail 'publication requires an explicit main workflow dispatch'
[ -n "${HTTP_RELEASE_NOTES:-}" ] && [ "${#HTTP_RELEASE_NOTES}" -le 65536 ] || fail 'provide bounded release notes'
printf '%s\n' "$HTTP_RELEASE_NOTES" > "$work/notes"
absent_remote() {
    if gh api --include "$1" > "$work/response" 2> "$work/api-error"; then fail 'release or tag already exists'; fi
    status=$(awk 'toupper($1) ~ /^HTTP\// {code=$2} END {print code}' "$work/response")
    [ "$status" = 404 ] || fail 'cannot establish that release/tag is absent'
}
absent_remote "repos/$repo/releases/tags/$tag"
absent_remote "repos/$repo/git/ref/tags/$tag"
# Drafts can exist without a Git ref and are not returned by the published-tag
# endpoint. Inspect the authenticated release listing as a separate preflight.
page=1
while :; do
    gh api "repos/$repo/releases?per_page=100&page=$page" \
        --jq '[(length|tostring), (.[] | select(.tag_name == "'"$tag"'") | (.id|tostring))] | .[]' > "$work/list"
    [ "$(wc -l < "$work/list" | tr -d ' ')" = 1 ] || fail 'release or draft already exists'
    count=$(cat "$work/list")
    printf '%s\n' "$count" | grep -Eq '^([0-9]|[1-9][0-9]|100)$' || fail 'invalid release page'
    [ "$count" = 100 ] || break
    [ "$page" -lt 80 ] || fail 'release preflight exceeds 80 pages'
    page=$((page+1))
done
gh api --method POST "repos/$repo/git/refs" -f ref="refs/tags/$tag" -f sha="$commit" > "$work/tag"
[ "$(gh api "repos/$repo/git/ref/tags/$tag" --jq .object.sha)" = "$commit" ] || fail 'created tag does not identify validated source'
# Keep the returned draft id: the tag lookup endpoint describes published releases.
release_id=$(gh api --method POST "repos/$repo/releases" -f tag_name="$tag" -f target_commitish="$commit" \
    -f name="Panackelty HTTP server $version" -F body=@"$work/notes" -F draft=true -F prerelease=true -f make_latest=false --jq .id)
printf '%s\n' "$release_id" | grep -Eq '^[1-9][0-9]*$' || fail 'invalid draft release identity'
for file in "$archive" "$archive.sha256" provenance.txt; do
    gh api --method POST "https://uploads.github.com/repos/$repo/releases/$release_id/assets?name=$file" \
        --header 'Content-Type: application/octet-stream' --input "$output/$file" > "$work/upload"
done
[ "$(gh api "repos/$repo/releases/$release_id" --jq .draft)" = true ] || fail 'release is no longer a draft'
for file in "$archive" "$archive.sha256" provenance.txt; do
    asset_digest=$(gh api "repos/$repo/releases/$release_id/assets" --jq '.[] | select(.name == "'"$file"'") | .digest')
    [ "$asset_digest" = "sha256:$(hash_file "$output/$file")" ] || fail 'uploaded asset digest differs; draft retained'
done
# Validate the future public receipt before changing draft state, and bind the
# final response to that same release/asset identity as well as its bytes.
# GitHub draft assets use temporary untagged URLs, even when the final tag
# already exists. Predict only the known public archive URL; keep the real
# release/asset IDs and digest, then require the published receipt to match.
future_filter='
  if .draft != true then error("release is no longer a draft") else . end |
  .draft = false |
  .assets |= map(if .name == "'"$archive"'" then
    (.browser_download_url | split("/")) as $url |
    if .browser_download_url == "https://github.com/'"$repo"'/releases/download/'"$tag/$archive"'" or
       (($url | length) == 9 and
        ($url[0:7] | join("/")) == "https://github.com/'"$repo"'/releases/download" and
        ($url[7] | test("^untagged-[0-9a-f]+$")) and $url[8] == "'"$archive"'")
    then .browser_download_url = "https://github.com/'"$repo"'/releases/download/'"$tag/$archive"'"
    else error("unexpected draft archive URL") end
  else . end)'
gh api "repos/$repo/releases/$release_id" --jq "$future_filter" > "$work/future.json"
tool http-release-receipt "$work/future.json" "$version" > "$work/future-receipt"
[ "$(sed -n '2p' "$work/future-receipt")" = "$release_id" ] &&
    [ "$(sed -n '5p' "$work/future-receipt")" = "$digest" ] || fail 'draft receipt differs'
[ "$(gh api "repos/$repo/git/ref/tags/$tag" --jq .object.sha)" = "$commit" ] || fail 'tag changed before publication'
gh api --method PATCH "repos/$repo/releases/$release_id" -F draft=false -f make_latest=false > "$work/publication.json"
gh api "repos/$repo/releases/tags/$tag" > "$work/published.json"
tool http-release-receipt "$work/published.json" "$version" > "$work/receipt"
cmp -s "$work/receipt" "$work/future-receipt" || fail 'published receipt differs'
printf 'Published %s\n' "$tag"
