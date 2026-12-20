# Shared generation protocol 2. Sourced by the installer, dispatcher and app
# adapter; never source records from disk as executable shell text.
manager_fail() { printf 'panack manager: %s\n' "$*" >&2; return 1; }
manager_owned_dir() {
    [ "$#" -gt 0 ] || return 1
    for manager_checked in "$@"; do
        [ -d "$manager_checked" ] && [ ! -L "$manager_checked" ] && [ -O "$manager_checked" ] || { manager_fail 'invalid owned manager directory'; return 1; }
    done
    manager_permissions=$(find "$@" -prune \( -perm -002 -o -perm -020 \) -print) || return 1
    [ -z "$manager_permissions" ] || { manager_fail 'invalid owned manager directory'; return 1; }
}
manager_file() {
    [ "$#" -gt 0 ] || return 1
    for manager_checked in "$@"; do
        [ -f "$manager_checked" ] && [ ! -L "$manager_checked" ] && [ -O "$manager_checked" ] || { manager_fail 'invalid owned manager record'; return 1; }
    done
    manager_permissions=$(find "$@" -prune \( -perm -002 -o -perm -020 \) -print) || return 1
    [ -z "$manager_permissions" ] || { manager_fail 'invalid owned manager record'; return 1; }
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
    if ! {
        cat "$1/protocol" &&
        { [ "$(cat "$1/protocol")" != 3 ] || cat "$1/entry"; } &&
        cat "$1/runtime" "$1/manager" "$1/previous" "$1/bundled" "$1/registry"
    } > "$manager_hash_input"; then rm -f "$manager_hash_input"; return 1; fi
    if ! manager_hash_result=$(manager_hash < "$manager_hash_input"); then rm -f "$manager_hash_input"; return 1; fi
    rm "$manager_hash_input" || return 1
    printf '%s\n' "$manager_hash_result"
}
manager_open() {
    manager_root=$HOME/.local/opt/panackelty-installer
    manager_owned_dir "$manager_root" || return 1
    manager_file "$manager_root/.installer" || return 1
    case "$(cat "$manager_root/.installer")" in panackelty-installer-v1|panackelty-installer-v2|panackelty-installer-v3) ;; *) manager_fail 'unsupported installation ownership'; return 1 ;; esac
    manager_owned_dir "$manager_root/generations" || return 1
    manager_file "$manager_root/active" || return 1
    [ "$(wc -c < "$manager_root/active")" -le 80 ] || return 1
    manager_name=$(cat "$manager_root/active")
    printf '%s\n' "$manager_name" | awk 'NR!=1 || $0!~/^gen\.[A-Za-z0-9]+$/ {bad=1} END {exit (bad || NR!=1)}' || return 1
    manager_generation=$manager_root/generations/$manager_name
    manager_validate_generation "$manager_generation"
}
manager_validate_generation() {
    manager_generation=$1
    manager_owned_dir "$manager_generation" || return 1
    manager_file "$manager_generation/protocol" "$manager_generation/runtime" \
        "$manager_generation/manager" "$manager_generation/previous" \
        "$manager_generation/bundled" "$manager_generation/registry" "$manager_generation/digest" || return 1
    for manager_record in protocol runtime manager previous bundled digest; do
        [ "$(wc -c < "$manager_generation/$manager_record")" -le 256 ] || return 1
    done
    manager_protocol=$(cat "$manager_generation/protocol")
    case "$manager_protocol" in
        2) ;;
        3) manager_file "$manager_generation/entry" || return 1
           [ "$(wc -c < "$manager_generation/entry")" -eq 13 ] && [ "$(cat "$manager_generation/entry")" = bootstrap-v3 ] || return 1 ;;
        *) return 1 ;;
    esac
    [ "$(cat "$manager_generation/bundled")" = runtime ] || return 1
    manager_runtime=$(cat "$manager_generation/runtime")
    manager_slot "$manager_runtime" || return 1
    [ "$(cat "$manager_generation/manager")" = "$manager_runtime" ] || return 1
    manager_previous=$(cat "$manager_generation/previous")
    [ -z "$manager_previous" ] || manager_slot "$manager_previous" || return 1
    manager_registry "$manager_generation/registry" || return 1
    [ "$(manager_generation_hash "$manager_generation")" = "$(cat "$manager_generation/digest")" ] || { manager_fail 'generation integrity mismatch'; return 1; }
    manager_owned_dir "$manager_root/releases" "$manager_root/$manager_runtime" || return 1
    manager_file "$manager_root/$manager_runtime/share/panackelty/management-protocol" || return 1
    [ "$(cat "$manager_root/$manager_runtime/share/panackelty/management-protocol")" = "$manager_protocol" ] || return 1
}
# Runtime application adapter only: the caller supplies its already-trusted VM
# and package bytecode. Bootstrap/installer keep the standalone validator above.
manager_validate_generation_tool() {
    manager_candidate=$1
    manager_owned_dir "$manager_candidate" || return 1
    manager_file "$manager_candidate/protocol" "$manager_candidate/runtime" \
        "$manager_candidate/manager" "$manager_candidate/previous" \
        "$manager_candidate/bundled" "$manager_candidate/registry" "$manager_candidate/digest" || return 1
    [ "$(wc -c < "$manager_candidate/protocol")" -le 256 ] || return 1
    manager_expected=$(cat "$manager_candidate/protocol") || return 1
    case "$manager_expected" in
        2) ;;
        3) manager_file "$manager_candidate/entry" || return 1 ;;
        *) return 1 ;;
    esac
    # The sentinel preserves empty previous and trailing newlines. It is emitted
    # only after success; helper output is data, never evaluated as shell.
    manager_result=$("$2" run "$3" manager-records "$manager_candidate" "$manager_expected" &&
        printf '%s' manager-records-end) || return 1
    {
        IFS= read -r manager_marker &&
        IFS= read -r manager_candidate_protocol &&
        IFS= read -r manager_candidate_runtime &&
        IFS= read -r manager_candidate_previous &&
        IFS= read -r manager_end &&
        ! IFS= read -r manager_extra
    } <<EOF || return 1
