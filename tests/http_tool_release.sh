#!/bin/sh
# Focused publisher acceptance: real source assembly/execution, fake GitHub writes.
. tests/unit/harness/common.sh
trap 'status=$?; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
make -o panack-vm -o package-tool -o explain-tool -o build/tools/http-server.bc install DESTDIR="$work/stage" PREFIX=/runtime > "$work/install.log"
runtime=$work/stage/runtime
version=1.2.3-alpha.1
toolchain=$(cat VERSION)
commit=$(git rev-parse HEAD)
script=$root/scripts/http_tool_release.sh
assets=$work/assets
HOME=$work/home; export HOME; mkdir "$HOME"
run() { sh "$script" "$1" "$runtime" "$version" "$toolchain" "$commit" "$assets" > "$work/out" 2> "$work/error"; }
reject() { message=$1; shift; if "$@" > "$work/out" 2> "$work/error"; then fail "accepted $message"; fi; contains "$work/error" "$message"; }
case_name=http-release-source-assembly-and-relocated-serving
run prepare
run check
contains "$work/out" 'PASS HTTP source release'
reject 'output already exists' run prepare
cp "$assets/provenance.txt" "$work/provenance"
printf changed >> "$assets/provenance.txt"
reject 'release provenance differs' run check
cp "$work/provenance" "$assets/provenance.txt"
cp "$assets/panack-http-server-$version.tar.gz.sha256" "$work/checksum"
printf changed > "$assets/panack-http-server-$version.tar.gz.sha256"
reject 'archive checksum differs' run check
cp "$work/checksum" "$assets/panack-http-server-$version.tar.gz.sha256"
rm "$runtime/share/panackelty/http-command-ownership"
reject 'ownership-capable' run check
printf '1\n' > "$runtime/share/panackelty/http-command-ownership"
pass
case_name=http-release-publication-is-explicit-and-create-only
mkdir "$work/mock-bin"
HTTP_TEST_ASSETS=$assets HTTP_TEST_COMMIT=$commit HTTP_TEST_VERSION=$version HTTP_TEST_CALLS=$work/calls
export HTTP_TEST_ASSETS HTTP_TEST_COMMIT HTTP_TEST_VERSION HTTP_TEST_CALLS
cat > "$work/mock-bin/gh" <<'MOCK'
#!/bin/sh
set -eu
printf '%s\n' "$*" >> "$HTTP_TEST_CALLS"
mode=${HTTP_TEST_MODE:-success}
if [ "$1" = api ] && [ "$2" = --include ]; then
    case "$mode:$3" in
        present-release:*/releases/tags/*|present-tag:*/git/ref/tags/*) printf 'HTTP/2.0 200 OK\n\n{}\n'; exit 0 ;;
        unavailable:*) printf 'HTTP/2.0 403 Forbidden\n\n{}\n'; exit 1 ;;
        *) printf 'HTTP/2.0 404 Not Found\n\n{}\n'; exit 1 ;;
    esac
fi
if [ "$1" = api ] && [ "$2" = --method ]; then
    if [ "$3" = POST ] && [ "$mode" = tag-race ]; then exit 1; fi
    if [ "$3" = PATCH ] && [ "$mode" = publication-failure ]; then exit 1; fi
    case "$4" in */panackelty/releases) printf '123\n' ;; *) printf '{}\n' ;; esac
    exit 0
