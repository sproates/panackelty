#!/bin/sh
# Optional user-owned installer. Inspect this file before executing it.
main() {
set -eu
LC_ALL=C
export LC_ALL
umask 077
fail() { printf 'panack installer: %s\n' "$*" >&2; exit 1; }
version=0.1.0-alpha.19
remove=false
path_mode=ask
bin_dir=
local_archive=
local_digest=
migrate=false
recover=false
prepare_only=false
retain_explicit=false
while [ "$#" -gt 0 ]; do
    case "$1" in
        --version) [ "$#" -ge 2 ] || fail '--version requires a value'; version=$2; shift ;;
        --uninstall) remove=true ;;
        --configure-path) path_mode=yes ;;
        --no-configure-path) path_mode=no ;;
        --migrate-managed-state) migrate=true ;;
        --recover-managed-state) recover=true; migrate=true ;;
        --prepare-toolchain) prepare_only=true; retain_explicit=true; path_mode=no ;;
        --prepare-update) prepare_only=true; retain_explicit=false; path_mode=no ;;
        --bin-dir) [ "$#" -ge 2 ] || fail '--bin-dir requires a value'; bin_dir=$2; shift ;;
        --archive) [ "$#" -ge 2 ] || fail '--archive requires a value'; local_archive=$2; shift ;;
        --sha256) [ "$#" -ge 2 ] || fail '--sha256 requires a value'; local_digest=$2; shift ;;
        --help) printf '%s\n' 'Usage: sh install.sh [--version VERSION | --uninstall] [--configure-path | --no-configure-path] [--bin-dir PATH]' 'Offline: --archive PATH --sha256 DIGEST --version VERSION' 'Migration: --migrate-managed-state acknowledges that legacy tools and installers have stopped.' 'Recovery: --recover-managed-state requires the same verified archive and all related processes stopped.' 'Uses $HOME/.local/opt/panackelty-installer. Offers Bash/zsh PATH setup; do not run with sudo.'; exit 0 ;;
        *) fail "unknown argument: $1" ;;
    esac
    shift
done
if "$prepare_only"; then
    [ "$remove" = false ] && [ -z "$local_archive" ] && [ -z "$local_digest" ] || fail 'toolchain preparation requires official acquisition'
    path_mode=no
    [ -f "${HOME:-}/.local/opt/panackelty-installer/active" ] || fail 'toolchain preparation requires a managed installation'
