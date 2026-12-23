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
      '       panack toolchain use VERSION' '       panack toolchain list [--available [--channel stable|alpha]]' \
      '       panack toolchain update [VERSION | --channel stable|alpha] [--offline]' '       panack toolchain rollback' '       panack toolchain uninstall VERSION' \
      '       panack toolchain recover' \
      'Install retains a version without changing the default. Use selects offline.' \
      'Installed applications keep their pinned runtimes.' \
      'Update never downgrades. Rollback preserves current installed applications.' \
      'Uninstall requires stopped tools/background work and no other retention roots.' \
      'Offline update requires an exact version. Discovery is an explicit network operation.'
}
case "${1:---help}" in --help|help) [ "$#" -le 1 ] || fail 'help takes no arguments'; usage; exit 0 ;; esac
operation=$1; shift
if [ "$operation" = recover ]; then
    fail 'invocation recovery requires a recovery-capable protected bootstrap; older development bootstraps and unmarked records are preserved'
fi
version=; offline=false; available=false; channel=
while [ "$#" -gt 0 ]; do
    case "$1" in
        --offline) [ "$offline" = false ] || fail 'duplicate --offline'; offline=true ;;
        --available) [ "$available" = false ] || fail 'duplicate --available'; available=true ;;
        --channel) [ -z "$channel" ] && [ "$#" -ge 2 ] || fail '--channel requires one stable or alpha value'; channel=$2; shift
            case "$channel" in stable|alpha) ;; *) fail 'channel must be stable or alpha' ;; esac ;;
        --*) fail 'unsupported option; use panack toolchain --help' ;;
        *) [ -n "$1" ] || fail 'VERSION must not be empty'
            [ -z "$version" ] || fail 'only one exact VERSION is accepted'; version=$1 ;;
    esac
    shift
done
case "$operation" in
    install|use) [ -n "$version" ] && [ -z "$channel" ] && ! "$available" || fail 'an exact VERSION is required'
        [ "$operation" != use ] || ! "$offline" || fail 'use takes only VERSION' ;;
    update) ! "$available" || fail '--available requires list'
        [ -z "$version" ] || [ -z "$channel" ] || fail 'VERSION and --channel are mutually exclusive'
        ! "$offline" || [ -n "$version" ] || fail 'offline update requires an exact VERSION' ;;
    list) [ -z "$version" ] && ! "$offline" || fail 'list takes no VERSION or --offline'
        [ -z "$channel" ] || "$available" || fail '--channel requires --available' ;;
    rollback) [ -z "$version$channel" ] && ! "$offline" && ! "$available" || fail 'rollback takes no arguments' ;;
    *) fail 'unsupported operation; use panack toolchain --help' ;;
esac
if [ -n "$version" ]; then
    "$runtime_vm" run "$runtime_package_tool" toolchain-compare "$version" "$version" >/dev/null || fail 'VERSION must be an exact stable or alpha release identifier'
fi
[ -z "${SUDO_USER:-}" ] || fail 'run as your own user without sudo'
case "${HOME:-}" in /*) ;; *) fail 'HOME must be absolute' ;; esac
manager_root=$HOME/.local/opt/panackelty-installer
[ -f "$manager_root/active" ] || fail 'use the supported installer to establish a managed installation first'
. "$library/manager.sh"
. "$library/runtime-records.sh"
. "$library/http-ownership.sh"
for directory in "$HOME" "$HOME/.local" "$HOME/.local/opt" "$manager_root"; do manager_owned_dir "$directory" || fail 'unsafe managed installation'; done
manager_open || fail 'invalid committed generation'
case $(uname -s)-$(uname -m) in Darwin-arm64) platform=macos-arm64 ;; Linux-x86_64) platform=linux-x86_64 ;; *) fail 'unsupported platform' ;; esac
# Discovery has no mutation lock and never returns a partial catalogue. Its
# disposable pages are bounded independently of any retained runtime state.
if "$available" || { [ "$operation" = update ] && [ -z "$version" ]; }; then
    if [ -z "$channel" ]; then
        case "$manager_runtime" in releases/*-alpha.*) channel=alpha ;; *) channel=stable ;; esac
    fi
    discovery=$(mktemp -d "$manager_root/.discovery.XXXXXXXX")
    trap 'rm -rf "$discovery"' 0
    trap 'exit 1' HUP INT TERM
    page=1
    while :; do
        status=$(curl --proto '=https' --proto-redir '=https' --tlsv1.2 --location --silent --show-error --connect-timeout 15 --max-time 60 --retry 2 --retry-max-time 30 --max-filesize 1048576 --header 'Accept: application/vnd.github+json' --header 'X-GitHub-Api-Version: 2022-11-28' --write-out '%{http_code}' --output "$discovery/$page.json" "https://api.github.com/repos/sproates/panackelty/releases?per_page=25&page=$page") || fail 'release discovery failed; no selection changed'
        [ "$status" = 200 ] || fail "release discovery returned HTTP $status; retry later or use an exact version"
        count=$("$runtime_vm" run "$runtime_package_tool" toolchain-page-count "$discovery/$page.json") || fail 'invalid release page'
        [ "$count" = 25 ] || break
        [ "$page" -lt 80 ] || fail 'release discovery exceeds 80 pages; no partial result used'
        page=$((page+1))
    done
    "$runtime_vm" run "$runtime_package_tool" toolchain-catalog "$discovery" "$platform" "$channel" > "$discovery/catalog" || fail 'cannot validate release catalogue'
    if "$available"; then
        printf 'VERSION\tELIGIBILITY\n'
        cat "$discovery/catalog"
        exit 0
    fi
    version=$(awk -F '\t' 'NR==1 {print $1}' "$discovery/catalog")
    [ -n "$version" ] || fail "no published releases in channel $channel"
    eligibility=$(awk -F '\t' 'NR==1 {print $2}' "$discovery/catalog")
    [ "$eligibility" = 'archive available; protocol checked on acquisition' ] || fail "newest release $version: $eligibility; choose an exact supported version explicitly"
    rm -rf "$discovery"
    trap - 0 HUP INT TERM
fi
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
# The shared lock protects runtime preparation against retirement;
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
    if [ "$name" = http-server ]; then
        http_candidate_owns "$candidate" && http_owned_revision "$runtime_vm" "$runtime_package_tool" "$store/versions/$revision" "$digest" || fail 'candidate cannot retain official HTTP ownership; uninstall http-server to restore the bundle before switching'
    elif grep -Fxq "$name" "$stage/reserved"; then fail "application command conflicts with candidate: $name"; fi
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
