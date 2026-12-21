# Runtime receipts are owned data. Caller holds .manager-lock (or migration locks).
runtime_executables() {
    for executable in bin/panack bin/panack-http-server libexec/panackelty/panack-vm libexec/panackelty/panack-terminal libexec/panackelty/application-runner libexec/panackelty/dispatch.sh libexec/panackelty/bootstrap-dispatch.sh libexec/panackelty/install.sh libexec/panackelty/toolchains.sh; do
        manager_file "$1/$executable" || return 1
        [ -x "$1/$executable" ] || return 1
    done
}
runtime_receipt_verify() {
    receipt_slot=$1
    manager_slot "releases/$receipt_slot" || return 1
    receipt=$manager_root/runtime-records/$receipt_slot
    manager_owned_dir "$manager_root/runtime-records" || return 1
    manager_owned_dir "$receipt" || return 1
    for record in protocol origin tree; do
        manager_file "$receipt/$record" || return 1
        [ "$(wc -c < "$receipt/$record")" -le 512 ] || return 1
    done
    [ "$(cat "$receipt/protocol")" = 2 ] || return 1
    if [ -e "$receipt/entry" ] || [ -L "$receipt/entry" ]; then
        manager_file "$receipt/entry" || return 1
        [ "$(cat "$receipt/entry")" = 1 ] || return 1
        manager_file "$manager_root/releases/$receipt_slot/share/panackelty/runtime-entry" || return 1
        [ "$(cat "$manager_root/releases/$receipt_slot/share/panackelty/runtime-entry")" = 1 ] || return 1
        manager_file "$manager_root/releases/$receipt_slot/share/panackelty/invocation-lifetime" || return 1
        [ "$(wc -c < "$manager_root/releases/$receipt_slot/share/panackelty/invocation-lifetime")" -eq 2 ] &&
            [ "$(cat "$manager_root/releases/$receipt_slot/share/panackelty/invocation-lifetime")" = 1 ] || return 1
    fi
    receipt_origin=$(cat "$receipt/origin")
    case "$receipt_origin" in installer-local|"$runtime_official_url") ;; *) return 1 ;; esac
    receipt_tree=$(cat "$receipt/tree")
    printf '%s\n' "$receipt_tree" | grep -Eq '^[0-9a-f]{64}$' || return 1
    manager_owned_dir "$manager_root/releases/$receipt_slot" || return 1
    runtime_executables "$manager_root/releases/$receipt_slot" || return 1
    "$runtime_vm" run "$runtime_package_tool" app-verify "$manager_root/releases/$receipt_slot" "$receipt_tree" >/dev/null || return 1
    if [ -e "$receipt/explicit" ] || [ -L "$receipt/explicit" ]; then
        manager_file "$receipt/explicit" || return 1
        [ "$(cat "$receipt/explicit")" = yes ] || return 1
    fi
}
runtime_receipt_publish() {
    # The installer has checked archive identity and the complete extracted tree.
    if [ ! -e "$manager_root/runtime-records" ]; then mkdir "$manager_root/runtime-records"; fi
    manager_owned_dir "$manager_root/runtime-records" || return 1
    receipt=$manager_root/runtime-records/$slot
    runtime_executables "$destination" || return 1
    receipt_tree=$("$runtime_vm" run "$runtime_package_tool" app-hash "$destination") || return 1
    if [ -e "$receipt" ] || [ -L "$receipt" ]; then
        runtime_receipt_verify "$slot" || return 1
        # Verified official bytes may upgrade a local install's provenance.
        if [ "$runtime_origin" != installer-local ] && [ "$receipt_origin" = installer-local ]; then
            printf '%s\n' "$runtime_origin" > "$stage/receipt-origin" || return 1
            mv "$stage/receipt-origin" "$receipt/origin" || return 1
        fi
    else
        mkdir "$stage/receipt" || return 1
        printf '2\n' > "$stage/receipt/protocol" || return 1
        printf '%s\n' "$runtime_origin" > "$stage/receipt/origin" || return 1
        printf '%s\n' "$receipt_tree" > "$stage/receipt/tree" || return 1
        if [ "$(cat "$destination/share/panackelty/management-protocol")" = 3 ]; then
            manager_file "$destination/share/panackelty/runtime-entry" || return 1
            [ "$(cat "$destination/share/panackelty/runtime-entry")" = 1 ] || return 1
            manager_file "$destination/share/panackelty/invocation-lifetime" || return 1
            [ "$(wc -c < "$destination/share/panackelty/invocation-lifetime")" -eq 2 ] &&
                [ "$(cat "$destination/share/panackelty/invocation-lifetime")" = 1 ] || return 1
            printf '1\n' > "$stage/receipt/entry" || return 1
        fi
        mv "$stage/receipt" "$receipt" || return 1
    fi
}
