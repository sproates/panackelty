#!/bin/sh
# Process/publication adapter. Archive verification remains in the installer;
# tree verification uses the existing Panack package tool.
set -eu
LC_ALL=C; export LC_ALL
umask 077
runtime_vm=$1; runtime_package_tool=$2; shift 2
library=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
fail() { printf 'panack toolchain: %s\n' "$*" >&2; exit 1; }
usage() {
    printf '%s\n' 'Usage: panack toolchain install VERSION [--offline]' \
      '       panack toolchain use VERSION' '       panack toolchain list' \
      '       panack toolchain update VERSION [--offline]' '       panack toolchain rollback' '       panack toolchain uninstall VERSION' \
      'Install retains a version without changing the default. Use selects offline.' \
      'Installed applications keep their pinned runtimes.' \
      'Update never downgrades. Rollback preserves current installed applications.' \
      'Uninstall requires stopped tools/background work and no other retention roots.' \
      'Automatic release discovery is not implemented yet.'
}
case "${1:---help}" in --help|help) [ "$#" -le 1 ] || fail 'help takes no arguments'; usage; exit 0 ;; esac
operation=$1; shift
version=; offline=false
case "$operation" in
    install|use|update)
        [ "$#" -ge 1 ] || fail 'an exact VERSION is required'
        version=$1; shift
        printf '%s\n' "$version" | awk 'NR!=1 || $0!~/^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-alpha\.(0|[1-9][0-9]*))?$/ {bad=1} END {exit (bad || NR!=1)}' || fail 'VERSION must be an exact stable or alpha release identifier'
        if [ "$operation" != use ] && [ "${1:-}" = --offline ]; then offline=true; shift; fi
        [ "$#" = 0 ] || fail 'unsupported arguments; use panack toolchain --help' ;;
    list) [ "$#" = 0 ] || fail 'available release discovery is not implemented; use toolchain list without arguments' ;;
    rollback) [ "$#" = 0 ] || fail 'rollback takes no arguments' ;;
    *) fail 'unsupported operation; use panack toolchain --help' ;;
