# Sourced by the installer while its selected mutation lock is held.
activate_protected() {
    manager_root=$prefix
    . "$destination/libexec/panackelty/manager.sh"
    . "$destination/libexec/panackelty/http-ownership.sh"
    app_store=$HOME/.local/share/panackelty/applications-v1
    protected_journal=$prefix/migration-v3
    protected_gate=false; protected_mutation=false; protected_legacy_gate=false
    protected_committed=false
    protected_transition=true
    protected_reselect=true
    manager_protocol=2
    # An exact post-commit retry may only complete projections. It must never
    # republish the journal's registry or overwrite a newer selection.
    if exists "$protected_journal"; then
        manager_owned_dir "$protected_journal" || fail 'invalid migration journal'
        for field in old new runtime bundle transaction command current; do manager_file "$protected_journal/$field" || fail 'incomplete migration journal'; done
        [ "$(cat "$prefix/active")" = "$(cat "$protected_journal/new")" ] || fail 'migration journal does not match the active generation; preserve for inspection'
        [ "$(cat "$protected_journal/runtime")" = "releases/$slot" ] || fail 'recovery requires the same verified archive'
        manager_open || fail 'invalid committed recovery generation'
        [ "$manager_runtime" = "releases/$slot" ] || fail 'recovery runtime mismatch'
        protected_committed=true
    fi
    if ! "$protected_committed"; then
        previous_runtime=; source_registry=
        if exists "$prefix/active"; then
            manager_open || fail 'invalid committed generation'
            source_registry=$manager_generation/registry; previous_runtime=$manager_runtime
            if [ "$manager_protocol" != 3 ]; then
                [ "$migrate" = true ] || fail 'stop legacy tools and background work, then use --migrate-managed-state'
            else
                protected_transition=false
                if [ "$manager_runtime" = "releases/$slot" ]; then previous_runtime=$manager_previous; protected_reselect=false; fi
            fi
        elif [ -n "$previous_current" ]; then
            [ "$migrate" = true ] || fail 'stop legacy tools and background work, then use --migrate-managed-state'
        fi
        for directory in "$HOME/.local/share" "$HOME/.local/share/panackelty" "$app_store"; do
            [ -e "$directory" ] || mkdir "$directory"
            manager_owned_dir "$directory" || fail 'unsafe application store'
        done
        if exists "$app_store/.owner" && [ "$(cat "$app_store/.owner")" = panackelty-applications-v1 ] && [ -s "$app_store/registry" ]; then
            [ "$migrate" = true ] || fail 'stop legacy tools and background work, then use --migrate-managed-state'
        fi
        if ! exists "$app_store/.owner"; then
            printf 'panackelty-applications-v1\n' > "$app_store/.owner"
            mkdir "$app_store/versions"; : > "$app_store/registry"
        fi
        manager_file "$app_store/.owner" || fail 'invalid application owner'
        case "$(cat "$app_store/.owner")" in panackelty-applications-v1|panackelty-applications-v2|panackelty-applications-v3) ;; *) fail 'unknown application owner';; esac
        manager_owned_dir "$app_store/versions" || fail 'invalid application versions'
        if [ -z "$source_registry" ]; then source_registry=$app_store/registry; fi
        manager_registry "$source_registry" || fail 'invalid application registry'
        if [ "${manager_protocol:-2}" != 3 ]; then
            # Existing v2 install_lock is the old mutation lock. Fresh/v1
            # installations own .lock and must also exclude old v2 mutations.
            if [ "$install_lock" != "$prefix/.manager-lock" ]; then
                mkdir "$prefix/.manager-lock" || fail 'legacy mutation is active or uncertain'
                manager_shared_lock=true
            fi
            if [ ! -e "$app_store/.lock" ]; then mkdir "$app_store/.lock"; manager_app_lock=true
            else manager_file "$app_store/.lock/migrated" || fail 'legacy application mutation is active or uncertain'; fi
            mkdir "$app_store/.use-lock" || fail 'legacy launch is active or uncertain'
            protected_legacy_gate=true
            if [ -d "$app_store/leases" ]; then
                protected_roots=$(find "$app_store/leases" -mindepth 1 -maxdepth 1 -print) || fail 'cannot enumerate legacy leases'
                [ -z "$protected_roots" ] || fail 'active or uncertain legacy invocations prevent migration'
            fi
            mkdir "$prefix/.manager-lock-v3" || fail 'protected mutation is active or uncertain'
            protected_mutation=true
        fi
    fi
    if "$protected_committed"; then
        manager_migration_create_lock "$prefix/.launch-lock-v3" "$protected_journal" launch "$(cat "$protected_journal/transaction")" || fail 'cannot reacquire migration launch lock'
    else mkdir "$prefix/.launch-lock-v3" || fail 'protected launch is active or uncertain'; fi
    protected_gate=true
    for directory in generations roots-v3; do
        [ -e "$prefix/$directory" ] || mkdir "$prefix/$directory"
        manager_owned_dir "$prefix/$directory" || fail 'unsafe protected storage'
    done
    protected_roots=$(find "$prefix/roots-v3" -mindepth 1 -maxdepth 1 -print) || fail 'cannot enumerate execution roots'
    if "$protected_transition"; then [ -z "$protected_roots" ] || fail 'active or uncertain invocations prevent installer activation'; fi
    if ! exists "$prefix/bootstrap-v3"; then
        mkdir "$stage/bootstrap-v3"
        for pair in protected-entry.sh:dispatcher manager.sh:manager.sh entry-library.sh:entry-library.sh application-runner:supervisor; do
            input=${pair%:*}; output=${pair#*:}
            cp "$destination/libexec/panackelty/$input" "$stage/bootstrap-v3/$output"
            chmod 700 "$stage/bootstrap-v3/$output"
        done
        printf '3\n' > "$stage/bootstrap-v3/entry-protocol"
        for output in dispatcher manager.sh entry-library.sh supervisor entry-protocol; do
            manager_hash < "$stage/bootstrap-v3/$output" > "$stage/bootstrap-v3/$output.sha256"
        done
        mv "$stage/bootstrap-v3" "$prefix/bootstrap-v3"
    fi
    manager_owned_dir "$prefix/bootstrap-v3" || fail 'unsafe protected entry bundle'
    for output in dispatcher manager.sh entry-library.sh supervisor entry-protocol; do
        manager_file "$prefix/bootstrap-v3/$output" && manager_file "$prefix/bootstrap-v3/$output.sha256" || fail 'invalid entry bundle'
        [ "$(manager_hash < "$prefix/bootstrap-v3/$output")" = "$(cat "$prefix/bootstrap-v3/$output.sha256")" ] || fail 'entry bundle changed'
    done
    protected_bundle=$(cat "$prefix/bootstrap-v3/"*.sha256 | manager_hash)
    if ! "$installer_admission"; then
        [ ! -L "$prefix/.admission-v3" ] || fail 'invalid admission file'
        exec 8>> "$prefix/.admission-v3"
        "$prefix/bootstrap-v3/supervisor" --lock-admission "$prefix/.admission-v3" || fail 'entry or recovery is active'
        installer_admission=true
    fi
    if "$protected_committed"; then
        [ "$protected_bundle" = "$(cat "$protected_journal/bundle")" ] || fail 'recovery entry bundle mismatch'
    else
        "$runtime_vm" run "$runtime_package_tool" app-reserved > "$stage/reserved"
        while read -r name revision digest || [ -n "$name" ]; do
            if [ "$name" = http-server ]; then
                http_candidate_owns "$destination" && http_owned_revision "$runtime_vm" "$runtime_package_tool" "$app_store/versions/$revision" "$digest" || fail 'candidate cannot retain official HTTP ownership; restore bundled selection before switching'
            elif grep -Fxq "$name" "$stage/reserved"; then fail "application conflicts with core command: $name"; fi
            "$runtime_vm" run "$runtime_package_tool" app-verify "$app_store/versions/$revision" "$digest" >/dev/null || fail 'application pin failed verification'
        done < "$source_registry"
        if "$protected_reselect"; then
            manager_stage_generation "releases/$slot" "$previous_runtime" "$source_registry" || fail 'cannot prepare protected generation'
        else manager_new=$manager_generation; fi
        mkdir "$stage/migration-v3"
        printf '%s\n' "$manager_active_before" > "$stage/migration-v3/old"
        printf '%s\n' "${manager_new##*/}" > "$stage/migration-v3/new"
        printf 'releases/%s\n' "$slot" > "$stage/migration-v3/runtime"
        printf '%s\n' "$protected_bundle" > "$stage/migration-v3/bundle"
        printf '%s\n' "${stage##*/}" > "$stage/migration-v3/transaction"
        protected_old_command=
        if [ -L "$command_path" ]; then protected_old_command=$(readlink "$command_path"); fi
        printf '%s\n' "$protected_old_command" > "$stage/migration-v3/command"
        printf '%s\n' "$previous_current" > "$stage/migration-v3/current"
        protected_transaction=${stage##*/}
        # The journal identifies the locks it owns. Recovery must not remove a
        # replacement acquired by a different installer or ordinary entry.
        for owned_lock in "$prefix/.manager-lock-v3" "$prefix/.launch-lock-v3"; do
            printf '%s\n' "$protected_transaction" > "$owned_lock/migration"
        done
        if "$protected_transition"; then
            for owned_lock in "$prefix/.lock" "$prefix/.manager-lock" "$app_store/.lock" "$app_store/.use-lock"; do
                if [ -d "$owned_lock" ] && [ ! -e "$owned_lock/migrated" ]; then
                    printf '%s\n' "$protected_transaction" > "$owned_lock/migration"
                fi
            done
        fi
        mv "$stage/migration-v3" "$protected_journal"
        if "$protected_reselect"; then manager_commit_generation || fail 'protected activation failed'; fi
        protected_committed=true; activated=true
    fi
    # All remaining writes are repairable projections of this exact generation.
    printf 'panackelty-installer-v3\n' > "$stage/owner"; mv "$stage/owner" "$prefix/.installer"
    printf 'panackelty-applications-v3\n' > "$stage/owner"; mv "$stage/owner" "$app_store/.owner"
    for barrier in "$prefix/.lock" "$prefix/.manager-lock" "$app_store/.lock" "$app_store/.use-lock"; do
        [ -e "$barrier" ] || mkdir "$barrier"
        manager_owned_dir "$barrier" || fail 'invalid legacy migration barrier'
        printf 'migrated to protocol 3; do not remove\n' > "$barrier/migrated"
        rm -f "$barrier/migration"
    done
    if ! "$system_dispatch"; then
        ln -s "$prefix/bootstrap-v3/dispatcher" "$stage/command"
        if [ "$platform" = linux-x86_64 ]; then mv -fT "$stage/command" "$command_path"; else mv -fh "$stage/command" "$command_path"; fi
    fi
    ln -s "releases/$slot" "$stage/current"
    if [ "$platform" = linux-x86_64 ]; then mv -fT "$stage/current" "$prefix/current"; else mv -fh "$stage/current" "$prefix/current"; fi
    printf '%s\n' "$bin_dir" > "$stage/command-directory"; mv "$stage/command-directory" "$prefix/command-directory"
    [ "$path_mode" != yes ] || fresh_lookup || fail 'fresh-shell lookup failed'
    protected_token=$(cat "$protected_journal/transaction")
    manager_migration_inventory "$protected_journal" || fail 'unexpected migration journal entries'
    protected_gate=false; protected_mutation=false
    manager_migration_retire_lock "$prefix/.launch-lock-v3" "$protected_journal" launch "$protected_token" || fail 'cannot retire migration launch lock'
    manager_migration_retire_lock "$prefix/.manager-lock-v3" "$protected_journal" mutation "$protected_token" || fail 'cannot retire migration mutation lock'
    manager_migration_archive "$protected_journal" || fail 'cannot complete migration journal'
    manager_completed=true; activated=true
    printf 'Installed %s\nCommand: %s\n' "$reported" "$command_path"
}