$manager_result
EOF
    [ "$manager_marker" = manager-records-v1 ] && [ "$manager_end" = manager-records-end ] &&
        [ "$manager_candidate_protocol" = "$manager_expected" ] || return 1
    manager_owned_dir "$manager_root/releases" "$manager_root/$manager_candidate_runtime" || return 1
    manager_file "$manager_root/$manager_candidate_runtime/share/panackelty/management-protocol" || return 1
    [ "$(cat "$manager_root/$manager_candidate_runtime/share/panackelty/management-protocol")" = "$manager_candidate_protocol" ] || return 1
    manager_generation=$manager_candidate
    manager_protocol=$manager_candidate_protocol
    manager_runtime=$manager_candidate_runtime
    manager_previous=$manager_candidate_previous
}
# Caller holds the shared .manager-lock. The selector rename is the only commit point;
# completed but unselected generations are retained after interrupted publication.
manager_stage_generation() {
    manager_new_runtime=$1; manager_new_previous=$2; manager_new_registry=$3
    manager_slot "$manager_new_runtime" || return 1
    [ -z "$manager_new_previous" ] || manager_slot "$manager_new_previous" || return 1
    manager_registry "$manager_new_registry" || return 1
    manager_owned_dir "$manager_root/generations" || return 1
    manager_new=$(mktemp -d "$manager_root/generations/gen.XXXXXXXX") || return 1
    manager_new_protocol=$(cat "$manager_root/$manager_new_runtime/share/panackelty/management-protocol") || return 1
    case "$manager_new_protocol" in 2|3) ;; *) return 1 ;; esac
    printf '%s\n' "$manager_new_protocol" > "$manager_new/protocol" || return 1
    if [ "$manager_new_protocol" = 3 ]; then printf 'bootstrap-v3\n' > "$manager_new/entry" || return 1; fi
    printf '%s\n' "$manager_new_runtime" > "$manager_new/runtime" || return 1
    printf '%s\n' "$manager_new_runtime" > "$manager_new/manager" || return 1
    printf '%s\n' "$manager_new_previous" > "$manager_new/previous" || return 1
    printf 'runtime\n' > "$manager_new/bundled" || return 1
    cp "$manager_new_registry" "$manager_new/registry" || return 1
    manager_generation_hash "$manager_new" > "$manager_new/digest" || return 1
    manager_validate_generation "$manager_new" || return 1
}
manager_commit_generation() {
    manager_selector=$(mktemp "$manager_root/.active.XXXXXXXX") || return 1
    printf '%s\n' "${manager_new##*/}" > "$manager_selector" || return 1
    mv "$manager_selector" "$manager_root/active"
}
manager_publish() {
    manager_stage_generation "$@" && manager_commit_generation
}

