# Function-only protocol-3 coordinator; no standalone command entry.
entry_generation() {
    manager_root=$entry_root
    manager_owned_dir "$entry_root/generations" || return 1
    manager_file "$entry_root/active" || return 1
    [ "$(wc -c < "$entry_root/active")" -le 80 ] || return 1
    entry_name=$(cat "$entry_root/active")
    printf '%s\n' "$entry_name" | awk 'NR!=1 || $0!~/^gen\.[A-Za-z0-9]+$/ {bad=1} END {exit (bad || NR!=1)}' || return 1
    entry_generation=$entry_root/generations/$entry_name
    manager_owned_dir "$entry_generation" || return 1
    manager_file "$entry_generation/protocol" "$entry_generation/entry" \
        "$entry_generation/runtime" "$entry_generation/manager" "$entry_generation/previous" \
        "$entry_generation/bundled" "$entry_generation/registry" "$entry_generation/digest" || return 1
    for record in protocol entry runtime manager previous bundled registry digest; do
        case "$record" in registry) ;; *) [ "$(wc -c < "$entry_generation/$record")" -le 256 ] || return 1 ;; esac
    done
    [ "$(cat "$entry_generation/protocol")" = 3 ] || return 1
    [ "$(cat "$entry_generation/entry")" = bootstrap-v3 ] || return 1
    [ "$(cat "$entry_generation/bundled")" = runtime ] || return 1
    entry_runtime=$(cat "$entry_generation/runtime")
    manager_slot "$entry_runtime" || return 1
    [ "$(cat "$entry_generation/manager")" = "$entry_runtime" ] || return 1
    entry_previous=$(cat "$entry_generation/previous")
    [ -z "$entry_previous" ] || manager_slot "$entry_previous" || return 1
    manager_registry "$entry_generation/registry" || return 1
    entry_hash_file=$(mktemp "$entry_root/.entry-hash.XXXXXXXX") || return 1
    if ! cat "$entry_generation/protocol" "$entry_generation/entry" "$entry_generation/runtime" \
        "$entry_generation/manager" "$entry_generation/previous" "$entry_generation/bundled" \
        "$entry_generation/registry" > "$entry_hash_file"; then
        rm -f "$entry_hash_file"; return 1
    fi
    entry_hash=$(manager_hash < "$entry_hash_file") || { rm -f "$entry_hash_file"; return 1; }
    rm "$entry_hash_file" || return 1
    [ "$entry_hash" = "$(cat "$entry_generation/digest")" ] || return 1
}
entry_runtime() {
    manager_slot "$entry_runtime" || return 1
    manager_owned_dir "$entry_root/releases" || return 1
    entry_payload=$entry_root/$entry_runtime
    manager_owned_dir "$entry_payload" || return 1
    manager_owned_dir "$entry_payload/share" "$entry_payload/share/panackelty" \
        "$entry_payload/libexec" "$entry_payload/libexec/panackelty" || return 1
    manager_file "$entry_payload/share/panackelty/management-protocol" \
        "$entry_payload/share/panackelty/runtime-entry" "$entry_payload/share/panackelty/invocation-lifetime" || return 1
    for record in management-protocol runtime-entry invocation-lifetime; do
        [ "$(wc -c < "$entry_payload/share/panackelty/$record")" -eq 2 ] || return 1
    done
    [ "$(cat "$entry_payload/share/panackelty/management-protocol")" = 3 ] || return 1
    [ "$(cat "$entry_payload/share/panackelty/runtime-entry")" = 1 ] || return 1
    [ "$(cat "$entry_payload/share/panackelty/invocation-lifetime")" = 1 ] || return 1
    manager_file "$entry_payload/libexec/panackelty/driver.sh" || return 1
    [ ! -x "$entry_payload/libexec/panackelty/driver.sh" ] || return 1
}
entry_cleanup() {
    # Before handoff no runtime child exists. After exec the native supervisor
    # owns cleanup; a failed exec deliberately leaves conservative protection.
    trap - 0 HUP INT TERM
    if "$entry_gate"; then entry_gate=false; rmdir "$entry_root/.launch-lock-v3" 2>/dev/null || :; fi
    if "$entry_mutation"; then entry_mutation=false; rmdir "$entry_root/.manager-lock-v3" 2>/dev/null || :; fi
    if "$entry_admission"; then entry_admission=false; exec 8>&-; fi
}
entry_main() {
    entry_gate=false; entry_mutation=false; entry_admission=false
    trap entry_cleanup 0
    trap 'exit 129' HUP
    trap 'exit 130' INT
    trap 'exit 143' TERM
    manager_owned_dir "$entry_root/roots-v3" || entry_fail 'invalid execution-root store'
    entry_exact=
    if [ "${1:-}" = --runtime ]; then
        [ "$#" -ge 3 ] && [ "$3" = -- ] || entry_fail 'invalid exact runtime request'
        entry_exact=$2; manager_slot "$entry_exact" || entry_fail 'invalid exact runtime request'
        shift 3
    fi
    entry_maintenance=false
    case "${1:-}:${2:-}" in cleanup:|toolchain:uninstall) entry_maintenance=true ;; esac
    [ ! -L "$entry_root/.admission-v3" ] || entry_fail 'invalid admission file'
    exec 8>> "$entry_root/.admission-v3"
    "$entry_bundle/supervisor" --lock-admission "$entry_root/.admission-v3" || entry_fail 'entry or explicit recovery is active'
    entry_admission=true
    [ ! -e "$entry_root/migration-v3" ] && [ ! -L "$entry_root/migration-v3" ] || entry_fail 'finish interrupted migration with explicit installer recovery'
    if [ "${1:-}:${2:-}" = toolchain:recover ]; then
        [ "$#" -eq 2 ] && [ -z "$entry_exact" ] || entry_fail 'usage: panack toolchain recover'
        for barrier in .launch-lock-v3 .manager-lock-v3; do
            [ ! -e "$entry_root/$barrier" ] && [ ! -L "$entry_root/$barrier" ] || entry_fail 'active or interrupted maintenance/mutation must be resolved before invocation recovery'
        done
        entry_generation || entry_fail 'invalid protected generation'
        if [ ! -e "$entry_root/recovered-invocations" ] && [ ! -L "$entry_root/recovered-invocations" ]; then mkdir "$entry_root/recovered-invocations"; fi
        manager_owned_dir "$entry_root/recovered-invocations" || entry_fail 'invalid invocation recovery history'
        # Admission excludes new launch registration. Do not create a persistent
        # gate or self lease: a killed recovery must be immediately retryable.
        "$entry_bundle/supervisor" --recover-invocations "$entry_root"
        return
    fi
    if "$entry_maintenance"; then
        [ -z "$entry_exact" ] || entry_fail 'maintenance requires the committed manager'
        mkdir "$entry_root/.manager-lock-v3" 2>/dev/null || entry_fail 'manager mutation is active or uncertain'
        entry_mutation=true
    fi
    mkdir "$entry_root/.launch-lock-v3" 2>/dev/null || entry_fail 'launch or maintenance is active or uncertain'
    entry_gate=true
    entry_admission=false; exec 8>&-
    # The immutable bundle can be published before migration commits. A legacy
    # generation still owns dispatch until the one active-selector rename.
    if manager_open && [ "$manager_protocol" = 2 ]; then
        [ -z "$entry_exact" ] && ! "$entry_maintenance" || entry_fail 'finish migration before protected runtime operations'
        manager_owned_dir "$entry_root/bootstrap" || entry_fail 'missing legacy entry bundle'
        for legacy_file in dispatcher manager.sh; do
            manager_file "$entry_root/bootstrap/$legacy_file" && manager_file "$entry_root/bootstrap/$legacy_file.sha256" || entry_fail 'invalid legacy entry bundle'
            [ "$(manager_hash < "$entry_root/bootstrap/$legacy_file")" = "$(cat "$entry_root/bootstrap/$legacy_file.sha256")" ] || entry_fail 'legacy entry bundle changed'
        done
        entry_gate=false; rmdir "$entry_root/.launch-lock-v3"
        umask "$entry_umask"
        exec "$entry_root/bootstrap/dispatcher" "$@"
    fi
    entry_generation || entry_fail 'invalid protected generation'
    [ -z "$entry_exact" ] || entry_runtime=$entry_exact
    entry_runtime || entry_fail 'runtime lacks protected entry; nothing executed'
    if "$entry_maintenance"; then
        entry_roots=$(find "$entry_root/roots-v3" -mindepth 1 -maxdepth 1 -print) || entry_fail 'cannot enumerate execution roots'
        [ -z "$entry_roots" ] || entry_fail 'active or uncertain execution roots prevent maintenance'
        # No ordinary root is exempted. The supervisor retains both locks on
        # uncertainty and releases them only after normal coordinator completion.
        entry_gate=false; entry_mutation=false
        umask "$entry_umask"
        exec "$entry_bundle/supervisor" --maintenance "$entry_root" /bin/sh -c \
          '. "$1/libexec/panackelty/driver.sh"; shift; managed_maintenance "$@"' \
          panack-maintenance "$entry_payload" "$entry_generation" "$entry_payload" "$@"
    fi
    entry_use=$(mktemp -d "$entry_root/roots-v3/use.XXXXXXXX")
    printf 'panack-invocation-v1\n%s\n%s\n%s\n' "$$" "$entry_runtime" "$entry_name" > "$entry_use/supervisor"
    exec 9<> "$entry_use/supervisor"
    "$entry_bundle/supervisor" --lock-lease "$entry_use" || entry_fail 'cannot establish invocation lifetime'
    # Any partial root is retained on error and blocks maintenance.
    # Relinquish cleanup ownership before releasing the name: a later reader
    # may acquire it immediately, even before rmdir returns to this shell.
    entry_gate=false
    rmdir "$entry_root/.launch-lock-v3"
    umask "$entry_umask"
    exec "$entry_bundle/supervisor" --protected "$entry_use" /bin/sh -c \
      '. "$1/libexec/panackelty/driver.sh"; shift; managed_driver "$@"' \
      panack-driver "$entry_payload" "$entry_generation" "$entry_payload" "$@"
}
