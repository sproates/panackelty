#!/bin/sh
# Process/permission adapter. Manifest, archive, graph and digest policy are
# implemented by the self-hosted package tool; no JSON is parsed in shell.
application_main() {
set -eu
application_context=$1; application_generation=$2; application_library=$3; shift 3
caller_umask=$(umask)
umask 077
vm=$1
package_tool=$2
compiler=$3
shift 3
runner=${PANACKELTY_APPLICATION_RUNNER:-}
fail() { printf 'panack: %s\n' "$*" >&2; exit 1; }
tool() { "$vm" run "$package_tool" "$@"; }
prepare_tool() {
    PANACKELTY_VERSION=$required_version PANACKELTY_STDLIB_PATH=$prepare_stdlib \
        PANACKELTY_COMPILER_PATH=$prepare_compiler PANACKELTY_VM_PATH=$prepare_vm \
        "$prepare_vm" run "$prepare_package_tool" "$@"
}
operation=${1:-}
. "$application_library/http-ownership.sh"
[ "$#" -eq 0 ] || shift
if [ "$operation" = pack ]; then
    output=; listing=false
    while [ "$#" -gt 0 ]; do
        case "$1" in
            --help) [ "$#" = 1 ] && [ -z "$output" ] && ! "$listing" || fail 'help takes no other arguments'
                printf '%s\n' 'Usage: panack pack --list | --output ARCHIVE.tar.gz' 'Run in the application directory. Packing verifies existing locks and caches without downloads.'; exit 0 ;;
            --list) ! "$listing" || fail 'duplicate --list'; listing=true ;;
            --output) [ "$#" -ge 2 ] && [ -n "$2" ] && [ -z "$output" ] || fail '--output requires one archive path'; output=$2; shift ;;
            *) fail 'usage: panack pack --list | --output ARCHIVE.tar.gz' ;;
        esac
        shift
    done
    source_root=$(pwd -P)
    if "$listing"; then
        [ -z "$output" ] || fail '--list and --output are mutually exclusive'
        tool app-source-list "$source_root" ''
        exit 0
    fi
    [ -n "$output" ] || fail 'use --list or --output ARCHIVE.tar.gz'
    case "$output" in *.tar.gz) ;; *) fail 'output must end in .tar.gz' ;; esac
    output=$(CDPATH= cd -- "$(dirname -- "$output")" && pwd -P)/$(basename -- "$output")
    for destination in "$output" "$output.sha256"; do
        [ ! -e "$destination" ] && [ ! -L "$destination" ] || fail "output already exists: $destination"
    done
    pack_stage=$(mktemp -d "${TMPDIR:-/tmp}/panack-pack.XXXXXXXX")
    trap 'rm -rf "$pack_stage"' 0
    trap 'exit 1' HUP INT TERM
    tool app-source-snapshot "$source_root" "$pack_stage" "$output" > "$pack_stage/tree"
    tool app-source-verify "$source_root" "$output"
    tool app-metadata "$pack_stage/source" > "$pack_stage/metadata"
    sed '1,4d' "$pack_stage/metadata" > "$pack_stage/commands"
    while IFS= read -r command; do
        tool app-prepare "$source_root" "$command" > "$pack_stage/resolved.json"
        "$vm" run "$compiler" compile --resolved-project "$pack_stage/resolved.json" -o "$pack_stage/command.bc" >&2
        "$vm" check "$pack_stage/command.bc" >&2
    done < "$pack_stage/commands"
    tool app-source-hash "$source_root" "$output" > "$pack_stage/after"
    cmp -s "$pack_stage/tree" "$pack_stage/after" || fail 'source changed while packing; retry'
    COPYFILE_DISABLE=1 tar --format ustar -czf "$pack_stage/archive.tar.gz" -C "$pack_stage/source" . || fail 'cannot create portable archive; check tar support and path lengths'
    mkdir "$pack_stage/verify"
    tool app-extract "$pack_stage/archive.tar.gz" "$pack_stage/verify" '' offline > "$pack_stage/archive-digest"
    tool app-hash "$pack_stage/verify/source" > "$pack_stage/roundtrip"
    cmp -s "$pack_stage/tree" "$pack_stage/roundtrip" || fail 'archive differs from selected source inventory'
    printf '%s  %s\n' "$(cat "$pack_stage/archive-digest")" "$(basename -- "$output")" > "$pack_stage/checksum"
    # Noclobber creates each output exclusively, including refusal of symlinks.
    # The pair is not one filesystem transaction; report partial publication.
    (set -C; cat "$pack_stage/archive.tar.gz" > "$output") || fail 'could not write archive; inspect the output before retrying'
    (set -C; cat "$pack_stage/checksum" > "$output.sha256") || fail 'archive written, but checksum publication failed; inspect outputs before retrying'
    printf 'Packed: %s\nChecksum: %s.sha256\n' "$output" "$output"
    exit 0
fi
if [ "$#" -eq 1 ] && [ "$1" = --help ]; then
    printf '%s\n' 'Usage: panack install ARCHIVE [--sha256 DIGEST] [--offline]' '       panack install --path DIRECTORY [--offline]' '       panack install --git HTTPS_URL --ref REF [--subdir PATH] [--offline]' '       panack update NAME [--source ARCHIVE | --ref REF] [--sha256 DIGEST] [--offline]' '       panack pack --list | --output ARCHIVE.tar.gz' '       panack repair NAME [--offline]' '       panack rollback NAME' '       panack cleanup' '       panack list | info NAME | uninstall NAME' '       panack NAME [ARGUMENTS...]' 'Cleanup requires stopping tools and their background work first; active or uncertain leases prevent cleanup.'
    exit 0