fi
printf '%s\n' "$version" | awk 'NR!=1 || $0!~/^[0-9]+\.[0-9]+\.[0-9]+(-[a-z]+\.[0-9]+)?$/ {bad=1} END {exit (bad || NR!=1)}' || fail 'invalid version'
case "${HOME:-}" in /*) ;; *) fail 'HOME must be an absolute path' ;; esac
case "$HOME" in *'
'*) fail 'HOME must not contain a newline' ;; esac
[ -z "${SUDO_USER:-}" ] || fail 'run as your own user without sudo'
prefix=$HOME/.local/opt/panackelty-installer
system_dispatch=false
if [ -z "$bin_dir" ]; then
    if [ -f "$prefix/command-directory" ] && [ ! -L "$prefix/command-directory" ]; then
        bin_dir=$(cat "$prefix/command-directory")
    elif [ -L "$HOME/.local/bin/panack" ] && [ "$(readlink "$HOME/.local/bin/panack")" = "$prefix/current/bin/panack" ]; then
        # Older terminal installs predate command-directory metadata. Preserve
        # their owned link even when a system package has since been installed.
        bin_dir=$HOME/.local/bin
    elif [ -L /usr/local/bin/panack ] && [ "$(readlink /usr/local/bin/panack)" = /Library/Panackelty/current/bootstrap ]; then
        bin_dir=/usr/local/bin
    else
        bin_dir=$HOME/.local/bin
    fi
fi
case "$bin_dir" in /*) ;; *) fail '--bin-dir must be absolute' ;; esac
case "$bin_dir" in *:*|*'
'*) fail 'command directory must not contain colon or newline' ;; esac
command_path=$bin_dir/panack
if [ "$command_path" = /usr/local/bin/panack ] && [ -L "$command_path" ] &&
    [ "$(readlink "$command_path")" = /Library/Panackelty/current/bootstrap ]; then
    [ "$(cat /Library/Panackelty/.installer 2>/dev/null)" = panackelty-system-v1 ] &&
        { [ "$(cat /Library/Panackelty/current/protocol 2>/dev/null)" = 1 ] || [ "$(cat /Library/Panackelty/current/protocol 2>/dev/null)" = 2 ] || [ "$(cat /Library/Panackelty/current/protocol 2>/dev/null)" = 3 ]; } || fail 'update the macOS package before upgrading this user installation'
    system_dispatch=true
    path_mode=no
fi
exists() { [ -e "$1" ] || [ -L "$1" ]; }
owned_link() { [ -L "$command_path" ] && { [ "$(readlink "$command_path")" = "$prefix/current/bin/panack" ] || [ "$(readlink "$command_path")" = "$prefix/bootstrap/dispatcher" ] || [ "$(readlink "$command_path")" = "$prefix/bootstrap-v3/dispatcher" ]; }; }
# Never follow user-selected symlink ancestors when creating managed state.
safe_directory() {
    parent=$1
    while [ "$parent" != / ]; do
        if [ -L "$parent" ]; then
            case "$parent:$(readlink "$parent")" in
                /var:private/var|/var:/private/var|/tmp:private/tmp|/tmp:/private/tmp) ;;
                *) fail "refusing symlinked directory: $parent" ;;
            esac
        fi
        if [ -e "$parent" ]; then
            [ -d "$parent" ] || fail "not a directory: $parent"
        fi
        parent=${parent%/*}; [ -n "$parent" ] || parent=/
    done
}
safe_directory "$prefix"
safe_directory "$bin_dir"
if exists "$command_path"; then "$system_dispatch" || owned_link || fail "refusing unrelated command: $command_path"; fi
if exists "$prefix"; then
    [ -d "$prefix" ] && [ ! -L "$prefix" ] && [ -O "$prefix" ] || fail "refusing unrelated location: $prefix"
    [ -f "$prefix/.installer" ] && [ ! -L "$prefix/.installer" ] || fail "refusing unmarked location: $prefix"
    case "$(cat "$prefix/.installer")" in panackelty-installer-v1|panackelty-installer-v2|panackelty-installer-v3) ;; *) fail "refusing unmarked location: $prefix" ;; esac
else
    if "$remove"; then
        if owned_link; then rm "$command_path"; fi
        printf '%s\n' 'Nothing installed; any owned command link removed.'
        exit 0
    fi
    mkdir -p "$HOME/.local/opt"
    mkdir "$prefix" || fail "cannot create $prefix"
    printf '%s\n' panackelty-installer-v1 > "$prefix/.installer"
fi
recovery_committed=false
installer_admission=false
if [ -d "$prefix/bootstrap-v3" ]; then
    for admission_record in "$prefix/bootstrap-v3" "$prefix/bootstrap-v3/supervisor" "$prefix/bootstrap-v3/supervisor.sha256"; do
        [ ! -L "$admission_record" ] && [ -O "$admission_record" ] || fail 'unsafe admission helper'
        admission_mode=$(find "$admission_record" -prune \( -perm -002 -o -perm -020 \) -print) || fail 'cannot inspect admission helper'
        [ -z "$admission_mode" ] || fail 'admission helper writable by another user'
    done
    if command -v sha256sum >/dev/null; then admission_hash=$(sha256sum < "$prefix/bootstrap-v3/supervisor"); else admission_hash=$(shasum -a 256 < "$prefix/bootstrap-v3/supervisor"); fi
    [ "${admission_hash%% *}" = "$(cat "$prefix/bootstrap-v3/supervisor.sha256")" ] || fail 'admission helper changed'
    [ ! -L "$prefix/.admission-v3" ] || fail 'invalid admission file'
    exec 8>> "$prefix/.admission-v3"
    "$prefix/bootstrap-v3/supervisor" --lock-admission "$prefix/.admission-v3" || fail 'entry, installer or recovery is active'
    installer_admission=true
fi
trap 'if "$installer_admission"; then exec 8>&-; fi' 0
if ! "$recover" && exists "$prefix/migration-v3"; then fail 'finish interrupted migration with --recover-managed-state'; fi
if "$recover"; then
    # Explicit owner acknowledgement: every installer, tool and detached child
    # has stopped. No PID or timeout is treated as evidence of quiescence.
    journal=$prefix/migration-v3
    [ -d "$journal" ] && [ ! -L "$journal" ] && [ -O "$journal" ] || fail 'no owned migration journal to recover'
    for field in old new runtime bundle transaction command current; do
        [ -f "$journal/$field" ] && [ ! -L "$journal/$field" ] && [ -O "$journal/$field" ] && [ "$(wc -c < "$journal/$field")" -le 4096 ] || fail 'invalid migration recovery record'
    done
    recovery_active=
    if exists "$prefix/active"; then
        [ -f "$prefix/active" ] && [ ! -L "$prefix/active" ] || fail 'invalid recovery selector'
        recovery_active=$(cat "$prefix/active")
    fi
    if [ "$recovery_active" = "$(cat "$journal/new")" ]; then recovery_committed=true
    elif [ "$recovery_active" != "$(cat "$journal/old")" ]; then fail 'journal is stale; no recovery changes made'; fi
    # Validate immutable bundle and committed/prepared records before unlocking
    # anything. The admission lock excludes both entry and another installer.
    for recovery_file in manager.sh entry-library.sh dispatcher supervisor entry-protocol; do
        [ -f "$prefix/bootstrap-v3/$recovery_file" ] && [ ! -L "$prefix/bootstrap-v3/$recovery_file" ] && [ -O "$prefix/bootstrap-v3/$recovery_file" ] || fail 'unsafe recovery bundle'
        [ -f "$prefix/bootstrap-v3/$recovery_file.sha256" ] && [ ! -L "$prefix/bootstrap-v3/$recovery_file.sha256" ] || fail 'missing recovery bundle identity'
        if command -v sha256sum >/dev/null; then recovery_hash=$(sha256sum < "$prefix/bootstrap-v3/$recovery_file"); else recovery_hash=$(shasum -a 256 < "$prefix/bootstrap-v3/$recovery_file"); fi
        [ "${recovery_hash%% *}" = "$(cat "$prefix/bootstrap-v3/$recovery_file.sha256")" ] || fail 'recovery bundle changed'
    done
    . "$prefix/bootstrap-v3/manager.sh"
    manager_root=$prefix
    recovery_bundle=$(cat "$prefix/bootstrap-v3/"*.sha256 | manager_hash)
    [ "$recovery_bundle" = "$(cat "$journal/bundle")" ] || fail 'migration bundle identity changed'
    if [ -n "$recovery_active" ]; then manager_open || fail 'invalid committed recovery generation'; fi
    recovery_new=$(cat "$journal/new")
    printf '%s\n' "$recovery_new" | awk 'NR!=1 || $0!~/^gen\.[A-Za-z0-9]+$/ {bad=1} END {exit (bad || NR!=1)}' || fail 'invalid prepared generation name'
    manager_validate_generation "$prefix/generations/$recovery_new" || fail 'invalid prepared recovery generation'
    [ "$manager_runtime" = "$(cat "$journal/runtime")" ] || fail 'recovery runtime identity changed'
    recovery_roots=$(find "$prefix/roots-v3" -mindepth 1 -maxdepth 1 -print) || fail 'cannot enumerate recovery roots'
    [ -z "$recovery_roots" ] || fail 'active or uncertain roots prevent recovery; resolve them first'
    recovery_transaction=$(cat "$journal/transaction")
    printf '%s\n' "$recovery_transaction" | awk 'NR!=1 || $0!~/^\.stage\.[A-Za-z0-9]+$/ {bad=1} END {exit (bad || NR!=1)}' || fail 'invalid recovery transaction'
    recovery_current=
    if exists "$prefix/current"; then [ -L "$prefix/current" ] || fail 'current projection changed'; recovery_current=$(readlink "$prefix/current"); fi
    [ "$recovery_current" = "$(cat "$journal/current")" ] || [ "$recovery_current" = "$(cat "$journal/runtime")" ] || fail 'current projection no longer belongs to this migration'
    recovery_command=
    if exists "$command_path"; then [ -L "$command_path" ] || fail 'command projection changed'; recovery_command=$(readlink "$command_path"); fi
    [ "$recovery_command" = "$(cat "$journal/command")" ] || [ "$recovery_command" = "$prefix/bootstrap-v3/dispatcher" ] || fail 'command projection no longer belongs to this migration'
    # Validate every lock before removing any. Missing locks are not permission
    # to steal a replacement transaction's protection.
    manager_migration_inventory "$journal" || fail 'unexpected migration journal entries'
    for recovery_lock in "$prefix/.launch-lock-v3" "$prefix/.manager-lock-v3"; do
        if exists "$recovery_lock"; then
            manager_migration_lock_owned "$recovery_lock" "$recovery_transaction" || fail 'lock changed or belongs to another transaction'
        fi
    done
    if ! "$recovery_committed"; then
        for recovery_lock in "$prefix/.lock" "$prefix/.manager-lock" "$HOME/.local/share/panackelty/applications-v1/.lock" "$HOME/.local/share/panackelty/applications-v1/.use-lock"; do
            if exists "$recovery_lock" && [ ! -e "$recovery_lock/migrated" ]; then
                manager_migration_lock_owned "$recovery_lock" "$recovery_transaction" || fail 'legacy lock changed or belongs to another transaction'
            fi
        done
    fi
    manager_migration_retire_lock "$prefix/.launch-lock-v3" "$journal" launch "$recovery_transaction" || fail 'cannot retire interrupted launch lock'
    manager_migration_retire_lock "$prefix/.manager-lock-v3" "$journal" mutation "$recovery_transaction" || fail 'cannot retire interrupted mutation lock'
    if exists "$prefix/$recovery_transaction"; then
        manager_owned_dir "$prefix/$recovery_transaction" || fail 'migration staging changed ownership'
        rm -rf "$prefix/$recovery_transaction"
    fi
    if ! "$recovery_committed"; then
        for recovery_lock in "$prefix/.lock" "$prefix/.manager-lock" "$HOME/.local/share/panackelty/applications-v1/.lock" "$HOME/.local/share/panackelty/applications-v1/.use-lock"; do
            if [ -d "$recovery_lock" ] && [ ! -L "$recovery_lock" ] && [ -O "$recovery_lock" ] && [ ! -e "$recovery_lock/migrated" ]; then
                case "$recovery_lock" in
                    "$prefix/.lock") recovery_label=legacy-installer ;;
                    "$prefix/.manager-lock") recovery_label=legacy-manager ;;
                    */.use-lock) recovery_label=legacy-gate ;;
                    *) recovery_label=legacy-app ;;
                esac
                manager_migration_retire_lock "$recovery_lock" "$journal" "$recovery_label" "$recovery_transaction" || fail 'cannot retire legacy migration lock'
            fi
        done
        manager_migration_archive "$journal" || fail 'cannot archive uncommitted migration'
    fi