fi
case "$2" in
    *'/releases?per_page=100&page='*)
        if [ "$mode" = present-draft ]; then printf '1\n123\n'; else printf '0\n'; fi ;;
    */git/ref/tags/*)
        if [ "$mode" = changed-tag ]; then printf '%040d\n' 0; else printf '%s\n' "$HTTP_TEST_COMMIT"; fi ;;
    */releases/123/assets)
        name=$(printf '%s' "$4" | sed 's/.*.name == "//; s/".*//')
        if [ "$mode" = changed-upload ]; then printf 'sha256:wrong\n'; exit 0; fi
        hash=$(shasum -a 256 "$HTTP_TEST_ASSETS/$name"); printf 'sha256:%s\n' "${hash%% *}" ;;
    */releases/tags/*|*/releases/123)
        archive=panack-http-server-$HTTP_TEST_VERSION.tar.gz
        hash=$(shasum -a 256 "$HTTP_TEST_ASSETS/$archive"); hash=${hash%% *}
        draft=false
        download="https://github.com/sproates/panackelty/releases/download/http-server-v$HTTP_TEST_VERSION/$archive"
        case "$2" in */releases/123)
            draft=true
            if [ "$mode" != canonical-draft ]; then download="https://github.com/sproates/panackelty/releases/download/untagged-e2ec10dc0f2ecac5a95c/$archive"; fi
            case "$mode" in
                wrong-draft-host) download="https://example.com/sproates/panackelty/releases/download/untagged-123/$archive" ;;
                wrong-draft-path) download="https://github.com/sproates/panackelty/releases/download/untagged-123/extra/$archive" ;;
                wrong-draft-archive) download="https://github.com/sproates/panackelty/releases/download/untagged-123/other.tar.gz" ;;
                wrong-draft-tag) download="https://github.com/sproates/panackelty/releases/download/http-server-v9.9.9/$archive" ;;
            esac ;;
        esac
        if [ "$draft" = false ] && [ "$mode" = wrong-public-url ]; then download="https://github.com/sproates/panackelty/releases/download/untagged-123/$archive"; fi
        printf '{"id":123,"url":"https://api.github.com/repos/sproates/panackelty/releases/123","tag_name":"http-server-v%s","draft":%s,"assets":[{"id":456,"name":"%s","state":"uploaded","browser_download_url":"%s","digest":"sha256:%s"}]}\n' "$HTTP_TEST_VERSION" "$draft" "$archive" "$download" "$hash" |
            if [ "${3:-}" = --jq ]; then jq "$4"; else cat; fi ;;
    *) exit 99 ;;
esac
MOCK
chmod +x "$work/mock-bin/gh"
PATH=$work/mock-bin:$PATH; export PATH
GITHUB_REPOSITORY=sproates/panackelty GITHUB_EVENT_NAME=workflow_dispatch GITHUB_REF=refs/heads/next GITHUB_SHA=$commit HTTP_RELEASE_NOTES='Independent HTTP fixture release.'
export GITHUB_REPOSITORY GITHUB_EVENT_NAME GITHUB_REF GITHUB_SHA HTTP_RELEASE_NOTES
reject 'explicit main workflow dispatch' run publish
test ! -e "$work/calls" || fail 'invalid context reached GitHub'
GITHUB_REF=refs/heads/main
for mode in present-release present-tag present-draft unavailable tag-race changed-tag changed-upload wrong-draft-host wrong-draft-path wrong-draft-archive wrong-draft-tag; do
    HTTP_TEST_MODE=$mode; export HTTP_TEST_MODE
    : > "$work/calls"
    if run publish; then fail "accepted $mode"; fi
    absent "$work/calls" '--method PATCH'
    case "$mode" in present-*|unavailable) absent "$work/calls" '--method POST' ;; esac
done
HTTP_TEST_MODE=publication-failure
: > "$work/calls"
if run publish; then fail 'accepted failed publication'; fi
contains "$work/calls" '--method PATCH'
absent "$work/calls" 'DELETE'
for mode in success canonical-draft; do
    HTTP_TEST_MODE=$mode
    run publish
    contains "$work/out" "Published http-server-v$version"
    contains "$work/calls" '--method PATCH repos/sproates/panackelty/releases/123 -F draft=false -f make_latest=false'
    absent "$work/calls" '--clobber'
done
HTTP_TEST_MODE=wrong-public-url
if run publish; then fail 'accepted a temporary URL after publication'; fi
pass
