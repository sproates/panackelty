# Shared generation protocol 2. Sourced by the installer, dispatcher and app
# adapter; never source records from disk as executable shell text.
manager_fail() { printf 'panack manager: %s\n' "$*" >&2; return 1; }
manager_owned_dir() {
    [ -d "$1" ] && [ ! -L "$1" ] && [ -O "$1" ] &&
        [ -z "$(find "$1" -prune \( -perm -002 -o -perm -020 \) -print)" ] || { manager_fail 'invalid owned manager directory'; return 1; }
}
manager_file() {
    [ -f "$1" ] && [ ! -L "$1" ] && [ -O "$1" ] &&
        [ -z "$(find "$1" -prune \( -perm -002 -o -perm -020 \) -print)" ] || { manager_fail 'invalid owned manager record'; return 1; }
}
manager_registry() {
    manager_file "$1" || return 1
    [ "$(wc -c < "$1")" -le 1048576 ] || return 1
    awk 'NF!=3 || $1!~/^[a-z][a-z0-9-]*$/ || length($1)>64 || $2!~/^app\.[A-Za-z0-9]+$/ || length($2)>80 || length($3)!=64 || $3~/[^0-9a-f]/ || seen[$1]++ {bad=1} END {exit bad}' "$1" || { manager_fail 'invalid application registry'; return 1; }
}
manager_slot() {
    case "$1" in *'
'*) return 1 ;; esac
    printf '%s\n' "$1" | grep -Eq '^releases/[0-9]+\.[0-9]+\.[0-9]+(-[a-z]+\.[0-9]+)?-(macos-arm64|linux-x86_64)-[0-9a-f]{64}$'
}
manager_hash() {
    if command -v sha256sum >/dev/null 2>&1; then manager_hash_result=$(sha256sum) || return 1
    else manager_hash_result=$(shasum -a 256) || return 1; fi
    printf '%s\n' "${manager_hash_result%% *}"
}
manager_generation_hash() {
    manager_hash_input=$(mktemp "$manager_root/.hash.XXXXXXXX") || return 1
    if ! cat "$1/protocol" "$1/runtime" "$1/manager" "$1/previous" "$1/bundled" "$1/registry" > "$manager_hash_input"; then rm -f "$manager_hash_input"; return 1; fi
    if ! manager_hash_result=$(manager_hash < "$manager_hash_input"); then rm -f "$manager_hash_input"; return 1; fi
    rm "$manager_hash_input" || return 1
    printf '%s\n' "$manager_hash_result"
}
manager_open() {
    manager_root=$HOME/.local/opt/panackelty-installer
    manager_owned_dir "$manager_root" || return 1
    manager_file "$manager_root/.installer" || return 1
    case "$(cat "$manager_root/.installer")" in panackelty-installer-v1|panackelty-installer-v2) ;; *) manager_fail 'unsupported installation ownership'; return 1 ;; esac
    manager_owned_dir "$manager_root/generations" || return 1
    manager_file "$manager_root/active" || return 1
    [ "$(wc -c < "$manager_root/active")" -le 80 ] || return 1
    manager_name=$(cat "$manager_root/active")
    printf '%s\n' "$manager_name" | grep -Eq '^gen\.[A-Za-z0-9]+$' || return 1
    manager_generation=$manager_root/generations/$manager_name
    manager_validate_generation "$manager_generation"
}
manager_validate_generation() {
    manager_generation=$1
    manager_owned_dir "$manager_generation" || return 1
    for manager_record in protocol runtime manager previous bundled registry digest; do manager_file "$manager_generation/$manager_record" || return 1; done
    for manager_record in protocol runtime manager previous bundled digest; do
        [ "$(wc -c < "$manager_generation/$manager_record")" -le 256 ] || return 1
    done
    [ "$(cat "$manager_generation/protocol")" = 2 ] || return 1
    [ "$(cat "$manager_generation/bundled")" = runtime ] || return 1
    manager_runtime=$(cat "$manager_generation/runtime")
    manager_slot "$manager_runtime" || return 1
    [ "$(cat "$manager_generation/manager")" = "$manager_runtime" ] || return 1
    manager_previous=$(cat "$manager_generation/previous")
    [ -z "$manager_previous" ] || manager_slot "$manager_previous" || return 1
    manager_registry "$manager_generation/registry" || return 1
    [ "$(manager_generation_hash "$manager_generation")" = "$(cat "$manager_generation/digest")" ] || { manager_fail 'generation integrity mismatch'; return 1; }
    manager_owned_dir "$manager_root/releases" || return 1
    manager_owned_dir "$manager_root/$manager_runtime" || return 1
    manager_file "$manager_root/$manager_runtime/share/panackelty/management-protocol" || return 1
    [ "$(cat "$manager_root/$manager_runtime/share/panackelty/management-protocol")" = 2 ] || return 1
}
# Caller holds the shared .manager-lock. The selector rename is the only commit point;
# completed but unselected generations are retained after interrupted publication.
manager_publish() {
    manager_new_runtime=$1; manager_new_previous=$2; manager_new_registry=$3
    manager_slot "$manager_new_runtime" || return 1
    [ -z "$manager_new_previous" ] || manager_slot "$manager_new_previous" || return 1
    manager_registry "$manager_new_registry" || return 1
    manager_owned_dir "$manager_root/generations" || return 1
    manager_new=$(mktemp -d "$manager_root/generations/gen.XXXXXXXX") || return 1
    printf '2\n' > "$manager_new/protocol" || return 1
    printf '%s\n' "$manager_new_runtime" > "$manager_new/runtime" || return 1
    printf '%s\n' "$manager_new_runtime" > "$manager_new/manager" || return 1
    printf '%s\n' "$manager_new_previous" > "$manager_new/previous" || return 1
    printf 'runtime\n' > "$manager_new/bundled" || return 1
    cp "$manager_new_registry" "$manager_new/registry" || return 1
    manager_generation_hash "$manager_new" > "$manager_new/digest" || return 1
    manager_validate_generation "$manager_new" || return 1
    manager_selector=$(mktemp "$manager_root/.active.XXXXXXXX") || return 1
    printf '%s\n' "${manager_new##*/}" > "$manager_selector" || return 1
    mv "$manager_selector" "$manager_root/active"
}