fi
install_lock=$prefix/.lock
if [ "$(cat "$prefix/.installer")" = panackelty-installer-v2 ] || exists "$prefix/active"; then
    [ -f "$prefix/active" ] && [ ! -L "$prefix/active" ] && [ -O "$prefix/active" ] && [ "$(wc -c < "$prefix/active")" -le 80 ] || fail 'invalid committed selector; preserve the installation for repair'
    awk 'NR!=1 || $0!~/^gen\.[A-Za-z0-9]+$/ {bad=1} END {exit (bad || NR!=1)}' "$prefix/active" || fail 'invalid committed selector'
fi
if [ -e "$prefix/active" ] || [ -L "$prefix/active" ]; then install_lock=$prefix/.manager-lock; fi
if [ "$(cat "$prefix/.installer")" = panackelty-installer-v3 ] || "$recovery_committed"; then install_lock=$prefix/.manager-lock-v3; fi
if "$recovery_committed"; then
    manager_migration_create_lock "$install_lock" "$journal" mutation "$recovery_transaction" || fail 'cannot reacquire migration mutation lock'
else mkdir "$install_lock" 2>/dev/null || fail "installation locked: $install_lock (see README interruption recovery)"; fi
if ! "$recover"; then installer_admission=false; exec 8>&-; fi
stage=
profiles=
activated=false
current_changed=false
created_link=false
previous_current=
manager_started=false
manager_completed=false
manager_app_lock=false
manager_shared_lock=false
manager_use_lock=false
manager_command_changed=false
manager_old_command=
manager_active_before=
protected_gate=false
protected_mutation=false
protected_legacy_gate=false
protected_transaction=
if [ -f "$prefix/active" ] && [ ! -L "$prefix/active" ]; then manager_active_before=$(cat "$prefix/active"); fi
cleanup() {
    if [ -n "$protected_transaction" ] && [ ! -d "$prefix/migration-v3" ]; then
        for owned_lock in "$prefix/.manager-lock-v3" "$prefix/.launch-lock-v3" "$prefix/.lock" "$prefix/.manager-lock" "${app_store:-$prefix}/.lock" "${app_store:-$prefix}/.use-lock"; do
            if [ -f "$owned_lock/migration" ] && [ ! -L "$owned_lock/migration" ] && [ "$(cat "$owned_lock/migration")" = "$protected_transaction" ]; then rm "$owned_lock/migration"; fi
        done
    fi
    if "$manager_started" && [ -f "$prefix/active" ] && [ "$(cat "$prefix/active")" != "$manager_active_before" ]; then activated=true; fi
    if ! "$activated" && "$manager_command_changed"; then
        if [ -n "$manager_old_command" ]; then
            ln -s "$manager_old_command" "$stage/old-command"
            if [ "$platform" = linux-x86_64 ]; then mv -fT "$stage/old-command" "$command_path"; else mv -fh "$stage/old-command" "$command_path"; fi
        elif owned_link; then rm "$command_path"; fi
    fi
    if ! "$activated" && "$current_changed"; then
        if [ -n "$previous_current" ]; then
            ln -s "$previous_current" "$stage/rollback"
            if [ "$platform" = linux-x86_64 ]; then mv -fT "$stage/rollback" "$prefix/current"; else mv -fh "$stage/rollback" "$prefix/current"; fi
        else
            rm "$prefix/current"
        fi
        if "$created_link" && owned_link; then rm "$command_path"; fi
    fi
    if ! "$activated" && [ -n "$stage" ] && [ -f "$stage/profile-list" ]; then
        while IFS= read -r index; do
            record=$prefix/profiles/$index
            target=$(cat "$record/path")
            if [ -f "$target" ] && [ ! -L "$target" ] && cmp -s "$target" "$record/new"; then
                if [ -f "$record/existed" ]; then cp -p "$record/old" "$target"; else rm "$target"; fi
                rm -rf "$record"
            fi
        done < "$stage/profile-list"
    fi
    [ -z "$stage" ] || rm -rf "$stage"
    if [ -d "$prefix/migration-v3" ]; then
        printf 'Protected migration interrupted. Stop all tools, background work and installers, then repeat the same archive with --recover-managed-state. Keep the migration journal and legacy barriers.\n' >&2
    elif "$manager_completed" && [ "$(cat "$prefix/.installer")" = panackelty-installer-v3 ]; then
        : # Lock ownership moved atomically into migration history. A new
          # mutation may already own the original name; never remove it here.
    elif "$manager_started" && "$activated" && ! "$manager_completed"; then
        printf 'Manager activation committed; completion interrupted. After verifying all installer processes stopped, remove only %s and %s, then repeat the installer. Keep both permanent .lock migration barriers.\n' "$prefix/.manager-lock" "$app_store/.use-lock" >&2
    else
        if "$protected_gate"; then rmdir "$prefix/.launch-lock-v3" 2>/dev/null || :; fi
        if "$protected_mutation"; then rmdir "$prefix/.manager-lock-v3" 2>/dev/null || :; fi
        if "$protected_legacy_gate"; then rmdir "$app_store/.use-lock" 2>/dev/null || :; fi
        if "$manager_use_lock"; then rmdir "$app_store/.use-lock" 2>/dev/null || :; fi
        if "$manager_shared_lock"; then rmdir "$prefix/.manager-lock" 2>/dev/null || :; fi
        if ! "$manager_completed" && "$manager_app_lock"; then rmdir "$app_store/.lock" 2>/dev/null || :; fi
        if ! "$manager_completed" || [ "$install_lock" = "$prefix/.manager-lock" ]; then rmdir "$install_lock" 2>/dev/null || :; fi
    fi
    if "$installer_admission"; then installer_admission=false; exec 8>&-; fi
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
if "$remove"; then
    [ ! -e "$prefix/active" ] && [ "$(cat "$prefix/.installer")" = panackelty-installer-v1 ] || fail 'managed generations require reference-aware removal; whole-install removal is not yet implemented'
    if [ -d "$prefix/profiles" ]; then
        for record in "$prefix"/profiles/*; do
            [ -d "$record" ] && [ ! -L "$record" ] || continue
            target=$(cat "$record/path")
            if [ -f "$target" ] && [ ! -L "$target" ] && cmp -s "$target" "$record/new"; then
                if [ -f "$record/existed" ]; then cp -p "$record/old" "$target"; else rm "$target"; fi
            else
                printf 'Preserved changed shell configuration: %s\n' "$target" >&2
            fi
        done
    fi
    # The marker dedicates this entire tree to this installer. Do not store projects here.
    if owned_link; then rm "$command_path"; fi
    rm -rf "$prefix"
    printf '%s\n' 'Removed the installer-managed toolchains and command link.'
    exit 0
fi
case "$(uname -s)-$(uname -m)" in
    Linux-x86_64)
        [ -f /etc/os-release ] || fail 'requires Ubuntu 22.04 or newer'
        # OS metadata is read as data, not sourced as shell code.
        os_id=$(sed -n 's/^ID=//p' /etc/os-release | tr -d '"')
        os_version=$(sed -n 's/^VERSION_ID=//p' /etc/os-release | tr -d '"')
        [ "$os_id" = ubuntu ] || fail 'supported Linux baseline is Ubuntu 22.04 or newer'
        awk -v v="$os_version" 'BEGIN { exit !(v ~ /^[0-9]+\.[0-9]+$/ && v+0 >= 22.04) }' || fail 'requires Ubuntu 22.04 or newer'
        platform=linux-x86_64
        ;;
    Darwin-arm64)
        major=$(sw_vers -productVersion | cut -d . -f 1)
        case "$major" in ''|*[!0-9]*) fail 'cannot detect macOS version' ;; esac
        case "$version" in
            0.1.0-alpha.[0-9]|0.1.0-alpha.1[0-4]) minimum=14 ;;
            *) minimum=15 ;;
        esac
        [ "$major" -ge "$minimum" ] || fail "Panackelty $version requires macOS $minimum or newer on Apple silicon"
        platform=macos-arm64
        ;;
    *) fail 'supported targets: Ubuntu 22.04+ x86_64 and macOS on Apple silicon' ;;
esac
for utility in tar mktemp; do command -v "$utility" >/dev/null || fail "missing command: $utility"; done
if [ "$platform" = linux-x86_64 ]; then
    command -v sha256sum >/dev/null || fail 'missing command: sha256sum'
else
    command -v shasum >/dev/null || fail 'missing command: shasum'
fi
[ ! -L "$prefix/releases" ] || fail 'refusing symlinked releases directory'
mkdir -p "$prefix/releases"
if ! "$system_dispatch"; then mkdir -p "$bin_dir"; fi
if exists "$prefix/current"; then
    [ -L "$prefix/current" ] || fail 'refusing unrelated current path'
    case "$(readlink "$prefix/current")" in releases/*) ;; *) fail 'refusing unrelated current link' ;; esac
    previous_current=$(readlink "$prefix/current")
fi
stage=$(mktemp -d "$prefix/.stage.XXXXXX")
# Persist the selected command location; changing it needs explicit removal first.
if [ -f "$prefix/command-directory" ]; then
    [ "$(cat "$prefix/command-directory")" = "$bin_dir" ] || fail 'command directory differs from existing installation'
fi
# Fresh shells deliberately start with a minimal PATH, not the agent's session.
shell=${SHELL:-/bin/sh}
shell_kind=${shell##*/}
fresh_lookup() {
    case "$shell_kind" in bash|zsh) ;; *) return 1 ;; esac
    for mode in -lc -ic; do
        found=$(PATH=/usr/bin:/bin:/usr/sbin:/sbin "$shell" "$mode" 'command -v panack' </dev/null 2>/dev/null) || return 1
        [ "$found" = "$command_path" ] || return 1
    done
}
if [ "$path_mode" = ask ] && ! fresh_lookup; then
    case "$shell_kind" in
        bash) profile_one=$HOME/.bashrc; profile_two=$HOME/.bash_profile
              for candidate in .bash_profile .bash_login .profile; do
                  if exists "$HOME/$candidate"; then profile_two=$HOME/$candidate; break; fi
              done ;;
        zsh) profile_one=${ZDOTDIR:-$HOME}/.zshrc; profile_two=${ZDOTDIR:-$HOME}/.zprofile ;;
        *) fail 'unsupported shell: use Bash/zsh or --no-configure-path' ;;
    esac
    printf 'Add %s to PATH in %s and %s? [y/N] ' "$bin_dir" "$profile_one" "$profile_two" >&2
    if [ -t 2 ] && answer=$( (IFS= read -r reply </dev/tty && printf '%s' "$reply") 2>/dev/null); then
        case "$answer" in y|Y|yes|YES) path_mode=yes ;; *) path_mode=no ;; esac
    else
        fail 'choose --configure-path or --no-configure-path for noninteractive installation'
    fi