esac
[ -z "${SUDO_USER:-}" ] || fail 'run as your own user without sudo'
case "${HOME:-}" in /*) ;; *) fail 'HOME must be absolute' ;; esac
manager_root=$HOME/.local/opt/panackelty-installer
[ -f "$manager_root/active" ] || fail 'use the supported installer to establish a managed installation first'
. "$library/manager.sh"
. "$library/runtime-records.sh"
for directory in "$HOME" "$HOME/.local" "$HOME/.local/opt" "$manager_root"; do manager_owned_dir "$directory" || fail 'unsafe managed installation'; done
manager_open || fail 'invalid committed generation'
case $(uname -s)-$(uname -m) in Darwin-arm64) platform=macos-arm64 ;; Linux-x86_64) platform=linux-x86_64 ;; *) fail 'unsupported platform' ;; esac
check_update_order() {
    current_version=${manager_runtime#releases/}
    current_version=${current_version%-$platform-*}
    order=$("$runtime_vm" run "$runtime_package_tool" toolchain-compare "$version" "$current_version") || fail 'cannot compare toolchain versions'
    case "$order" in equal|newer) ;; older) fail 'update cannot downgrade; install then use an older version explicitly' ;; *) fail 'invalid version comparison result' ;; esac
}
if [ "$operation" = update ]; then
    check_update_order
    if ! "$offline"; then sh "$library/install.sh" --prepare-update --version "$version" >&2; fi
fi
if [ "$operation" = install ] && ! "$offline"; then
    # The installer takes the same mutation lock and never selects in this mode.
    exec sh "$library/install.sh" --prepare-toolchain --version "$version"
fi
toolchain_lock=$manager_root/.manager-lock
toolchain_gate=$HOME/.local/share/panackelty/applications-v1/.use-lock
if [ "$manager_protocol" = 3 ]; then
    toolchain_lock=$manager_root/.manager-lock-v3
    toolchain_gate=$manager_root/.launch-lock-v3
fi
mkdir "$toolchain_lock" 2>/dev/null || fail 'installation is locked; check for an interrupted operation'
stage=; gate=false
store=$HOME/.local/share/panackelty/applications-v1
cleanup() {
    [ -z "$stage" ] || rm -rf "$stage"
    if "$gate"; then gate=false; rmdir "$toolchain_gate" 2>/dev/null || :; fi
    rmdir "$toolchain_lock" 2>/dev/null || :
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
[ ! -e "$manager_root/migration-v3" ] && [ ! -L "$manager_root/migration-v3" ] || fail 'finish pending migration before toolchain mutation'
manager_open || fail 'invalid committed generation'
if [ "$operation" = update ]; then check_update_order; fi
if [ "$operation" = rollback ]; then
    [ -n "$manager_previous" ] || fail 'no previous toolchain selection is available'
    rollback_slot=${manager_previous#releases/}
    version=${rollback_slot%-$platform-*}
fi
stage=$(mktemp -d "$manager_root/.toolchain.XXXXXXXX")
verify_slot() {
    runtime_official_url=https://github.com/sproates/panackelty/releases/download/v$version/panackelty-$version-$platform.tar.gz
    runtime_receipt_verify "$slot" || fail "cannot verify retained $version; preserve it and rerun the supported installer"
    candidate=$manager_root/releases/$slot
    manager_file "$candidate/share/panackelty/toolchain-protocol" || fail 'runtime lacks the toolchain command protocol'
    [ "$(cat "$candidate/share/panackelty/toolchain-protocol")" = 1 ] || fail 'unsupported toolchain command protocol'
    [ "$(cat "$candidate/share/panackelty/management-protocol")" = "$manager_protocol" ] || fail 'unsupported management protocol'
    [ "$(cat "$candidate/share/panackelty/VERSION")" = "$version" ] || fail 'runtime version identity mismatch'
}
if [ "$operation" = list ]; then
    printf 'VERSION\tDEFAULT\tPREVIOUS\tEXPLICIT\tAPPLICATIONS\tORIGIN\n'
    for candidate in "$manager_root/releases/"*; do
        [ -e "$candidate" ] || continue
        slot=${candidate##*/}
        manager_slot "releases/$slot" || fail 'unrecognised retained runtime; preserve it for inspection'
        case "$slot" in *"-$platform-"*) ;; *) continue ;; esac
        version=${slot%-$platform-*}
        selected=-; previous=-; explicit=-; applications=0
        [ "releases/$slot" != "$manager_runtime" ] || selected=yes
        [ "releases/$slot" != "$manager_previous" ] || previous=yes
        if [ ! -e "$manager_root/runtime-records/$slot" ] && [ ! -L "$manager_root/runtime-records/$slot" ]; then
            manager_owned_dir "$candidate" || fail 'unsafe retained runtime'
            printf '%s\t%s\t%s\t-\tunknown\tunrecorded (not selectable)\n' "$version" "$selected" "$previous"
            continue
        fi
        if [ "$(cat "$candidate/share/panackelty/management-protocol")" = 2 ] && [ "$manager_protocol" = 3 ]; then
            runtime_official_url=https://github.com/sproates/panackelty/releases/download/v$version/panackelty-$version-$platform.tar.gz
            runtime_receipt_verify "$slot" || fail 'legacy runtime receipt changed'
            [ ! -f "$receipt/explicit" ] || explicit=yes
            printf '%s\t%s\t%s\t%s\tunknown\tlegacy (unprotected, not reclaimable)\n' "$version" "$selected" "$previous" "$explicit"
            continue
        fi
        verify_slot
        [ ! -f "$receipt/explicit" ] || explicit=yes
        # Current applications retain private runtime copies. Report their declared
        # exact version, not a claim that they reference this archive's directory.
        for revision in $(awk '{print $2}' "$manager_generation/registry" | sort -u); do
            digest=$(awk -v rev="$revision" '$2==rev {print $3; exit}' "$manager_generation/registry")
            "$runtime_vm" run "$runtime_package_tool" app-verify "$store/versions/$revision" "$digest" >/dev/null || fail 'application revision changed'
            if [ "$(sed -n '3p' "$store/versions/$revision/metadata")" = "$version" ]; then applications=$((applications+1)); fi
        done
        origin=official; [ "$receipt_origin" != installer-local ] || origin=local
        printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$version" "$selected" "$previous" "$explicit" "$applications" "$origin"
    done
    exit 0
