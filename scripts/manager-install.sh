# Sourced from a verified distribution under the installer's mutation lock.
activate_managed() {
    manager_root=$prefix
    . "$destination/libexec/panackelty/manager.sh"
    . "$destination/libexec/panackelty/http-ownership.sh"
    manager_owned_dir "$prefix" || fail 'unsafe manager root'
    if [ ! -f "$prefix/active" ] && [ -n "$previous_current" ]; then
        [ "$migrate" = true ] || fail 'stop legacy tools and installers, then repeat with --migrate-managed-state'
    fi
    for directory in "$HOME" "$HOME/.local" "$HOME/.local/share" "$HOME/.local/share/panackelty"; do
        if ! exists "$directory"; then mkdir "$directory"; fi
        safe_directory "$directory"
        manager_owned_dir "$directory" || fail 'unsafe application storage ancestor'
    done
    app_store=$HOME/.local/share/panackelty/applications-v1
    if exists "$app_store"; then
        manager_owned_dir "$app_store" || fail 'unsafe application store'
        manager_file "$app_store/.owner" || fail 'missing application ownership'
        case "$(cat "$app_store/.owner")" in
            panackelty-applications-v1)
                if [ ! -f "$prefix/active" ]; then
                    [ "$migrate" = true ] || fail 'stop tools and background work, then repeat with --migrate-managed-state'
                fi ;;
            panackelty-applications-v2) [ -f "$prefix/active" ] || fail 'missing committed generation for migrated applications' ;;
            *) fail 'unrecognised application store' ;;
        esac
    else
        mkdir "$app_store"
        printf 'panackelty-applications-v1\n' > "$app_store/.owner"
        mkdir "$app_store/versions"
        : > "$app_store/registry"
    fi
    manager_owned_dir "$app_store/versions" || fail 'unsafe application revisions'
    if [ ! -f "$prefix/active" ]; then
        mkdir "$app_store/.lock" 2>/dev/null || fail 'application mutation is active or interrupted'
        manager_app_lock=true
        mkdir "$prefix/.manager-lock" 2>/dev/null || fail 'manager migration is active or interrupted'
        manager_shared_lock=true
    fi
    mkdir "$app_store/.use-lock" 2>/dev/null || fail 'application maintenance is active or interrupted'
    manager_use_lock=true
    if ! exists "$app_store/leases"; then mkdir "$app_store/leases"; fi
    manager_owned_dir "$app_store/leases" || fail 'unsafe application leases'
    if [ ! -f "$prefix/active" ]; then
        [ -z "$(find "$app_store/leases" -mindepth 1 -maxdepth 1 -print)" ] || fail 'stop tools; active or uncertain invocations prevent migration'
    fi
    if exists "$prefix/active"; then
        manager_open || fail 'invalid committed generation'
        source_registry=$manager_generation/registry
        previous_runtime=$manager_runtime
        if [ "$manager_runtime" = "releases/$slot" ]; then previous_runtime=$manager_previous; fi
    else
        source_registry=$app_store/registry
        previous_runtime=
        manager_registry "$source_registry" || fail 'invalid legacy registry'
    fi
    # Validate actual pins, not only registry syntax, before changing ownership.
    vm=$destination/libexec/panackelty/panack-vm
    package_tool=$destination/share/panackelty/panack-packages-v1.bc
    "$vm" run "$package_tool" app-reserved > "$stage/reserved"
    while read -r name revision digest || [ -n "$name" ]; do
        if [ "$name" = http-server ]; then
            http_candidate_owns "$destination" && http_owned_revision "$vm" "$package_tool" "$app_store/versions/$revision" "$digest" || fail 'candidate cannot retain official HTTP ownership; restore bundled selection before switching'
        elif grep -Fqx "$name" "$stage/reserved"; then fail "application command conflicts with core command: $name"; fi
        "$vm" run "$package_tool" app-verify "$app_store/versions/$revision" "$digest" >/dev/null || fail 'application revision failed migration verification'
    done < "$source_registry"
    if ! exists "$prefix/generations"; then mkdir "$prefix/generations"; fi
    manager_owned_dir "$prefix/generations" || fail 'unsafe generation store'
    if exists "$prefix/bootstrap"; then
        manager_owned_dir "$prefix/bootstrap" || fail 'unsafe bootstrap directory'
        for output in manager.sh dispatcher; do
            manager_file "$prefix/bootstrap/$output" || fail 'unsafe dispatcher file'
            manager_file "$prefix/bootstrap/$output.sha256" || fail 'missing bootstrap identity'
            [ "$(manager_hash < "$prefix/bootstrap/$output")" = "$(cat "$prefix/bootstrap/$output.sha256")" ] || fail 'modified stable bootstrap; preserve for inspection'
        done
    else
        mkdir "$stage/bootstrap"
        for pair in manager.sh:manager.sh bootstrap-dispatch.sh:dispatcher; do
            input=${pair%:*}; output=${pair#*:}
            cp "$destination/libexec/panackelty/$input" "$stage/bootstrap/$output"
            chmod 700 "$stage/bootstrap/$output"
            manager_hash < "$stage/bootstrap/$output" > "$stage/bootstrap/$output.sha256"
        done
        # A bootstrap and both identities become visible together. Before this
        # rename interrupted copies remain private, disposable installer staging.
        mv "$stage/bootstrap" "$prefix/bootstrap"
    fi
    if ! "$system_dispatch"; then
        if [ -L "$command_path" ]; then manager_old_command=$(readlink "$command_path"); fi
        ln -s "$prefix/bootstrap/dispatcher" "$stage/manager-command"
        if [ "$platform" = linux-x86_64 ]; then mv -fT "$stage/manager-command" "$command_path"; else mv -fh "$stage/manager-command" "$command_path"; fi
        manager_command_changed=true
    fi
    if [ "$path_mode" = yes ]; then fresh_lookup || fail 'fresh-shell command lookup failed before manager activation'; fi
    if exists "$prefix/active" && [ "$manager_runtime" = "releases/$slot" ]; then
        : # Same selected identity must preserve generation and previous selection.
    else
        manager_publish "releases/$slot" "$previous_runtime" "$source_registry" || fail 'manager generation activation failed'
    fi
    # Commit has happened. Legacy mutations remain excluded by both locks until
    # their ownership markers are replaced. Interrupted completion keeps locks.
    activated=true
    printf 'panackelty-installer-v2\n' > "$stage/installer-owner"
    mv "$stage/installer-owner" "$prefix/.installer"
    printf 'panackelty-applications-v2\n' > "$stage/application-owner"
    mv "$stage/application-owner" "$app_store/.owner"
    # Keep old lock names permanently occupied: even a v1 process paused after
    # its ownership check cannot later acquire permission to mutate this layout.
    manager_owned_dir "$prefix/.lock" || fail 'unsafe legacy installer lock'
    manager_owned_dir "$app_store/.lock" || fail 'unsafe legacy application lock'
    printf 'migrated to protocol 2; do not remove\n' > "$prefix/.lock/migrated"
    printf 'migrated to protocol 2; do not remove\n' > "$app_store/.lock/migrated"
    ln -s "releases/$slot" "$stage/current"
    if [ "$platform" = linux-x86_64 ]; then mv -fT "$stage/current" "$prefix/current"; else mv -fh "$stage/current" "$prefix/current"; fi
    printf '%s\n' "$bin_dir" > "$stage/command-directory"
    mv "$stage/command-directory" "$prefix/command-directory"
    manager_completed=true
    printf 'Installed %s\nCommand: %s\n' "$reported" "$command_path"
}