fi
case "${HOME:-}" in /*) ;; *) fail 'HOME must be absolute for application commands' ;; esac
case "$HOME" in *'
'*|*"$(printf '\t')"*) fail 'HOME must not contain line separators' ;; esac
store=$HOME/.local/share/panackelty/applications-v1
registry=$store/registry
managed=false
manager_root=$HOME/.local/opt/panackelty-installer
if [ -e "$manager_root/active" ] || [ -L "$manager_root/active" ]; then
    . "$application_library/manager.sh"
    manager_open || fail 'invalid committed manager generation'
    # manager_open has just validated this generation and its registry. A
    # different pinned generation still needs its own complete validation.
    if [ -n "$application_generation" ] && [ "$application_generation" != "$manager_generation" ]; then
        manager_validate_generation "$application_generation" || fail 'invalid pinned generation'
    fi
    managed=true
    registry=$manager_generation/registry
fi
exists() { [ -e "$1" ] || [ -L "$1" ]; }
safe_parents() {
    checked=$1
    while [ "$checked" != / ]; do
        if [ -L "$checked" ]; then
            case "$checked:$(readlink "$checked")" in /var:private/var|/var:/private/var|/tmp:private/tmp|/tmp:/private/tmp) ;; *) fail "symlinked application storage ancestor: $checked" ;; esac
        fi
        if [ -e "$checked" ] && [ ! -d "$checked" ]; then fail "application storage ancestor is not a directory: $checked"; fi
        checked=${checked%/*}; [ -n "$checked" ] || checked=/
    done
}
secure_directory() {
    [ -d "$1" ] && [ ! -L "$1" ] && [ -O "$1" ] || fail 'application storage is not an owned directory'
    [ -z "$(find "$1" -prune \( -perm -002 -o -perm -020 \) -print)" ] || fail 'application storage is writable by another user'
}
regular_owned() { [ -f "$1" ] && [ ! -L "$1" ] && [ -O "$1" ] || fail 'invalid application record'; }
safe_parents "$store"
if exists "$store"; then
    for directory in "$HOME" "$HOME/.local" "$HOME/.local/share" "$HOME/.local/share/panackelty"; do secure_directory "$directory"; done
    secure_directory "$store"
    regular_owned "$store/.owner"
    case "$(cat "$store/.owner")" in
        panackelty-applications-v1) ;;
        panackelty-applications-v2|panackelty-applications-v3) "$managed" || fail 'application storage requires the managed dispatcher' ;;
        *) fail 'unrecognised application storage' ;;
    esac
    secure_directory "$store/versions"
else
    case "$operation" in
        install)
            for directory in "$HOME" "$HOME/.local" "$HOME/.local/share" "$HOME/.local/share/panackelty"; do
                if ! exists "$directory"; then mkdir "$directory"; fi
                secure_directory "$directory"
            done
            mkdir "$store"
            printf '%s\n' panackelty-applications-v1 > "$store/.owner"
            mkdir "$store/versions"
            : > "$registry" ;;
        list|help|cleanup) exit 0 ;;
        *) fail 'no installed applications; use panack install ARCHIVE' ;;
    esac
fi
validate_registry() {
    regular_owned "$1"
    [ "$(wc -c < "$1")" -le 1048576 ] || fail 'application registry exceeds its size limit'
    # The line protocol contains only bounded ASCII names and opaque revision ids.
    awk 'NF != 3 || $1 !~ /^[a-z][a-z0-9-]*$/ || length($1)>64 || $2 !~ /^app\.[A-Za-z0-9]+$/ || length($2)>80 || length($3)!=64 || $3 ~ /[^0-9a-f]/ || seen[$1]++ {bad=1} END {exit bad}' "$1" || fail 'invalid application registry; nothing executed'
}
# Managed generation validation already checks registry ownership, size, syntax
# and uniqueness. Legacy storage has no enclosing generation validator.
if ! "$managed"; then validate_registry "$registry"; fi
lock=false
mutation_lock=$store/.lock
if "$managed"; then mutation_lock=$manager_root/.manager-lock; fi
application_gate=$store/.use-lock
application_leases=$store/leases
if [ "${manager_protocol:-2}" = 3 ]; then
    [ "$application_context" != legacy ] || fail 'use the protected panack dispatcher'
    mutation_lock=$manager_root/.manager-lock-v3
    application_gate=$manager_root/.launch-lock-v3
    application_leases=$manager_root/roots-v3
fi
stage=
registry_stage=
committed=false
recovery_created=false
http_record_stage=
http_record_created=false
use_lock=false
lease=
lease_lifetime=false
candidates=
run_started=false
cleanup() {
    if [ -n "$stage" ] && ! "$committed"; then
        rm -rf "$stage"
        rm -f "$store/receipts/${stage##*/}"
        if [ "${recovery_created:-false}" = true ]; then rm -rf "$store/recovery/${stage##*/}"; fi
        if "$http_record_created"; then rm -rf "$store/http-repair/${stage##*/}"; fi
    fi
    [ -z "$http_record_stage" ] || rm -rf "$http_record_stage"
    [ -z "$candidates" ] || rm -f "$candidates"
    if [ -n "$lease" ] && ! "$run_started"; then lease_end; fi
    [ -z "$registry_stage" ] || rm -f "$registry_stage"
    if "$lock"; then rmdir "$mutation_lock" 2>/dev/null || :; fi
    if "$use_lock"; then use_lock=false; rmdir "$application_gate" 2>/dev/null || :; fi
}
trap cleanup 0
interrupted() {
    # After handing off, the native supervisor owns signal forwarding and lease
    # release. Before that point interruption cannot establish VM termination.
    exit "$2"
}
trap 'interrupted HUP 129' HUP
trap 'interrupted INT 130' INT
trap 'interrupted TERM 143' TERM
mutate() {
    if [ "$application_context" = maintenance ]; then
        [ "$operation" = cleanup ] || fail 'invalid maintenance operation'
        return
    fi
    mkdir "$mutation_lock" 2>/dev/null || fail 'application installation is locked; check for an interrupted operation'
    lock=true
    if "$managed"; then
        [ ! -e "$manager_root/migration-v3" ] && [ ! -L "$manager_root/migration-v3" ] || fail 'finish pending migration before application mutation'
        manager_open || fail 'invalid committed manager generation'
        registry=$manager_generation/registry
    fi
}
publish_registry() {
    if "$managed"; then
        manager_publish "$manager_runtime" "$manager_previous" "$registry_stage" || fail 'generation publication failed'
        rm "$registry_stage"
    else mv "$registry_stage" "$registry"; fi
    registry_stage=
}
use_gate() {
    [ "$application_context" != maintenance ] || return 0
    mkdir "$application_gate" 2>/dev/null || fail 'application maintenance or launch registration is in progress'
    use_lock=true
}
release_gate() { use_lock=false; rmdir "$application_gate"; }
lease_begin() {
    use_gate
    if "$managed"; then
        if [ -n "$application_generation" ]; then
            manager_validate_generation "$application_generation" || fail 'invalid pinned manager generation'
        else manager_open || fail 'invalid committed manager generation'; fi
        registry=$manager_generation/registry
    fi
    if ! exists "$application_leases"; then mkdir "$application_leases"; fi
    secure_directory "$application_leases"
    lease=$(mktemp -d "$application_leases/use.XXXXXXXX")
    # Random directory identity, never reusable PID-based liveness inference.
    lease_lifetime=false
    if [ "${manager_protocol:-2}" = 3 ] && "$manager_root/bootstrap-v3/supervisor" --invocation-capability >/dev/null 2>&1; then
        lease_lifetime=true
        printf 'panack-invocation-v1\n%s\n' "$$" > "$lease/supervisor"
        # Preserve the outer protected runtime lifetime while the nested
        # application owns descriptor 9. Neither may disappear on supervisor death.
        exec 6<&9
        exec 9<> "$lease/supervisor"
        "$runner" --lock-lease "$lease" || fail 'cannot establish application invocation lifetime'
    else printf '%s\n' "$$" > "$lease/supervisor"; fi
    release_gate
}
lease_end() {
    if "$lease_lifetime"; then
        exec 9<&6
        exec 6>&-
        "$runner" --finish-lease "$lease" || fail 'invocation record retained; stop background work before recovery'
    else rm "$lease/supervisor"; rmdir "$lease"; fi
    lease=
}
verify_revision() {
    revision_path=$store/versions/$revision
    secure_directory "$revision_path"
    if grep -Fqx http-server "$revision_path/commands"; then
        http_owned_revision "$vm" "$package_tool" "$revision_path" "$digest" || fail 'installed application changed or invalid official HTTP ownership; use repair or uninstall http-server'
    else
        tool app-verify "$revision_path" "$digest" >/dev/null || fail 'installed application changed; use panack repair NAME or rollback before running it'
    fi
    [ -x "$revision_path/runtime/panack-vm" ] || fail 'installed runtime is not executable'
}
lookup() {
    record=$(awk -v name="$1" '$1==name {print $2 " " $3}' "$registry")
    [ -n "$record" ] || fail 'unknown installed command; use panack list or panack install ARCHIVE'
    revision=${record%% *}
    digest=${record#* }
    if [ "${2:-verify}" = verify ]; then verify_revision; fi
}
owned_directory() {
    [ -d "$1" ] && [ ! -L "$1" ] && [ -O "$1" ] &&
        [ -z "$(find "$1" -prune \( -perm -002 -o -perm -020 \) -print)" ]
}
recovery_directory() {
    if ! exists "$store/recovery"; then mkdir "$store/recovery"; fi
    secure_directory "$store/recovery"
}
save_recovery() {
    recovery_directory
    recovery_path=$store/recovery/${stage##*/}
    if exists "$recovery_path"; then
        secure_directory "$recovery_path"
        tool app-verify "$recovery_path" "$digest" >/dev/null || fail 'recorded recovery copy changed; nothing activated'
    else
        tool app-source-copy-revision "$stage" "$store/recovery" "${stage##*/}" "$digest" ''
        recovery_created=true
    fi
    if [ "$(cat "$stage/source-kind" 2>/dev/null || :)" = official-http-v1 ]; then http_save_record; fi
}
http_record_files='archive-digest commands http-release.json http-receipt lifecycle metadata source-kind source-location'
http_copy_record() {
    for record in $http_record_files; do cp "$1/$record" "$2/$record"; done
    if exists "$1/previous"; then cp "$1/previous" "$2/previous"; fi
}
http_save_record() {
    # These small control files survive loss of both payload copies. They are
    # hints until a reconstructed whole tree matches the committed registry pin.
    http_owned_revision "$vm" "$package_tool" "$stage" "$digest" || fail 'invalid official HTTP recovery identity'
    if ! exists "$store/http-repair"; then mkdir "$store/http-repair"; fi
    secure_directory "$store/http-repair"
    http_record=$store/http-repair/${stage##*/}
    http_record_stage=$(mktemp -d "$store/http-repair/.record.XXXXXXXX")
    http_copy_record "$stage" "$http_record_stage"
    if exists "$http_record"; then
        secure_directory "$http_record"
        tool app-verify "$http_record" "$(tool app-hash "$http_record_stage")" >/dev/null || fail 'HTTP recovery record changed; preserve it before retrying'
        rm -rf "$http_record_stage"
    else
        mv "$http_record_stage" "$http_record"
        http_record_created=true
    fi
    http_record_stage=
}
prepare_commands() {
    prepare_tool "$restore_operation" "$stage/source" "$offline" >&2
    mkdir "$stage/commands-bytecode" "$stage/runtime"
    cp "$prepare_vm" "$stage/runtime/panack-vm"
    chmod 700 "$stage/runtime/panack-vm"
    while IFS= read -r name; do
        prepare_tool "$prepare_operation" "$stage/source" "$name" > "$stage/resolved.json"
        PANACKELTY_VERSION=$required_version PANACKELTY_STDLIB_PATH=$prepare_stdlib \
            PANACKELTY_COMPILER_PATH=$prepare_compiler PANACKELTY_VM_PATH=$prepare_vm \
            "$prepare_vm" run "$prepare_compiler" compile --resolved-project "$stage/resolved.json" -o "$stage/commands-bytecode/$name.bc" >&2
        "$stage/runtime/panack-vm" check "$stage/commands-bytecode/$name.bc" >&2
    done < "$stage/commands"
    rm "$stage/resolved.json"
}
http_reacquire() {
    "$managed" && http_candidate_owns "$manager_root/$manager_runtime" || fail 'HTTP recovery requires an ownership-capable managed toolchain'
    exists "$store/http-repair/$old_revision" || fail 'no HTTP recovery record; exact publisher recovery is unavailable for this revision'
    secure_directory "$store/http-repair"
    http_record=$store/http-repair/$old_revision
    secure_directory "$http_record"
    stage=$(mktemp -d "$store/versions/app.XXXXXXXX")
    for record in $http_record_files previous; do
        if [ "$record" = previous ] && ! exists "$http_record/$record"; then continue; fi
        regular_owned "$http_record/$record"
        [ "$(wc -c < "$http_record/$record")" -le 1048576 ] || fail 'HTTP recovery record exceeds its size limit'
        cp "$http_record/$record" "$stage/$record"
    done
    [ "$(cat "$stage/commands")" = http-server ] &&
        [ "$(sed -n '1p' "$stage/metadata")" = panackelty.http_server ] &&
        [ "$(cat "$stage/source-kind")" = official-http-v1 ] || fail 'invalid official HTTP recovery record'
    http_version=$(sed -n '2p' "$stage/metadata")
    tool toolchain-compare "$http_version" "$http_version" >/dev/null
    tool http-release-receipt "$stage/http-release.json" "$http_version" > "$stage/check-receipt"
    cmp -s "$stage/check-receipt" "$stage/http-receipt" || fail 'invalid official HTTP recovery receipt'
    http_fetch "https://api.github.com/repos/sproates/panackelty/releases/tags/http-server-v$http_version" "$stage/current-release.json"
    tool http-release-receipt "$stage/current-release.json" "$http_version" > "$stage/check-receipt"
    cmp -s "$stage/check-receipt" "$stage/http-receipt" || fail 'official HTTP release identity changed; nothing activated'
    rm "$stage/current-release.json" "$stage/check-receipt"
    source=$(sed -n '4p' "$stage/http-receipt")
    expected=$(sed -n '5p' "$stage/http-receipt")
    [ "$(cat "$stage/source-location")" = "$source" ] && [ "$(cat "$stage/archive-digest")" = "$expected" ] || fail 'invalid official HTTP recovery source'
    required_version=$(sed -n '3p' "$stage/metadata")
    tool toolchain-compare "$required_version" "$required_version" >/dev/null
    case $(uname -s)-$(uname -m) in Darwin-arm64) platform=macos-arm64 ;; Linux-x86_64) platform=linux-x86_64 ;; *) fail 'unsupported runtime platform' ;; esac
    runtime_slot=
    for candidate in "$manager_root/releases/$required_version-$platform-"*; do
        exists "$candidate" || continue
        [ -z "$runtime_slot" ] || fail 'conflicting retained HTTP recovery runtimes'
        runtime_slot=${candidate##*/}
    done
    [ -n "$runtime_slot" ] || fail "HTTP recovery requires retained runtime $required_version; install that exact toolchain first"
    . "$application_library/runtime-records.sh"
    runtime_vm=$vm; runtime_package_tool=$package_tool
    runtime_official_url=https://github.com/sproates/panackelty/releases/download/v$required_version/panackelty-$required_version-$platform.tar.gz
    runtime_receipt_verify "$runtime_slot" || fail 'HTTP recovery runtime has changed; restore that exact toolchain first'
    candidate=$manager_root/releases/$runtime_slot
    http_candidate_owns "$candidate" || fail 'HTTP recovery runtime lacks command ownership support'
    prepare_vm=$candidate/libexec/panackelty/panack-vm
    prepare_package_tool=$candidate/share/panackelty/panack-packages-v1.bc
    prepare_compiler=$candidate/share/panackelty/compiler-v10.bc
    prepare_stdlib=$candidate/share/panackelty/stdlib
    offline=online
    tool app-http-extract "$source" "$stage" "$expected" online > "$stage/check-digest"
    cmp -s "$stage/check-digest" "$stage/archive-digest" || fail 'HTTP recovery archive differs'
    tool app-http-metadata "$stage/source" > "$stage/check-metadata"
    cmp -s "$stage/check-metadata" "$stage/metadata" || fail 'HTTP recovery manifest differs'
    rm "$stage/check-digest" "$stage/check-metadata"
    restore_operation=app-http-restore; prepare_operation=app-http-prepare
    prepare_commands
    # No publisher application is executed before the complete original pin is
    # established. This also rejects altered hints, dependencies and build output.
    http_owned_revision "$vm" "$package_tool" "$stage" "$old_digest" || fail 'reconstructed HTTP revision differs from its original pin; nothing activated'
    revision=$old_revision; digest=$old_digest
    quarantine_revision
    check_replacement_names
    save_recovery
    activate_replacement
    printf '%s\n' 'Application repair complete; exact official bytes reacquired and original pin restored.' >&2
}
trusted_revision() {
    trusted_path=$store/versions/$revision
    trusted_damaged=false
    if owned_directory "$trusted_path" && tool app-verify "$trusted_path" "$digest" >/dev/null 2>&1 && [ -x "$trusted_path/runtime/panack-vm" ]; then return; fi
    trusted_damaged=true
    [ -d "$store/recovery" ] || fail 'no verified recovery copy; exact repair is unavailable for this revision'
    secure_directory "$store/recovery"
    trusted_path=$store/recovery/$revision
    owned_directory "$trusted_path" && tool app-verify "$trusted_path" "$digest" >/dev/null || fail 'no verified recovery copy; preserve the damaged files and reinstall exact publisher bytes'
}
cached_archive_source() {
    [ -n "$expected" ] || fail 'offline HTTPS installation or source replacement requires --sha256 DIGEST; install the exact URL online first'
    cache_seen=
    if exists "$store/recovery"; then secure_directory "$store/recovery"; fi
    if exists "$store/receipts"; then secure_directory "$store/receipts"; fi
    for cache_path in "$store/versions/"* "$store/recovery/"*; do
        [ -d "$cache_path" ] && [ -f "$store/receipts/${cache_path##*/}" ] || continue
        revision=${cache_path##*/}
        printf '%s\n' "$revision" | grep -Eq '^app\.[A-Za-z0-9]{1,76}$' || fail 'invalid cached revision identity'
        case " $cache_seen " in *" $revision "*) continue ;; esac
        cache_seen="$cache_seen $revision"
        regular_owned "$store/receipts/$revision"
        digest=$(cat "$store/receipts/$revision")
        # Unusable contents are not authority, but must not prevent reuse of a
        # different intact revision. Probe in a subshell: preserve every failed
        # candidate without consulting its unverified provenance.
        if ! trusted_path=$(trusted_revision && printf '%s\n' "$trusted_path") 2>/dev/null; then continue; fi
        [ ! -f "$trusted_path/source-kind" ] || [ "$(cat "$trusted_path/source-kind")" = archive ] ||
            { "$official_http" && [ "$(cat "$trusted_path/source-kind")" = official-http-v1 ]; } || continue
        [ "$(cat "$trusted_path/source-location")" = "$source" ] &&
            [ "$(cat "$trusted_path/archive-digest")" = "$expected" ] || continue
        tool app-source-cached "$trusted_path" "$stage" "$digest"
        printf '%s\n' "$expected" > "$stage/archive-digest"
        return
    done
    fail 'HTTPS application URL and digest are not in a verified retained revision; install those exact bytes online first'
}
quarantine_revision() {
    if ! exists "$store/quarantine"; then mkdir "$store/quarantine"; fi
    secure_directory "$store/quarantine"
    quarantine=$store/quarantine/$revision
    if exists "$quarantine"; then
        regular_owned "$quarantine"
        [ "$(cat "$quarantine")" = "$digest" ] || fail 'quarantine pin differs; nothing activated'
    else (set -C; printf '%s\n' "$digest" > "$quarantine") || fail 'cannot record logical quarantine'; fi
}
check_replacement_names() {
    while IFS= read -r name; do
        if awk -v name="$name" -v old="$old_revision" '$1==name && $2!=old {found=1} END {exit !found}' "$registry"; then fail "command already installed: $name"; fi
    done < "$stage/commands"
    if "$managed"; then
        selected_runtime=$manager_root/$manager_runtime
        "$selected_runtime/libexec/panackelty/panack-vm" run \
            "$selected_runtime/share/panackelty/panack-packages-v1.bc" app-reserved > "$stage/reserved"
        while IFS= read -r name; do
            if grep -Fqx "$name" "$stage/reserved"; then
                [ "$name" = http-server ] && http_candidate_owns "$selected_runtime" &&
                    http_owned_revision "$vm" "$package_tool" "$stage" "$(tool app-hash "$stage")" || fail "application command conflicts with selected runtime: $name"
            fi
        done < "$stage/commands"
        rm "$stage/reserved"
    fi
}
activate_replacement() {
    revision=${stage##*/}
    if ! exists "$store/receipts"; then mkdir "$store/receipts"; fi
    secure_directory "$store/receipts"
    (set -C; printf '%s\n' "$digest" > "$store/receipts/$revision") || fail 'revision receipt already exists'
    registry_stage=$(mktemp "$store/.registry.XXXXXX")
    awk -v old="$old_revision" '$2!=old {print}' "$registry" > "$registry_stage"
    while IFS= read -r name; do printf '%s %s %s\n' "$name" "$revision" "$digest" >> "$registry_stage"; done < "$stage/commands"
    validate_registry "$registry_stage"
    committed=true
    publish_registry
}
http_fetch() {
    http_status=$(curl --proto '=https' --proto-redir '=https' --tlsv1.2 --location --silent --show-error \
        --connect-timeout 15 --max-time 60 --retry 2 --max-filesize 1048576 \
        --header 'Accept: application/vnd.github+json' --write-out '%{http_code}' --output "$2" "$1") || fail 'official HTTP discovery failed; selection unchanged'
    [ "$http_status" = 200 ] || fail "official HTTP discovery returned HTTP $http_status; selection unchanged"
}
http_release_prepare() {
    if exists "$store/receipts"; then secure_directory "$store/receipts"; fi
    if exists "$store/recovery"; then secure_directory "$store/recovery"; fi
    if [ "$offline" = offline ]; then
        http_cached=; http_best=
        for http_path in "$store/versions/"* "$store/recovery/"*; do
            [ -d "$http_path" ] && [ -f "$store/receipts/${http_path##*/}" ] || continue
            regular_owned "$store/receipts/${http_path##*/}"
            http_pin=$(cat "$store/receipts/${http_path##*/}")
            http_owned_revision "$vm" "$package_tool" "$http_path" "$http_pin" 2>/dev/null || continue
            http_found=$(sed -n '2p' "$http_path/metadata")
            [ -z "$http_version" ] || [ "$http_found" = "$http_version" ] || continue
            if [ -z "$http_best" ] || [ "$(tool toolchain-compare "$http_found" "$http_best")" = newer ]; then
                http_cached=$http_path; http_best=$http_found
            fi
        done
        [ -n "$http_cached" ] || fail 'no verified retained official HTTP release; update online first'
        http_version=$http_best
        cp "$http_cached/http-release.json" "$stage/http-release.json"
    else
        if [ -z "$http_version" ]; then
            http_page=1
            while :; do
                http_fetch "https://api.github.com/repos/sproates/panackelty/releases?per_page=25&page=$http_page" "$stage/page.json"
                tool http-release-versions "$stage/page.json" > "$stage/versions"
                while IFS= read -r http_found; do
                    if [ -z "$http_version" ] || [ "$(tool toolchain-compare "$http_found" "$http_version")" = newer ]; then http_version=$http_found; fi
                done < "$stage/versions"
                [ "$(tool toolchain-page-count "$stage/page.json")" = 25 ] || break
                [ "$http_page" -lt 80 ] || fail 'HTTP release discovery exceeds 80 pages'
                http_page=$((http_page+1))
            done
            rm "$stage/page.json" "$stage/versions"
            [ -n "$http_version" ] || fail 'no published independent HTTP release is available; bundled selection is unchanged'
        fi
        http_fetch "https://api.github.com/repos/sproates/panackelty/releases/tags/http-server-v$http_version" "$stage/http-release.json"
    fi
    tool http-release-receipt "$stage/http-release.json" "$http_version" > "$stage/http-receipt"
    source=$(sed -n '4p' "$stage/http-receipt")
    expected=$(sed -n '5p' "$stage/http-receipt")
    # A published version is immutable, even when it is no longer selected.
    for http_path in "$store/versions/"* "$store/recovery/"*; do
        [ "$http_path" != "$stage" ] && [ -f "$http_path/http-receipt" ] && [ -f "$store/receipts/${http_path##*/}" ] || continue
        regular_owned "$store/receipts/${http_path##*/}"
        http_pin=$(cat "$store/receipts/${http_path##*/}")
        http_owned_revision "$vm" "$package_tool" "$http_path" "$http_pin" 2>/dev/null || continue
        [ "$(sed -n '2p' "$http_path/metadata")" != "$http_version" ] ||
            cmp -s "$http_path/http-receipt" "$stage/http-receipt" || fail 'official HTTP release identity changed; nothing activated'
    done
}
case "$operation" in
    repair|rollback)
        target=; offline=false
        for argument do
            case "$argument" in
                --offline) [ "$operation" = repair ] && ! "$offline" || fail '--offline is accepted once by repair only'; offline=true ;;
                --*) fail 'usage: panack repair NAME [--offline] | panack rollback NAME' ;;
                *) [ -z "$target" ] || fail 'one installed command name is required'; target=$argument ;;
            esac
        done
        [ -n "$target" ] || fail 'one installed command name is required'
        mutate
        if [ "$target" = http-server ] && ! grep -q '^http-server ' "$registry"; then
            fail 'http-server is bundled; use toolchain management to repair it (no independent rollback exists)'
        fi
        lookup "$target" remove
        old_revision=$revision; old_digest=$digest
        if [ "$target" = http-server ] && [ "$operation" = repair ]; then
            if trusted_path=$(trusted_revision && printf '%s\n' "$trusted_path") 2>/dev/null; then
                trusted_damaged=false
                [ "$trusted_path" = "$store/versions/$revision" ] || trusted_damaged=true
            else
                ! "$offline" || fail 'no verified local HTTP copy; retry repair without --offline to reacquire the exact release'
                http_reacquire
                exit 0
            fi
        else trusted_revision; fi
        current_trusted=$trusted_path
        if [ "$target" = http-server ]; then
            http_owned_revision "$vm" "$package_tool" "$current_trusted" "$digest" || fail 'invalid official HTTP recovery identity'
            if [ "$operation" = rollback ] && [ ! -e "$current_trusted/previous" ]; then
                registry_stage=$(mktemp "$store/.registry.XXXXXX")
                awk '$1!="http-server"' "$registry" > "$registry_stage"
                publish_registry
                printf '%s\n' 'Restored bundled HTTP server.'
                exit 0
            fi
        fi
        old_package=$(sed -n '1p' "$current_trusted/metadata")
        if "$trusted_damaged"; then quarantine_revision; fi
        if [ "$operation" = repair ] && ! "$trusted_damaged"; then
            # Healthy repair is a verified no-op; legacy intact revisions can
            # acquire their first independent recovery copy without activation.
            recovery_directory
            if ! exists "$store/recovery/$revision" ||
                { owned_directory "$store/recovery/$revision" && tool app-verify "$store/recovery/$revision" "$digest" >/dev/null 2>&1; }; then
                stage=$trusted_path; committed=true
                save_recovery
                printf '%s\n' 'Application is intact; verified recovery copy available.' >&2
                exit 0
            fi
            # Preserve a damaged recovery copy too. A fresh immutable pair can
            # be reconstructed from the intact original without overwriting it.
            quarantine_revision
        fi
        previous_pin=
        if [ "$operation" = rollback ]; then
            exists "$current_trusted/previous" || fail 'no retained previous revision; nothing activated'
            regular_owned "$current_trusted/previous"
            previous_pin=$(cat "$current_trusted/previous")
            printf 'previous %s\n' "$previous_pin" | awk 'NF!=3 || $2!~/^app\.[A-Za-z0-9]+$/ || length($2)>80 || length($3)!=64 || $3~/[^0-9a-f]/ {exit 1}' || fail 'invalid retained previous revision'
            revision=${previous_pin%% *}; digest=${previous_pin#* }
            trusted_revision
            [ "$(sed -n '1p' "$trusted_path/metadata")" = "$old_package" ] || fail 'previous revision belongs to a different package'
            if "$trusted_damaged"; then quarantine_revision; fi
            previous_pin="$old_revision $old_digest"
        fi
        reservation=$(mktemp "$store/.revision.XXXXXXXX")
        new_revision=app.${reservation##*.}
        rm "$reservation"
        tool app-source-copy-revision "$trusted_path" "$store/versions" "$new_revision" "$digest" "$previous_pin"
        stage=$store/versions/$new_revision
        chmod 700 "$stage/runtime/panack-vm"
        check_replacement_names
        # Saved artifacts are verified by the pinned VM, never by a newer compiler.
        while IFS= read -r name; do "$stage/runtime/panack-vm" check "$stage/commands-bytecode/$name.bc" >&2; done < "$stage/commands"
        digest=$(tool app-hash "$stage")
        save_recovery
        activate_replacement
        printf '%s\n' "Application $operation complete; exact pinned contents activated." >&2
        ;;
    install|update)
        source= expected= offline=online target= old_revision= old_digest= old_package=
        official_http=false; http_version=; http_exact=false
        if [ "$operation" = update ] && [ "${1:-}" = http-server ]; then official_http=true; fi
        source_kind=archive source_ref= source_subdir=. source_commit= source_format= source_git_tree=
        ref_given=false; subdir_given=false; source_given=false
        if [ "$operation" = update ]; then
            # Options may precede NAME, matching install --offline conventions.
            target_pending=true
        else target_pending=false; fi
        while [ "$#" -gt 0 ]; do
            case "$1" in
                --version) "$official_http" && [ "$#" -ge 2 ] && [ -z "$http_version" ] || fail '--version requires one official HTTP version'; http_version=$2; http_exact=true; shift
                    tool toolchain-compare "$http_version" "$http_version" >/dev/null ;;
                --offline) offline=offline ;;
                --path|--git)
                    [ "$operation" = install ] && [ "$#" -ge 2 ] && [ -n "$2" ] && [ -z "$source" ] || fail 'choose one application source'
                    if [ "$1" = --path ]; then source_kind=path; else source_kind=git; fi
                    source=$2; shift ;;
                --ref) [ "$#" -ge 2 ] && [ -n "$2" ] && ! "$ref_given" || fail '--ref requires one Git selector'; source_ref=$2; ref_given=true; shift ;;
                --subdir) [ "$operation" = install ] && [ "$#" -ge 2 ] && [ -n "$2" ] && ! "$subdir_given" || fail '--subdir requires one Git application directory'; source_subdir=$2; subdir_given=true; shift ;;
                --sha256) [ "$#" -ge 2 ] || fail '--sha256 requires a digest'; expected=$2; shift
                    printf '%s\n' "$expected" | grep -Eq '^[0-9a-fA-F]{64}$' || fail 'invalid SHA-256 digest'
                    expected=$(printf '%s' "$expected" | tr A-F a-f) ;;
                --source) [ "$operation" = update ] && [ "$#" -ge 2 ] || fail '--source requires an update archive'; source=$2; source_given=true; shift ;;
                --*) fail 'supported install form: panack install ARCHIVE [--sha256 DIGEST] [--offline]' ;;
                *) if "$target_pending"; then target=$1; target_pending=false
                   elif [ "$operation" = update ]; then fail 'update accepts one command name'
                   else [ -z "$source" ] || fail 'install accepts one archive'; source=$1; fi ;;
            esac
            shift
        done
        if "$official_http"; then
            "$managed" && [ "${manager_protocol:-2}" = 3 ] || fail 'independent HTTP updates require protected managed installation'
            [ -z "$source$expected" ] && ! "$ref_given" && ! "$subdir_given" || fail 'official HTTP updates do not accept replacement sources or caller checksums'
        fi
        mutate
        if [ "$operation" = update ]; then
            if "$official_http"; then http_candidate_owns "$manager_root/$manager_runtime" || fail 'selected toolchain does not support official HTTP ownership'; fi
            [ -n "$target" ] || fail 'usage: panack update NAME [--source ARCHIVE] [--sha256 DIGEST] [--offline]'
            if "$official_http" && ! grep -q '^http-server ' "$registry"; then
                old_package=panackelty.http_server
            else
            lookup "$target"
            old_revision=$revision; old_digest=$digest
            old_package=$(sed -n '1p' "$revision_path/metadata")
            if [ -f "$revision_path/source-kind" ]; then source_kind=$(cat "$revision_path/source-kind"); fi
            case "$source_kind" in archive|path|git) ;; official-http-v1) "$official_http" || fail 'use panack update http-server for the official command'; source_kind=archive ;; *) fail 'unsupported recorded application source';; esac
            [ -z "$source" ] || [ "$source_kind" = archive ] || fail '--source replaces archives only; it cannot change source kind'
            if [ -z "$source" ]; then
                source=$(cat "$revision_path/source-location")
                case "$source" in /*|https://*) ;; *) fail 'old installation has a relative source; specify update --source ARCHIVE' ;; esac
            fi
            if [ "$source_kind" = git ]; then
                source_subdir=$(cat "$revision_path/source-subdir")
                source_commit=$(cat "$revision_path/source-commit")
                if ! "$ref_given"; then source_ref=$(cat "$revision_path/source-ref"); fi
            fi
            if [ "$source_kind" = archive ] && [ "$offline" = offline ] && ! "$source_given" && [ -z "$expected" ]; then
                case "$source" in https://*) expected=$(cat "$revision_path/archive-digest") ;; esac
            fi
            fi
        fi
        if [ "$source_kind" != archive ]; then [ -z "$expected" ] || fail '--sha256 applies only to archive sources'; fi
        if [ "$source_kind" != git ]; then
            ! "$ref_given" && ! "$subdir_given" || fail '--ref and --subdir apply only to Git sources'
        else
            [ -n "$source_ref" ] || fail 'Git installation requires --ref REF'
            tool app-source-git-input "$source" "$source_ref" "$source_subdir"
        fi
        if "$official_http"; then source=https://github.com/sproates/panackelty; fi
        [ -n "$source" ] || fail 'usage: panack install ARCHIVE [--sha256 DIGEST] [--offline]'
        case "$source" in *'
'*) fail 'application source must not contain newlines' ;; esac
        if [ "$source_kind" = path ]; then source=$(CDPATH= cd -- "$source" && pwd -P)
        else case "$source" in https://*) ;; *) source=$(CDPATH= cd -- "$(dirname -- "$source")" && pwd -P)/$(basename -- "$source") ;; esac; fi
        stage=$(mktemp -d "$store/versions/app.XXXXXXXX")
        if "$official_http"; then
            http_release_prepare
            if [ -n "$old_revision" ] && ! "$http_exact" &&
                [ "$(tool toolchain-compare "$http_version" "$(sed -n '2p' "$store/versions/$old_revision/metadata")")" = older ]; then
                fail 'default HTTP update cannot downgrade; use an explicit --version or rollback'
            fi
            if [ -n "$old_revision" ] && cmp -s "$stage/http-receipt" "$store/versions/$old_revision/http-receipt"; then
                printf '%s\n' 'Official HTTP release is already selected; rollback history unchanged.'; exit 0
            fi
        fi
        printf '%s\n' 'Preparing application...' >&2
        case "$source_kind" in
            archive)
                case "$offline:$source" in
                    offline:https://*) cached_archive_source ;;
                    *) if "$official_http"; then extract_operation=app-http-extract; else extract_operation=app-extract; fi
                       tool "$extract_operation" "$source" "$stage" "$expected" "$offline" > "$stage/archive-digest" ;;
                esac ;;
            path) tool app-source-snapshot "$source" "$stage" '' > "$stage/archive-digest" ;;
            git)
                if [ "$offline" = offline ]; then
                    if "$ref_given" || [ "$operation" = install ]; then source_commit=$source_ref; fi
                    printf '%s\n' "$source_commit" | grep -Eq '^([0-9a-f]{40}|[0-9a-f]{64})$' || fail 'offline Git installation requires a cached full commit; branch/tag discovery is online only'
                    cached=false; cache_seen=
                    if exists "$store/recovery"; then secure_directory "$store/recovery"; fi
                    if exists "$store/receipts"; then secure_directory "$store/receipts"; fi
                    for cache_path in "$store/versions/"* "$store/recovery/"*; do
                        [ -d "$cache_path" ] && [ -f "$store/receipts/${cache_path##*/}" ] || continue
                        revision=${cache_path##*/}
                        printf '%s\n' "$revision" | grep -Eq '^app\.[A-Za-z0-9]{1,76}$' || fail 'invalid cached revision identity'
                        case " $cache_seen " in *" $revision "*) continue ;; esac
                        cache_seen="$cache_seen $revision"
                        regular_owned "$store/receipts/$revision"
                        digest=$(cat "$store/receipts/$revision")
                        trusted_revision
                        revision_path=$trusted_path
                        [ -f "$revision_path/source-kind" ] && [ "$(cat "$revision_path/source-kind")" = git ] || continue
                        [ "$(cat "$revision_path/source-location")" = "$source" ] && [ "$(cat "$revision_path/source-subdir")" = "$source_subdir" ] && [ "$(cat "$revision_path/source-commit")" = "$source_commit" ] || continue
                        tool app-source-snapshot "$revision_path/source" "$stage" '' > "$stage/archive-digest"
                        cmp -s "$stage/archive-digest" "$revision_path/archive-digest" || fail 'cached Git source differs from its recorded root digest'
                        source_format=$(cat "$revision_path/source-format")
                        source_git_tree=$(cat "$revision_path/source-git-tree")
                        cached=true; break
                    done
                    "$cached" || fail 'Git application commit is not in a verified retained revision; install it online first'
                else
                    tool app-source-git "$source" "$source_ref" "$source_subdir" "$stage" > "$stage/git-result"
                    sed -n '1p' "$stage/git-result" > "$stage/archive-digest"
                    source_format=$(sed -n '2p' "$stage/git-result")
                    source_commit=$(sed -n '3p' "$stage/git-result")
                    source_git_tree=$(sed -n '4p' "$stage/git-result")
                    rm "$stage/git-result"
                fi
                printf '%s\n' "$source_ref" > "$stage/source-ref"
                printf '%s\n' "$source_subdir" > "$stage/source-subdir"
                printf '%s\n' "$source_format" > "$stage/source-format"
                printf '%s\n' "$source_commit" > "$stage/source-commit"
                printf '%s\n' "$source_git_tree" > "$stage/source-git-tree"
                ;;
        esac
        if "$official_http"; then source_kind=official-http-v1; metadata_operation=app-http-metadata
        else metadata_operation=app-metadata; fi
        printf '%s\n' "$source_kind" > "$stage/source-kind"
        tool "$metadata_operation" "$stage/source" > "$stage/metadata"
        if "$official_http"; then [ "$(sed -n '2p' "$stage/metadata")" = "$http_version" ] || fail 'HTTP archive version differs from release'; fi
        package=$(sed -n '1p' "$stage/metadata")
        if [ "$operation" = update ]; then
            [ "$package" = "$old_package" ] || fail 'updated archive must retain the installed package identity'
            if [ -n "$old_revision" ]; then printf '%s %s\n' "$old_revision" "$old_digest" > "$stage/previous"; fi
        fi
        # Same publisher bytes are idempotent. Different versions require the
        # explicit lifecycle command, not an implicit replacement through install.
        for previous in $(awk '{print $2}' "$registry" | sort -u); do
            [ "$previous" != "$old_revision" ] || continue
            revision=$previous
            digest=$(awk -v rev="$revision" '$2==rev {print $3; exit}' "$registry")
            verify_revision
            if "$official_http" && [ "$(cat "$revision_path/source-kind" 2>/dev/null || :)" != official-http-v1 ]; then continue; fi
            if [ "$(sed -n '1p' "$revision_path/metadata")" = "$package" ]; then
                if cmp -s "$stage/archive-digest" "$revision_path/archive-digest"; then
                    printf 'Already installed: %s\n' "$package" >&2
                    exit 0
                fi
                fail 'this application is already installed with different bytes; use panack update NAME'
            fi
        done
        sed '1,4d' "$stage/metadata" > "$stage/commands"
        while IFS= read -r name; do
            if awk -v name="$name" -v old="$old_revision" '$1==name && $2!=old {found=1} END {exit !found}' "$registry"; then fail "command already installed: $name"; fi
        done < "$stage/commands"
        required_version=$(sed -n '3p' "$stage/metadata")
        prepare_vm=$vm; prepare_package_tool=$package_tool; prepare_compiler=$compiler
        prepare_stdlib=${PANACKELTY_STDLIB_PATH:-}
        if [ "$required_version" != "${PANACKELTY_VERSION:-}" ]; then
            "$managed" && [ "${manager_protocol:-2}" = 3 ] && [ "$application_context" != legacy ] || fail 'another application runtime requires a protected managed installation'
            case $(uname -s)-$(uname -m) in Darwin-arm64) platform=macos-arm64 ;; Linux-x86_64) platform=linux-x86_64 ;; *) fail 'unsupported runtime platform' ;; esac
            # The outer protected invocation prevents retirement while this
            # transaction releases mutation exclusion for the installer.
            runtime_slot=
            for candidate in "$manager_root/releases/$required_version-$platform-"*; do
                exists "$candidate" || continue
                [ -z "$runtime_slot" ] || fail 'conflicting retained application runtimes'
                runtime_slot=${candidate##*/}
            done
            if [ -z "$runtime_slot" ]; then
                ! "$official_http" || fail "HTTP release requires runtime $required_version; run panack toolchain install $required_version first"
                [ "$offline" != offline ] || fail "required runtime $required_version is not cached; offline installation cannot download it"
                rmdir "$mutation_lock"; lock=false
                sh "$application_library/install.sh" --prepare-update --version "$required_version" >&2
                mutate
                # Do not replace an application updated/uninstalled while the
                # runtime was acquired, or overwrite a newly occupied name.
                if [ "$operation" = update ]; then
                    lookup "$target"
                    [ "$revision:$digest" = "$old_revision:$old_digest" ] || fail 'application changed during runtime acquisition; retry update'
                fi
                for previous in $(awk '{print $2}' "$registry" | sort -u); do
                    [ "$previous" = "$old_revision" ] && continue
                    revision=$previous
                    digest=$(awk -v rev="$revision" '$2==rev {print $3; exit}' "$registry")
                    verify_revision
                    [ "$(sed -n '1p' "$revision_path/metadata")" != "$package" ] || fail 'application installed during runtime acquisition; retry'
                done
                while IFS= read -r name; do
                    if awk -v name="$name" -v old="$old_revision" '$1==name && $2!=old {found=1} END {exit !found}' "$registry"; then fail "command installed during runtime acquisition: $name"; fi
                done < "$stage/commands"
                for candidate in "$manager_root/releases/$required_version-$platform-"*; do
                    exists "$candidate" || continue
                    [ -z "$runtime_slot" ] || fail 'conflicting retained application runtimes'
                    runtime_slot=${candidate##*/}
                done
            fi
            [ -n "$runtime_slot" ] || fail 'runtime acquisition did not produce a retained runtime'
            . "$application_library/runtime-records.sh"
            runtime_vm=$vm; runtime_package_tool=$package_tool
            runtime_official_url=https://github.com/sproates/panackelty/releases/download/v$required_version/panackelty-$required_version-$platform.tar.gz
            runtime_receipt_verify "$runtime_slot" || fail 'required application runtime has changed'
            [ "$receipt_origin" = "$runtime_official_url" ] || fail 'another application runtime requires verified official provenance; install that exact version online first'
            candidate=$manager_root/releases/$runtime_slot
            [ "$(cat "$candidate/share/panackelty/VERSION")" = "$required_version" ] &&
                [ "$(cat "$candidate/share/panackelty/management-protocol")" = 3 ] &&
                [ "$(cat "$candidate/share/panackelty/toolchain-protocol")" = 1 ] || fail 'required application runtime has unsupported protocols'
            prepare_vm=$candidate/libexec/panackelty/panack-vm
            prepare_package_tool=$candidate/share/panackelty/panack-packages-v1.bc
            prepare_compiler=$candidate/share/panackelty/compiler-v10.bc
            prepare_stdlib=$candidate/share/panackelty/stdlib
        fi
        if "$official_http"; then
            [ "$(prepare_tool app-http-capability)" = 1 ] || fail 'HTTP preparation runtime lacks command ownership support'
        fi
        if "$managed"; then
            # A default selected while acquisition was unlocked may introduce
            # new core/bundled names, even if both preparation runtimes accept
            # the publisher's commands. Mutation exclusion now holds to commit.
            selected_runtime=$manager_root/$manager_runtime
            "$selected_runtime/libexec/panackelty/panack-vm" run \
                "$selected_runtime/share/panackelty/panack-packages-v1.bc" app-reserved > "$stage/reserved"
            while IFS= read -r name; do
                if grep -Fqx "$name" "$stage/reserved"; then
                    "$official_http" && [ "$name" = http-server ] && http_candidate_owns "$selected_runtime" || fail "application command conflicts with selected runtime: $name"
                fi
            done < "$stage/commands"
            rm "$stage/reserved"
        fi
        if "$official_http"; then restore_operation=app-http-restore; prepare_operation=app-http-prepare
        else restore_operation=app-restore; prepare_operation=app-prepare; fi
        prepare_commands
        printf '%s\n' "$source" > "$stage/source-location"
        printf '%s\n' application-lifecycle-v1 > "$stage/lifecycle"
        digest=$(tool app-hash "$stage")
        if "$official_http"; then http_owned_revision "$vm" "$package_tool" "$stage" "$digest" || fail 'official HTTP admission failed'; fi
        save_recovery
        revision=${stage##*/}
        if ! exists "$store/receipts"; then mkdir "$store/receipts"; fi
        secure_directory "$store/receipts"
        printf '%s\n' "$digest" > "$store/receipts/$revision"
        registry_stage=$(mktemp "$store/.registry.XXXXXX")
        awk -v old="$old_revision" '$2!=old {print}' "$registry" > "$registry_stage"
        while IFS= read -r name; do printf '%s %s %s\n' "$name" "$revision" "$digest" >> "$registry_stage"; done < "$stage/commands"
        validate_registry "$registry_stage"
        # From this point retain the immutable revision even if interrupted:
        # deleting it after an uncertain registry rename could break readers.
        committed=true
        publish_registry
        if [ "$operation" = update ] && [ -n "$old_revision" ]; then
            printf '%s\n' 'Updated application; previous revision retained.' >&2
            while IFS= read -r name; do
                if ! grep -Fqx "$name" "$stage/commands"; then printf 'Removed: panack %s\n' "$name" >&2; fi
            done < "$store/versions/$old_revision/commands"
        fi
        while IFS= read -r name; do printf 'Installed: panack %s\n' "$name" >&2; done < "$stage/commands"
        ;;
    invoke)
        [ "$#" -ge 1 ] || fail 'missing command name'
        name=$1; shift
        lease_begin
        lookup "$name"
        PANACKELTY_APPLICATION_ROOT=$revision_path/source
        PANACKELTY_VM_PATH=$revision_path/runtime/panack-vm
        PANACKELTY_VERSION=$(sed -n '3p' "$revision_path/metadata")
        unset PANACKELTY_COMPILER_PATH PANACKELTY_STDLIB_PATH
        export PANACKELTY_APPLICATION_ROOT PANACKELTY_VM_PATH PANACKELTY_VERSION
        umask "$caller_umask"
        [ -n "$runner" ] && [ -x "$runner" ] || fail 'application runner is unavailable; reinstall the toolchain'
        unset PANACKELTY_APPLICATION_RUNNER
        run_started=true
        if [ "${manager_protocol:-2}" = 3 ]; then
            exec "$runner" --protected "$lease" "$revision_path/runtime/panack-vm" run "$revision_path/commands-bytecode/$name.bc" "$@"
        fi
        exec "$runner" "$lease" "$revision_path/runtime/panack-vm" run "$revision_path/commands-bytecode/$name.bc" "$@"
        ;;
    list|help)
        [ "$#" -eq 0 ] || fail 'list takes no arguments'
        lease_begin
        while read -r name revision digest || [ -n "$name" ]; do
            verify_revision
            description=$(sed -n '4p' "$revision_path/metadata")
            printf '%s  %s\n' "$name" "$description"
        done < "$registry"
        lease_end
        ;;
    info)
        [ "$#" -eq 1 ] || fail 'usage: panack info NAME'
        lease_begin
        lookup "$1"
        if [ "$1" = http-server ]; then
            printf '%s\n' 'Owner: Panackelty official HTTP application' \
                "HTTP version: $(sed -n '2p' "$revision_path/metadata")" \
                "Pinned toolchain: $(sed -n '3p' "$revision_path/metadata")" \
                "Bundled fallback: $(cat "$manager_root/$manager_runtime/share/panackelty/VERSION") (restore with panack uninstall http-server)"
        fi
        sed -n '1,4p' "$revision_path/metadata"
        printf 'Commands:\n'
        cat "$revision_path/commands"
        printf 'Source: '; cat "$revision_path/source-location"
        if [ -f "$revision_path/source-kind" ]; then printf 'Source kind: '; cat "$revision_path/source-kind"; fi
        if [ -f "$revision_path/source-commit" ]; then
            printf 'Git commit: '; cat "$revision_path/source-commit"
            printf 'Git ref: '; cat "$revision_path/source-ref"
            printf 'Git subdirectory: '; cat "$revision_path/source-subdir"
        fi
        printf 'Source SHA-256: '; cat "$revision_path/archive-digest"
        lease_end
        ;;
    uninstall)
        [ "$#" -eq 1 ] || fail 'usage: panack uninstall NAME'
        mutate
        if [ "$1" = http-server ] && ! grep -q '^http-server ' "$registry"; then printf '%s\n' 'HTTP server is bundled; no independent override is installed.'; exit 0; fi
        lookup "$1" remove
        registry_stage=$(mktemp "$store/.registry.XXXXXX")
        awk -v rev="$revision" '$2!=rev' "$registry" > "$registry_stage"
        publish_registry
        printf '%s\n' 'Application commands removed. Stop tools and their background work before panack cleanup.' >&2
        ;;
    cleanup)
        [ "$#" -eq 0 ] || fail 'usage: panack cleanup (stop tools and their background work first)'
        mutate
        use_gate
        if exists "$store/leases"; then
            secure_directory "$store/leases"
            cleanup_leases=$(find "$store/leases" -mindepth 1 -maxdepth 1 -print) || fail 'cannot enumerate application leases'
            [ -z "$cleanup_leases" ] || fail 'active or uncertain application leases; stop tools and resolve interrupted invocations before cleanup'
        fi
        # Complete the plan before removing anything. Registry contents remain
        # the authority; directory age or a reusable PID never permits deletion.
        registry_stage=$(mktemp "$store/.registry.XXXXXX")
        for revision in $(awk '{print $2}' "$registry" | sort -u); do
            digest=$(awk -v rev="$revision" '$2==rev {print $3; exit}' "$registry")
            trusted_revision
            revision_path=$trusted_path
            printf '%s\n' "$revision" >> "$registry_stage"
            if exists "$revision_path/previous"; then
                regular_owned "$revision_path/previous"
                previous=$(cat "$revision_path/previous")
                printf 'previous %s\n' "$previous" | awk 'NF!=3 || $2!~/^app\.[A-Za-z0-9]+$/ || length($2)>80 || length($3)!=64 || $3~/[^0-9a-f]/ {exit 1}' || fail 'invalid retained previous revision'
                revision=${previous%% *}; digest=${previous#* }
                trusted_revision
                printf '%s\n' "$revision" >> "$registry_stage"
            fi
        done
        candidates=$(mktemp "$store/.cleanup.XXXXXX")
        if exists "$store/recovery"; then secure_directory "$store/recovery"; fi
        if exists "$store/quarantine"; then secure_directory "$store/quarantine"; fi
        for directory in "$store/versions"/* "$store/recovery"/*; do
            exists "$directory" || continue
            revision=${directory##*/}
            if grep -Fqx "$revision" "$registry_stage"; then continue; fi
            if exists "$store/quarantine/$revision"; then
                regular_owned "$store/quarantine/$revision"
                printf 'Retained quarantined revision: %s\n' "$revision" >&2
                continue
            fi
            if ! exists "$store/receipts/$revision"; then
                printf 'Retained unrecognised or unfinished revision: %s\n' "$revision" >&2
                continue
            fi
            secure_directory "$store/receipts"
            regular_owned "$store/receipts/$revision"
            digest=$(cat "$store/receipts/$revision")
            printf 'candidate %s %s\n' "$revision" "$digest" | awk 'NF!=3 || $2!~/^app\.[A-Za-z0-9]+$/ || length($3)!=64 || $3~/[^0-9a-f]/ {exit 1}' || fail 'invalid cleanup receipt'
            secure_directory "$directory"
            tool app-verify "$directory" "$digest" >/dev/null || fail 'installed application changed; repair it before cleanup'
            revision_path=$directory
            [ "$(cat "$revision_path/lifecycle")" = application-lifecycle-v1 ] || fail 'unknown application lifecycle'
            printf '%s\n' "${directory#"$store/"}" >> "$candidates"
        done
        if ! exists "$store/retired"; then mkdir "$store/retired"; fi
        secure_directory "$store/retired"
        if ! exists "$store/retirement-inventories"; then mkdir "$store/retirement-inventories"; fi
        secure_directory "$store/retirement-inventories"
        if exists "$store/receipts"; then secure_directory "$store/receipts"; fi
        while IFS= read -r candidate; do
            revision=${candidate##*/}
            retired_name=$revision
            case "$candidate" in recovery/*) retired_name=recovery.$revision ;; esac
            ! exists "$store/retired/$retired_name" || fail 'duplicate retired revision'
            # Only a completely verified, unreferenced revision enters retired.
            # Its atomic move records deletion authority before removing bytes.
            inventory=$store/retirement-inventories/$retired_name
            ! exists "$inventory" || regular_owned "$inventory"
            tool app-entry-digests "$store/$candidate" > "$inventory"
            # Recheck the original pin after inventory creation before retirement.
            digest=$(cat "$store/receipts/$revision")
            tool app-verify "$store/$candidate" "$digest" >/dev/null || fail 'retirement candidate changed'
            if exists "$store/http-repair/$revision"; then
                # Only an unreferenced, verified payload can authorise deletion
                # of its matching small record. Preserve altered/unknown files.
                secure_directory "$store/http-repair"
                secure_directory "$store/http-repair/$revision"
                http_owned_revision "$vm" "$package_tool" "$store/$candidate" "$digest" || fail 'invalid HTTP retirement identity'
                http_record_stage=$(mktemp -d "$store/http-repair/.record.XXXXXXXX")
                http_copy_record "$store/$candidate" "$http_record_stage"
                tool app-verify "$store/http-repair/$revision" "$(tool app-hash "$http_record_stage")" >/dev/null || fail 'HTTP recovery record changed; nothing removed from it'
                rm -rf "$store/http-repair/$revision" "$http_record_stage"
                http_record_stage=
            fi
            mv "$store/$candidate" "$store/retired/$retired_name"
        done < "$candidates"
        for directory in "$store/retired"/*; do
            exists "$directory" || continue
            retired_name=${directory##*/}
            revision=${retired_name#recovery.}
            printf '%s\n' "$revision" | grep -Eq '^app\.[A-Za-z0-9]+$' || fail 'unrecognised retired revision'
            secure_directory "$directory"
            regular_owned "$store/receipts/$revision"
            grep -Eq '^[0-9a-f]{64}$' "$store/receipts/$revision" || fail 'invalid retired revision receipt'
            inventory=$store/retirement-inventories/$retired_name
            regular_owned "$inventory"
            [ "$(wc -c < "$inventory")" -le 1064960 ] || fail 'invalid retirement inventory size'
            awk 'length($0)!=64 || $0~/[^0-9a-f]/ {exit 1}' "$inventory" || fail 'invalid retirement inventory'
            tool app-entry-digests "$directory" > "$candidates"
            LC_ALL=C sort "$inventory" > "$registry_stage"
            LC_ALL=C sort -o "$candidates" "$candidates"
            cleanup_difference=$(LC_ALL=C comm -23 "$candidates" "$registry_stage") || fail 'cannot compare retirement inventory'
            [ -z "$cleanup_difference" ] || fail 'retired application has changed or new entries; nothing removed from it'
            rm -rf "$directory"
            if ! exists "$store/versions/$revision" && ! exists "$store/recovery/$revision" &&
                ! exists "$store/retired/$revision" && ! exists "$store/retired/recovery.$revision"; then
                rm "$store/receipts/$revision"
            fi
            rm "$inventory"
            printf 'Removed inactive revision: %s\n' "$revision" >&2
        done
        rm "$candidates"
        candidates=
        printf '%s\n' 'Cleanup complete; active and previous application revisions retained.' >&2
        ;;
    *) fail 'unknown application operation' ;;
esac
}
application_main legacy '' "$(dirname "$0")" "$@"