fi
slot=
for candidate in "$manager_root/releases/$version-$platform-"*; do
    [ -e "$candidate" ] || continue
    [ -z "$slot" ] || fail 'conflicting retained release identities; preserve both for inspection'
    slot=${candidate##*/}
done
[ -n "$slot" ] || fail "toolchain $version is not installed; install it online first"
if [ "$operation" = rollback ]; then [ "$slot" = "$rollback_slot" ] || fail 'previous runtime identity has changed'; fi
verify_slot
if [ "$operation" = update ]; then
    [ "$receipt_origin" = "$runtime_official_url" ] || fail 'update requires verified official provenance; run update online first'
fi
if [ "$operation" = install ]; then
    [ "$receipt_origin" = "$runtime_official_url" ] || fail 'offline install requires verified official provenance; run install online first'
    printf 'yes\n' > "$stage/explicit"
    mv "$stage/explicit" "$receipt/explicit"
    printf 'Installed toolchain %s (default unchanged).\n' "$version"
    exit 0
fi
# No runtime reclamation exists yet. The shared lock protects the transaction;
# the gate coordinates dispatch registration with selection and app maintenance.
manager_owned_dir "$store" || fail 'invalid application store'
if [ -e "$manager_root/current" ] || [ -L "$manager_root/current" ]; then
    [ -L "$manager_root/current" ] || fail 'refusing unrelated current projection; preserve it for inspection'
    manager_slot "$(readlink "$manager_root/current")" || fail 'refusing unrelated current projection'
fi
mkdir "$toolchain_gate" 2>/dev/null || fail 'application maintenance or launch registration is in progress'
gate=true
candidate_command() {
    if [ "$manager_protocol" = 3 ]; then
        /bin/sh -c '. "$1/libexec/panackelty/command-driver.sh"; p=$1; shift; command_driver "$p/bin/panack" "$@"' panack-candidate "$candidate" "$@"
    else "$candidate/bin/panack" "$@"; fi
}
candidate_command --version > "$stage/version"
grep -Fxq "panack $version (bytecode 10)" "$stage/version" || fail 'candidate cannot report its version'
"$candidate/libexec/panackelty/panack-vm" run "$candidate/share/panackelty/compiler-v10.bc" --help >/dev/null || fail 'candidate compiler smoke check failed'
"$candidate/libexec/panackelty/panack-vm" run "$candidate/share/panackelty/panack-packages-v1.bc" app-reserved > "$stage/reserved"
while read -r name revision digest || [ -n "$name" ]; do
    if grep -Fxq "$name" "$stage/reserved"; then fail "application command conflicts with candidate: $name"; fi
done < "$manager_generation/registry"
if [ "$manager_runtime" != "releases/$slot" ]; then
    manager_publish "releases/$slot" "$manager_runtime" "$manager_generation/registry" || fail 'selection failed; inspect the committed generation before retrying'
fi
# Projection failure does not roll back the committed selection; a repeated use
# repairs it without overwriting history.
reconcile_projection() {
    ln -s "releases/$slot" "$stage/current" || return 1
    if [ "$platform" = linux-x86_64 ]; then mv -fT "$stage/current" "$manager_root/current"
    else mv -fh "$stage/current" "$manager_root/current"; fi
}
if ! reconcile_projection; then
    fail "selection committed to $version, but current projection was not updated. Run 'panack toolchain use $version' to repair it. Do not repeat rollback: that switches versions again."
fi
printf 'Selected toolchain %s. Installed applications are unchanged.\n' "$version"