# Migration records are data, including lock directories moved out of service.
manager_migration_inventory() {
    manager_owned_dir "$1" || return 1
    migration_entries=$(find "$1" -mindepth 1 -maxdepth 1 -print) || return 1
    while IFS= read -r migration_entry; do
        [ -n "$migration_entry" ] || continue
        case "${migration_entry##*/}" in old|new|runtime|bundle|transaction|command|current)
            manager_file "$migration_entry" || return 1 ;;
            locks)
                manager_owned_dir "$migration_entry" || return 1
                migration_lock_entries=$(find "$migration_entry" -mindepth 1 -maxdepth 1 -print) || return 1
                while IFS= read -r migration_inactive; do
                    [ -n "$migration_inactive" ] || continue
                    case "${migration_inactive##*/}" in launch|mutation|legacy-installer|legacy-manager|legacy-gate|legacy-app|prepared-launch|prepared-mutation) ;; *) return 1;; esac
                    manager_owned_dir "$migration_inactive" || return 1
                    migration_children=$(find "$migration_inactive" -mindepth 1 -maxdepth 1 -print) || return 1
                    [ -z "$migration_children" ] || { [ "$migration_children" = "$migration_inactive/migration" ] && manager_file "$migration_inactive/migration"; } || return 1
                done <<LOCKS
$migration_lock_entries
LOCKS
                ;;
            *) return 1 ;;
        esac
    done <<EOF
$migration_entries
EOF
}
manager_migration_lock_owned() {
    manager_owned_dir "$1" || return 1
    migration_entries=$(find "$1" -mindepth 1 -maxdepth 1 -print) || return 1
    [ "$migration_entries" = "$1/migration" ] || return 1
    manager_file "$1/migration" || return 1
    [ "$(cat "$1/migration")" = "$2" ]
}
manager_migration_retire_lock() {
    migration_lock=$1; migration_journal=$2; migration_label=$3; migration_token=$4
    [ -e "$migration_lock" ] || [ -L "$migration_lock" ] || return 0
    manager_migration_lock_owned "$migration_lock" "$migration_token" || return 1
    if [ ! -e "$migration_journal/locks" ]; then mkdir "$migration_journal/locks" || return 1; fi
    manager_owned_dir "$migration_journal/locks" || return 1
    migration_destination=$migration_journal/locks/$migration_label
    if [ -e "$migration_destination" ] || [ -L "$migration_destination" ]; then
        manager_owned_dir "$migration_destination" || return 1
        migration_inactive_entries=$(find "$migration_destination" -mindepth 1 -maxdepth 1 -print) || return 1
        if [ -n "$migration_inactive_entries" ]; then
            manager_migration_lock_owned "$migration_destination" "$migration_token" || return 1
        fi
        # This is an inactive, previously retired lock, never an admission name.
        rm -r "$migration_destination" || return 1
    fi
    mv "$migration_lock" "$migration_destination"
}
manager_migration_archive() {
    migration_journal=$1
    manager_migration_inventory "$migration_journal" || return 1
    if [ ! -e "$manager_root/migration-history" ]; then mkdir "$manager_root/migration-history" || return 1; fi
    manager_owned_dir "$manager_root/migration-history" || return 1
    migration_identity=$(cat "$migration_journal/transaction")
    printf '%s\n' "$migration_identity" | awk 'NR!=1 || $0!~/^\.stage\.[A-Za-z0-9]+$/ {bad=1} END {exit (bad || NR!=1)}' || return 1
    [ ! -e "$manager_root/migration-history/$migration_identity" ] && [ ! -L "$manager_root/migration-history/$migration_identity" ] || return 1
    mv "$migration_journal" "$manager_root/migration-history/$migration_identity"
}
manager_migration_create_lock() {
    migration_target=$1; migration_journal=$2; migration_label=$3; migration_token=$4
    if [ ! -e "$migration_journal/locks" ]; then mkdir "$migration_journal/locks" || return 1; fi
    manager_owned_dir "$migration_journal/locks" || return 1
    migration_prepared=$migration_journal/locks/prepared-$migration_label
    if [ ! -e "$migration_prepared" ]; then mkdir "$migration_prepared" || return 1; fi
    manager_owned_dir "$migration_prepared" || return 1
    migration_prepared_entries=$(find "$migration_prepared" -mindepth 1 -maxdepth 1 -print) || return 1
    if [ -n "$migration_prepared_entries" ]; then
        [ "$migration_prepared_entries" = "$migration_prepared/migration" ] && manager_file "$migration_prepared/migration" || return 1
    fi
    # An incomplete inactive preparation can be rewritten from the validated
    # journal. Publication is one no-replace rename, including its ownership.
    printf '%s\n' "$migration_token" > "$migration_prepared/migration" || return 1
    "$manager_root/bootstrap-v3/supervisor" --publish-lock "$migration_prepared" "$migration_target"
}
