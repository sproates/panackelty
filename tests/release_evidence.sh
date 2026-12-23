#!/bin/sh
# Focused contract tests use the installed compiler; no core rebuild or network.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
panack=${PANACK_RELEASE_PANACK:?set PANACK_RELEASE_PANACK to an absolute installed panack}
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-evidence.XXXXXX")
trap 'rm -r "$work"' EXIT HUP INT TERM
"$panack" compile "$root/tools/release-evidence/src/main.panack" -o "$work/check.bc"
cp "$root/tests/fixtures/release_evidence/request.json" "$work/request"
cp "$root/tests/fixtures/release_evidence/receipt.json" "$work/receipt"
"$panack" run "$work/check.bc" "$work/request" "$work/receipt" > "$work/out"
grep -F 'Eligible validation receipt' "$work/out" >/dev/null
reject() {
    if "$panack" run "$work/check.bc" "$work/request" "$work/changed" > "$work/out" 2>&1; then
        echo "accepted invalid receipt: $1" >&2; exit 1
    fi
    grep -F "$1" "$work/out" >/dev/null || { cat "$work/out" >&2; exit 1; }
}
for field in schema repository source_commit source_tree workflow profile runner environment run_id attempt; do
    sed "s/\"$field\":\"[^\"]*\"/\"$field\":\"changed\"/" "$work/receipt" > "$work/changed"
    reject "identity mismatch: $field"
done
for field in release-identity browser-inventory make-check; do
    for status in failure skipped cancelled timed_out neutral pending; do
        sed "s/\"$field\":\"success\"/\"$field\":\"$status\"/" "$work/receipt" > "$work/changed"
        reject "incomplete check: $field"
    done
done
for change in '999900/1000001' '999900/0' '999900/0395200' '999900/395199'; do
    sed "s/$change/" "$work/receipt" > "$work/changed"
    case "$change" in */039*) expected='invalid run or time' ;; */395*) expected='expired evidence' ;; *) expected='invalid completion time' ;; esac
    reject "$expected"
done
sed 's/999900/395200/' "$work/receipt" > "$work/changed"
"$panack" run "$work/check.bc" "$work/request" "$work/changed" >/dev/null
for status in failure cancelled skipped; do
    sed "s/\"conclusion\":\"success\"/\"conclusion\":\"$status\"/" "$work/receipt" > "$work/changed"
    reject 'unsuccessful validation'
done
for change in 'workflow_dispatch/pull_request' 'refs\/heads\/main/refs\/heads\/next'; do
    sed "s/$change/" "$work/receipt" > "$work/changed"
    reject 'untrusted producer event or ref'
done
sed 's/,"make-check":"success"//' "$work/receipt" > "$work/changed"; reject 'unexpected or missing fields'
sed 's/"make-check":"success"/"make-check":true/' "$work/receipt" > "$work/changed"; reject 'invalid check status'
sed 's/"make-check":"success"/"make-check":"success","extra":"success"/' "$work/receipt" > "$work/changed"; reject 'unexpected or missing fields'
sed 's/"run_id":"123"/"run_id":"123","run_id":"123"/' "$work/receipt" > "$work/changed"; reject 'duplicate'
printf '{' > "$work/changed"; reject 'JSON at byte'
printf '[]' > "$work/changed"; reject 'expected object'
# Matching but unsupported identities must not be accepted merely for equality.
for change in 'release-evidence-v1/other-schema' 'sproates\/panackelty/other\/repo' 'complete-native-linux-v1/next-smoke' 'ubuntu-22.04/macos-15'; do
    sed "s/$change/" "$root/tests/fixtures/release_evidence/request.json" > "$work/request"
    sed "s/$change/" "$work/receipt" > "$work/changed"
    reject 'unsupported evidence contract'
done
cp "$root/tests/fixtures/release_evidence/request.json" "$work/request"
# Matching identities must still have the declared formats and positive IDs.
for field in source_commit source_tree environment run_id attempt; do
    sed "s/\"$field\":\"[^\"]*\"/\"$field\":\"0\"/" "$root/tests/fixtures/release_evidence/request.json" > "$work/request"
    sed "s/\"$field\":\"[^\"]*\"/\"$field\":\"0\"/" "$work/receipt" > "$work/changed"
    case "$field" in run_id|attempt) reject 'invalid run or time' ;; *) reject 'invalid input identity' ;; esac
done
cp "$root/tests/fixtures/release_evidence/request.json" "$work/request"
sed 's/"run_id":"123"/"run_id":123/' "$work/receipt" > "$work/changed"; reject 'expected string: run_id'
sed 's/"run_id":"123"/"run_id":""/' "$work/receipt" > "$work/changed"; reject 'empty field: run_id'
# Exact-key validation also rejects a same-size object with a renamed key.
sed 's/"run_id"/"other_id"/' "$work/receipt" > "$work/changed"; reject 'missing or duplicate field: run_id'
# No missing file or malformed request can be treated as fresh validation.
rm "$work/changed"; reject 'read'
printf '{}' > "$work/request"
cp "$work/receipt" "$work/changed"; reject 'unexpected or missing fields'
cp "$root/tests/fixtures/release_evidence/request.json" "$work/request"
printf '\377' > "$work/changed"; reject 'invalid UTF-8'
dd if=/dev/zero of="$work/changed" bs=65537 count=1 2>/dev/null
reject 'read'
printf 'PASS release evidence eligibility and rejection contracts\n'
