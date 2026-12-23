# Function-only HTTP ownership checks. Call only for an integrity-checked
# generation entry; metadata alone never grants a reserved command.
http_owned_revision() (
    set -eu
    http_vm=$1; http_tool=$2; http_revision=$3; http_digest=$4
    [ -d "$http_revision" ] && [ ! -L "$http_revision" ] && [ -O "$http_revision" ] || exit 1
    [ -z "$(find "$http_revision" -prune \( -perm -002 -o -perm -020 \) -print)" ] || exit 1
    "$http_vm" run "$http_tool" app-verify "$http_revision" "$http_digest" >/dev/null || exit 1
    [ "$(cat "$http_revision/commands")" = http-server ] || exit 1
    [ "$(sed -n '1p' "$http_revision/metadata")" = panackelty.http_server ] || exit 1
    [ "$(cat "$http_revision/source-kind")" = official-http-v1 ] || exit 1
    http_version=$(sed -n '2p' "$http_revision/metadata")
    http_receipt=$("$http_vm" run "$http_tool" http-release-receipt "$http_revision/http-release.json" "$http_version") || exit 1
    [ "$http_receipt" = "$(cat "$http_revision/http-receipt")" ] || exit 1
    [ "$(printf '%s\n' "$http_receipt" | sed -n '4p')" = "$(cat "$http_revision/source-location")" ] || exit 1
    [ "$(printf '%s\n' "$http_receipt" | sed -n '5p')" = "$(cat "$http_revision/archive-digest")" ] || exit 1
    [ "$("$http_vm" run "$http_tool" app-http-metadata "$http_revision/source")" = "$(cat "$http_revision/metadata")" ] || exit 1
)

http_candidate_owns() {
    [ -f "$1/share/panackelty/http-command-ownership" ] &&
        [ ! -L "$1/share/panackelty/http-command-ownership" ] &&
        [ "$(cat "$1/share/panackelty/http-command-ownership")" = 1 ] &&
        [ "$("$1/libexec/panackelty/panack-vm" run "$1/share/panackelty/panack-packages-v1.bc" app-http-capability)" = 1 ]
}