fi
configure_profiles() {
    case "$shell_kind" in
        bash) profile_one=$HOME/.bashrc; profile_two=$HOME/.bash_profile
              for candidate in .bash_profile .bash_login .profile; do
                  if exists "$HOME/$candidate"; then profile_two=$HOME/$candidate; break; fi
              done ;;
        zsh) profile_one=${ZDOTDIR:-$HOME}/.zshrc; profile_two=${ZDOTDIR:-$HOME}/.zprofile ;;
        *) fail '--configure-path supports Bash and zsh only' ;;
    esac
    case "$profile_one:$profile_two" in *'
'*) fail 'shell configuration paths must not contain newlines' ;; esac
    case "$profile_one" in /*) ;; *) fail 'ZDOTDIR must be absolute' ;; esac
    # Single-quote paths as shell literals, including embedded quotes and dollars.
    quoted=$(printf '%s' "$bin_dir" | sed "s/'/'\\\\''/g")
    {
        printf '\n%s\n' '# >>> panackelty PATH >>>'
        printf "case :\$PATH: in *:'%s':*) ;; *) PATH='%s':\$PATH ;; esac\n" "$quoted" "$quoted"
        printf '%s\n' 'export PATH' '# <<< panackelty PATH <<<'
    } > "$stage/block"
    [ ! -L "$prefix/profiles" ] || fail 'refusing symlinked profile records'
    mkdir -p "$prefix/profiles"
    for target in "$profile_one" "$profile_two"; do
        if [ "$platform" = linux-x86_64 ]; then
            index=$(printf '%s' "$target" | sha256sum)
        else
            index=$(printf '%s' "$target" | shasum -a 256)
        fi
        index=${index%% *}
        safe_directory "${target%/*}"
        mkdir -p "${target%/*}"
        record=$prefix/profiles/$index
        if exists "$record"; then
            [ -d "$record" ] && [ ! -L "$record" ] && [ "$(cat "$record/path")" = "$target" ] || fail 'shell selection differs from recorded configuration'
            if [ -f "$target" ] && [ ! -L "$target" ] && cmp -s "$target" "$record/new"; then continue; fi
            if [ -f "$target" ] && [ ! -L "$target" ] && cmp -s "$target" "$record/old"; then
                printf '%s\n' "$index" >> "$stage/profile-list"
                cp -p "$record/new" "$target"
                continue
            fi
            if ! exists "$target" && [ ! -f "$record/existed" ]; then
                printf '%s\n' "$index" >> "$stage/profile-list"
                cp -p "$record/new" "$target"
                continue
            fi
            fail "shell configuration changed; preserve and review: $target"
        fi
        if exists "$target"; then
            [ -f "$target" ] && [ ! -L "$target" ] && [ -O "$target" ] || fail "refusing unsafe shell configuration: $target"
            if grep -Fq '# >>> panackelty PATH >>>' "$target"; then
                fail "unrecorded managed block; preserve and review: $target"
            fi
        fi
        record=$stage/profile-$index
        mkdir "$record"
        printf '%s\n' "$target" > "$record/path"
        if exists "$target"; then cp -p "$target" "$record/old"; : > "$record/existed"; else : > "$record/old"; fi
        cp -p "$record/old" "$record/new"
        cat "$stage/block" >> "$record/new"
        # Publish recovery data before touching the profile. A killed installer
        # leaves an exact old/new record for retry or conservative uninstall.
        mv "$record" "$prefix/profiles/$index"
        record=$prefix/profiles/$index
        printf '%s\n' "$index" >> "$stage/profile-list"
        cp -p "$record/new" "$target"
    done
}
archive=panackelty-$version-$platform.tar.gz
url=https://github.com/sproates/panackelty/releases/download/v$version
# Let curl classify transient HTTP responses before checking the final status.
# --fail can report receive error 56 on macOS; older Linux curl does not retry
# --fail-with-body consistently. Error bodies remain in unactivated staging.
fetch() {
    download_status=$(curl --proto '=https' --proto-redir '=https' --tlsv1.2 --location --silent --show-error --connect-timeout 30 --max-time 300 --retry 3 --retry-delay 1 --retry-max-time 60 --write-out '%{http_code}' --output "$stage/$1" "$url/$1") || return $?
    case "$download_status" in
        200) ;;
        *) printf 'Download failed: HTTP %s\n' "$download_status" >&2; return 22 ;;
    esac
}
if [ -n "$local_archive" ]; then
    case "$local_archive" in /*) ;; *) fail '--archive must be absolute' ;; esac
    printf '%s\n' "$local_digest" | grep -Eq '^[0-9a-fA-F]{64}$' || fail '--archive requires --sha256 with 64 hex digits'
    cp "$local_archive" "$stage/$archive"
    printf '%s  %s\n' "$local_digest" "$archive" > "$stage/$archive.sha256"
else
    [ -z "$local_digest" ] || fail '--sha256 requires --archive'
    command -v curl >/dev/null || fail 'missing command: curl'
    fetch "$archive"
    fetch "$archive.sha256"
fi
# Accept only one checksum for exactly this basename, never arbitrary checksum paths.
expected=$(awk -v name="$archive" 'NF == 2 && length($1) == 64 && $1 !~ /[^0-9a-fA-F]/ && ($2 == name || $2 == "*" name) { digest=$1; valid++ } END { if (NR != 1 || valid != 1) exit 1; print tolower(digest) }' "$stage/$archive.sha256") || fail 'invalid checksum file'
if [ "$platform" = linux-x86_64 ]; then actual=$(sha256sum < "$stage/$archive"); else actual=$(shasum -a 256 < "$stage/$archive"); fi
actual=${actual%% *}
[ "$actual" = "$expected" ] || fail 'checksum mismatch; nothing activated'
# Released packages contain only files/directories rooted in panackelty/.
# Reject links, traversal and unexpected member types before extraction.
tar -tzf "$stage/$archive" > "$stage/members"
awk 'index($0,"panackelty/") != 1 || $0 ~ /(^|\/)\.\.?($|\/)/ || $0 ~ /\\/ { bad=1 } END { exit (NR == 0 || bad) }' "$stage/members" || fail 'unsafe archive paths'
tar -tvzf "$stage/$archive" > "$stage/types"
awk 'substr($0,1,1) != "-" && substr($0,1,1) != "d" { bad=1 } END { exit (NR == 0 || bad) }' "$stage/types" || fail 'unsafe archive member types'
mkdir "$stage/unpack"
tar -xzf "$stage/$archive" -C "$stage/unpack"
tool=$stage/unpack/panackelty
if "$prepare_only"; then
    [ -f "$tool/share/panackelty/toolchain-protocol" ] && [ "$(cat "$tool/share/panackelty/toolchain-protocol")" = 1 ] &&
        [ -f "$tool/share/panackelty/management-protocol" ] && { [ "$(cat "$tool/share/panackelty/management-protocol")" = 2 ] || [ "$(cat "$tool/share/panackelty/management-protocol")" = 3 ]; } || fail 'release does not support the toolchain management protocols; nothing selected'
fi
[ -x "$tool/bin/panack" ] || fail 'archive has no executable panack'
reported=$("$tool/bin/panack" --version) || fail 'downloaded toolchain cannot run'
case "$reported" in "panack $version (bytecode "*")") ;; *) fail 'downloaded toolchain version mismatch' ;; esac
"$tool/bin/panack" --help >/dev/null || fail 'downloaded toolchain cannot run native compiler'
slot=$version-$platform-$expected
destination=$prefix/releases/$slot
# A retired identity is not silently recreated beside its tombstone. Verify
# the exact tree before reinstallation and retain its original receipt history.
reinstall_record=
for retired_identity in "$prefix/retirement-records/$version-$platform-"*; do
    exists "$retired_identity" || continue
    [ "$retired_identity" = "$prefix/retirement-records/$slot" ] || fail 'conflicting archive identity was previously retired'
    [ -d "$retired_identity" ] && [ ! -L "$retired_identity" ] && [ -O "$retired_identity" ] || fail 'invalid retirement tombstone'
    [ ! -e "$prefix/retired-runtimes/$slot" ] && [ ! -L "$prefix/retired-runtimes/$slot" ] || fail 'finish interrupted retirement before reinstalling'
    [ -f "$retired_identity/tree" ] && [ ! -L "$retired_identity/tree" ] || fail 'invalid retirement tree record'
    "$tool/libexec/panackelty/panack-vm" run "$tool/share/panackelty/panack-packages-v1.bc" app-verify "$tool" "$(cat "$retired_identity/tree")" >/dev/null || fail 'reinstallation differs from retired identity'
    reinstall_record=$retired_identity
done
if [ -f "$prefix/active" ] && [ -f "$tool/share/panackelty/management-protocol" ]; then
    for retained in "$prefix/releases/$version-$platform-"*; do
        if [ "$retained" != "$destination" ] && [ -f "$retained/share/panackelty/management-protocol" ]; then
            fail 'conflicting archive bytes for a retained release identity; nothing selected'
        fi
    done
fi
if exists "$destination"; then
    [ -d "$destination" ] && [ ! -L "$destination" ] || fail 'refusing unrelated release destination'
    diff -qr "$tool" "$destination" >/dev/null || fail 'installed release differs; refusing overwrite'
    [ -x "$destination/bin/panack" ] || fail 'installed release cannot run; launcher is not executable'
    if [ "$(cat "$destination/share/panackelty/management-protocol" 2>/dev/null)" = 3 ]; then
        # This installer owns mutation exclusion. Smoke the pinned internal
        # driver without recursively entering the public coordinator.
        installed_report=$(/bin/sh -c '. "$1/libexec/panackelty/command-driver.sh"; command_driver "$1/bin/panack" --version' panack-installer "$destination") || fail 'installed release cannot run; refusing activation'
        [ "$installed_report" = "$reported" ] || fail 'installed release version differs'
        "$destination/libexec/panackelty/panack-vm" run "$destination/share/panackelty/compiler-v10.bc" --help >/dev/null || fail 'installed release cannot run native compiler; refusing activation'
    else
        [ "$("$destination/bin/panack" --version)" = "$reported" ] || fail 'installed release cannot run; refusing activation'
        "$destination/bin/panack" --help >/dev/null || fail 'installed release cannot run native compiler; refusing activation'
    fi
else
    mv "$tool" "$destination"
fi
if [ -f "$destination/share/panackelty/management-protocol" ]; then
    candidate_protocol=$(cat "$destination/share/panackelty/management-protocol")
    case "$candidate_protocol" in 2|3) ;; *) fail 'unsupported management protocol';; esac
    if [ "$(cat "$prefix/.installer")" = panackelty-installer-v3 ]; then
        [ "$candidate_protocol" = 3 ] || fail 'candidate lacks protected entry support'
    fi
    manager_root=$prefix
    [ -f "$destination/libexec/panackelty/runtime-records.sh" ] || fail 'release lacks runtime receipt support; nothing selected'
    . "$destination/libexec/panackelty/manager.sh"
    . "$destination/libexec/panackelty/runtime-records.sh"
    runtime_vm=$destination/libexec/panackelty/panack-vm
    runtime_package_tool=$destination/share/panackelty/panack-packages-v1.bc
    runtime_official_url=$url/$archive
    runtime_origin=$runtime_official_url
    if [ -n "$local_archive" ]; then runtime_origin=installer-local; fi
    # Older compatible receipt helpers used prepare_only to add retention.
    # Keep that false during publication; the invoking installer owns intent.
    prepare_requested=$prepare_only
    prepare_only=false
    runtime_receipt_publish || fail 'cannot record verified runtime; nothing selected'
    if [ -n "$reinstall_record" ]; then
        [ -d "$reinstall_record/receipt" ] && [ ! -L "$reinstall_record/receipt" ] || fail 'retirement lacks original receipt'
        if ! exists "$prefix/retirement-history"; then mkdir "$prefix/retirement-history"; fi
        manager_owned_dir "$prefix/retirement-history" || fail 'invalid retirement history'
        history_record=$(mktemp -d "$prefix/retirement-history/record.XXXXXXXX")
        printf '%s\n' "$slot" > "$history_record/slot"
        mv "$reinstall_record" "$history_record/retirement"
    fi
    prepare_only=$prepare_requested
    if "$prepare_only"; then
        manager_open || fail 'invalid committed generation'
        if "$retain_explicit"; then
            printf 'yes\n' > "$stage/explicit"
            mv "$stage/explicit" "$receipt/explicit"
        fi
        printf 'Installed toolchain %s (default unchanged).\n' "$version"
        return 0
    fi
    if [ -L /usr/local/bin/panack ] && [ "$(readlink /usr/local/bin/panack)" = /Library/Panackelty/current/bootstrap ]; then
        [ "$(cat /Library/Panackelty/current/protocol)" = "$candidate_protocol" ] || fail 'update the macOS package before manager migration'
    fi
    [ "$path_mode" != yes ] || configure_profiles
    manager_started=true
    if [ "$candidate_protocol" = 3 ]; then
        . "$destination/libexec/panackelty/protected-migration.sh"
        activate_protected
        return 0
    fi
    . "$destination/libexec/panackelty/manager-install.sh"
    activate_managed
    return 0
fi
[ ! -e "$prefix/active" ] && [ "$(cat "$prefix/.installer")" = panackelty-installer-v1 ] || fail 'runtime lacks the active management protocol; nothing selected'
ln -s "releases/$slot" "$stage/current"
[ "$path_mode" != yes ] || configure_profiles
# Rename the symlink itself, never follow the existing directory symlink.
if [ "$platform" = linux-x86_64 ]; then mv -fT "$stage/current" "$prefix/current"; else mv -fh "$stage/current" "$prefix/current"; fi
current_changed=true
if ! "$system_dispatch" && ! exists "$command_path"; then
    ln -s "$prefix/current/bin/panack" "$command_path"
    created_link=true
fi
if [ "$path_mode" = yes ]; then
    fresh_lookup || fail 'fresh-shell command lookup failed; activation rolled back; inspect your shell configuration'
fi
printf '%s\n' "$bin_dir" > "$stage/command-directory"
mv "$stage/command-directory" "$prefix/command-directory"
activated=true
printf 'Installed %s\nCommand: %s\n' "$reported" "$command_path"
if [ "$path_mode" = yes ]; then
    printf '%s\n' 'Open a new terminal to use panack. PATH configuration is installed.'
else
    printf '%s\n' 'Shell configuration unchanged. Use the command above if panack is not on PATH.'
fi
}
main "$@"
